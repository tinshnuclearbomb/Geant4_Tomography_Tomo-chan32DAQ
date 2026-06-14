#include "EventAction.hh"

#include <cmath>
#include <limits>
#include "Analysis.hh"
#include "G4Event.hh"
#include "G4HCofThisEvent.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4THitsMap.hh"
#include "G4UnitsTable.hh"
#include "RunAction.hh"

EventAction::EventAction(RunAction *)
    : G4UserEventAction(), fCollID_detX(-1), fCollID_detY(-1) {}

EventAction::~EventAction() {}

void EventAction::BeginOfEventAction(const G4Event *) {}

void EventAction::EndOfEventAction(const G4Event *evt) {
  G4HCofThisEvent *HCE = evt->GetHCofThisEvent();
  if (!HCE) return;

  if (fCollID_detX < 0) {
    G4SDManager *SDMan = G4SDManager::GetSDMpointer();
    fCollID_detX = SDMan->GetCollectionID("detX/edep");
  }

  if (fCollID_detY < 0) {
    G4SDManager *SDMan = G4SDManager::GetSDMpointer();
    fCollID_detY = SDMan->GetCollectionID("detY/edep");
  }

  auto anaMan = G4AnalysisManager::Instance();

  // Khai báo biến evtMap
  G4THitsMap<G4double> *evtMap;

  // Khởi tạo mảng: 30 bars
  // X copyNo 0-19 (20 bars), Y copyNo 20-29 (10 bars)
  std::vector<double> bar_edep(30, 0.0);

  // Mapping cho X: copyNo 0-19 → bar_edep[0-19]
  evtMap = (G4THitsMap<G4double> *)(HCE->GetHC(fCollID_detX));
  for (int i = 0; i < 20; i++) {
    auto it = evtMap->GetMap()->find(i);
    if (it != evtMap->GetMap()->end()) bar_edep[i] = *(it->second) / MeV;
  }

  // Mapping cho Y: copyNo 20-29 → bar_edep[20-29]
  evtMap = (G4THitsMap<G4double> *)(HCE->GetHC(fCollID_detY));
  for (int i = 0; i < 10; i++) {
    auto it = evtMap->GetMap()->find(i + 20);
    if (it != evtMap->GetMap()->end()) bar_edep[i + 20] = *(it->second) / MeV;
  }

  // Ghi 30 cột edep vào ntuple
  for (int i = 0; i < 30; i++) anaMan->FillNtupleDColumn(i, bar_edep[i]);

  // === Tính góc lệch từ vị trí bar ===
  const double scGapX_cm  = 0.01;  // 0.1 mm
  const int nBar_bot = 6;
  const int nBar_top = 4;

  // BOT layer: pixel 2.5 cm, 6 bars
  const double scSizeX_bot_cm = 2.5;
  const double pitch_bot = scSizeX_bot_cm + scGapX_cm;
  const double totalW_bot = nBar_bot * pitch_bot;
  double barPos_bot[6];
  for (int i = 0; i < nBar_bot; i++)
    barPos_bot[i] = i * pitch_bot - totalW_bot / 2.0 + scSizeX_bot_cm / 2.0;

  // TOP layer: pixel 1.3 cm, 4 bars
  const double scSizeX_top_cm = 1.3;
  const double pitch_top = scSizeX_top_cm + scGapX_cm;
  const double totalW_top = nBar_top * pitch_top;
  double barPos_top[4];
  for (int i = 0; i < nBar_top; i++)
    barPos_top[i] = i * pitch_top - totalW_top / 2.0 + scSizeX_top_cm / 2.0;

  // Z distances (cm):
  //   BOT: X1↔X2 = 10 cm (2 × panelGap 5.0)
  //   TOP: X1↔X2 = 5.0 cm (2 × panelGap 2.5)
  const double dz_X1X2_bot = 10.0;
  const double dz_X1X2_top = 20.0;  // 2 × 10.0 cm
  const double dz_top_bot = 65.0;   // |+10 - (-55)|

  // Weighted position: trung bình có trọng số năng lượng
  const double NaN = std::numeric_limits<double>::quiet_NaN();
  auto weightedPos = [&](int startIdx, double* bPos, int nB) -> double {
    double sw = 0.0, swx = 0.0;
    for (int i = 0; i < nB; i++) {
      sw += bar_edep[startIdx + i];
      swx += bar_edep[startIdx + i] * bPos[i];
    }
    return (sw > 0.0) ? swx / sw : NaN;
  };

  // --- Vị trí X ---
  // BOT: X1 = bar_edep[0-5], X2 = bar_edep[6-11]
  double x_X1_bot = weightedPos(0, barPos_bot, nBar_bot);
  double x_X2_bot = weightedPos(6, barPos_bot, nBar_bot);
  // TOP: X1 = bar_edep[12-15], X2 = bar_edep[16-19]
  double x_X1_top = weightedPos(12, barPos_top, nBar_top);
  double x_X2_top = weightedPos(16, barPos_top, nBar_top);

  // x_in: trung bình TOP X1 + X2
  double x_in = NaN;
  if (!std::isnan(x_X1_top) && !std::isnan(x_X2_top))
    x_in = (x_X1_top + x_X2_top) / 2.0;
  else if (!std::isnan(x_X1_top)) x_in = x_X1_top;
  else if (!std::isnan(x_X2_top)) x_in = x_X2_top;

  // x_out: trung bình BOT X1 + X2
  double x_out = NaN;
  if (!std::isnan(x_X1_bot) && !std::isnan(x_X2_bot))
    x_out = (x_X1_bot + x_X2_bot) / 2.0;
  else if (!std::isnan(x_X1_bot)) x_out = x_X1_bot;
  else if (!std::isnan(x_X2_bot)) x_out = x_X2_bot;

  // --- Vị trí Y ---
  // BOT Y = bar_edep[20-25], TOP Y = bar_edep[26-29]
  double y_out = weightedPos(20, barPos_bot, nBar_bot);
  double y_in  = weightedPos(26, barPos_top, nBar_top);

  // --- Góc X incoming: từ TOP X1 vs X2, dz=5 cm ---
  double theta_x_in = NaN;
  if (!std::isnan(x_X1_top) && !std::isnan(x_X2_top))
    theta_x_in = std::atan2(x_X1_top - x_X2_top, dz_X1X2_top) * 1000.0; // mrad

  // --- Góc X outgoing (bot): X1 vs X2, dz=10 cm ---
  double theta_x_out = NaN;
  if (!std::isnan(x_X1_bot) && !std::isnan(x_X2_bot))
    theta_x_out = std::atan2(x_X1_bot - x_X2_bot, dz_X1X2_bot) * 1000.0; // mrad

  // --- delta_theta_x: θ_out - θ_in (thực sự đo được!) ---
  double delta_theta_x = NaN;
  if (!std::isnan(theta_x_out) && !std::isnan(theta_x_in))
    delta_theta_x = theta_x_out - theta_x_in;

  // --- Góc lệch Y (tổng, từ vị trí) ---
  double theta_y_deflect = NaN;
  if (!std::isnan(y_in) && !std::isnan(y_out))
    theta_y_deflect = std::atan2(y_out - y_in, dz_top_bot) * 1000.0; // mrad

  // --- Góc tán xạ tổng hợp ---
  double theta_scatt = NaN;
  if (!std::isnan(x_in) && !std::isnan(x_out) && !std::isnan(y_in) && !std::isnan(y_out)) {
    double dx = x_out - x_in;
    double dy = y_out - y_in;
    theta_scatt = std::atan2(std::sqrt(dx*dx + dy*dy), dz_top_bot) * 1000.0;
  }

  // Fill columns (col 30-38)
  anaMan->FillNtupleDColumn(30, x_in);
  anaMan->FillNtupleDColumn(31, y_in);
  anaMan->FillNtupleDColumn(32, x_out);
  anaMan->FillNtupleDColumn(33, y_out);
  anaMan->FillNtupleDColumn(34, theta_x_in);       // from TOP X1 vs X2
  anaMan->FillNtupleDColumn(35, theta_x_out);
  anaMan->FillNtupleDColumn(36, delta_theta_x);    // θ_out - θ_in
  anaMan->FillNtupleDColumn(37, theta_y_deflect);
  anaMan->FillNtupleDColumn(38, theta_scatt);

  // --- Góc (degrees) ---
  double theta_in_deg = std::isnan(theta_x_in) ? NaN : theta_x_in / 1000.0 * 180.0 / M_PI;
  double theta_scatt_deg_val = std::isnan(delta_theta_x) ? NaN : delta_theta_x / 1000.0 * 180.0 / M_PI;
  double theta_scatt_total_deg = std::isnan(theta_scatt) ? NaN : theta_scatt / 1000.0 * 180.0 / M_PI;

  anaMan->FillNtupleDColumn(39, theta_in_deg);
  anaMan->FillNtupleDColumn(40, theta_scatt_deg_val);
  anaMan->FillNtupleDColumn(41, theta_scatt_total_deg);

  // ...existing code...

  // === Fill 1D histograms ===
  if (!std::isnan(theta_scatt_deg_val))
    anaMan->FillH1(0, theta_scatt_deg_val);
  if (!std::isnan(theta_in_deg))
    anaMan->FillH1(1, theta_in_deg);

  // === Fill 2D histogram: color map pixel ===
  // Tìm bar có energy lớn nhất (single panel)
  auto findMaxBarSingle = [&](int idx, int nB) -> int {
    int best = -1; double maxE = 0.0;
    for (int i = 0; i < nB; i++) {
      if (bar_edep[idx + i] > maxE) { maxE = bar_edep[idx + i]; best = i; }
    }
    return best;
  };
  // Tìm bar X có energy lớn nhất (gộp 2 panel)
  auto findMaxBarDual = [&](int idx1, int idx2, int nB) -> int {
    int best = -1; double maxE = 0.0;
    for (int i = 0; i < nB; i++) {
      double e = bar_edep[idx1 + i] + bar_edep[idx2 + i];
      if (e > maxE) { maxE = e; best = i; }
    }
    return best;
  };

  // TOP pos_in: X1=bar_edep[12-15], X2=bar_edep[16-19], Y=bar_edep[26-29]
  int xBarTop = findMaxBarDual(12, 16, nBar_top);
  int yBarTop = findMaxBarSingle(26, nBar_top);
  if (xBarTop >= 0 && yBarTop >= 0) {
    const double topXmm = (barPos_top[xBarTop] + 2.6) * 10.0;
    const double topYmm = (barPos_top[yBarTop] + 2.6) * 10.0;
    anaMan->FillH2(0, topXmm, topYmm);
  }

    // ...existing code...
  // BOT pos_out: X1=bar_edep[0-5], X2=bar_edep[6-11], Y=bar_edep[20-25]
  int xBarBot = findMaxBarDual(0, 6, nBar_bot);
  int yBarBot = findMaxBarSingle(20, nBar_bot);
  if (xBarBot >= 0 && yBarBot >= 0) {
    const double botXmm = (barPos_bot[xBarBot] + 7.5) * 10.0;
    const double botYmm = (barPos_bot[yBarBot] + 7.5) * 10.0;
    anaMan->FillH2(1, botXmm, botYmm);
  }

  anaMan->AddNtupleRow();
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......
