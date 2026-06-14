#include "RunAction.hh"

#include "Analysis.hh"
#include "DetectorConstruction.hh"
#include "PrimaryGeneratorAction.hh"
// #include "Run.hh"

#include "G4AccumulableManager.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4UnitsTable.hh"

RunAction::RunAction() : G4UserRunAction() {
  auto anaMan = G4AnalysisManager::Instance();
  G4cout << "Using " << anaMan->GetType() << G4endl;

  // Create ntuple, first 40 columns are x hits, last 40 columns are y hits
  anaMan->SetVerboseLevel(0);
  anaMan->SetNtupleMerging(true);

  anaMan->CreateNtuple("edep", "Energy deposit [MeV]");
  // 30 cột năng lượng: BOT X1(6) + BOT X2(6) + TOP X1(4) + TOP X2(4) + BOT Y(6) + TOP Y(4)
  const char* barNames[30] = {
    // BOT X1 (col 0-5, copyNo 0-5)
    "x00_bot_X1_1", "x01_bot_X1_2", "x02_bot_X1_3", "x03_bot_X1_4", "x04_bot_X1_5", "x05_bot_X1_6",
    // BOT X2 (col 6-11, copyNo 6-11)
    "x00_bot_X2_1", "x01_bot_X2_2", "x02_bot_X2_3", "x03_bot_X2_4", "x04_bot_X2_5", "x05_bot_X2_6",
    // TOP X1 (col 12-15, copyNo 12-15)
    "x00_top_X1_1", "x01_top_X1_2", "x02_top_X1_3", "x03_top_X1_4",
    // TOP X2 (col 16-19, copyNo 16-19)
    "x00_top_X2_1", "x01_top_X2_2", "x02_top_X2_3", "x03_top_X2_4",
    // BOT Y (col 20-25, copyNo 20-25)
    "y00_bot_Y_1", "y01_bot_Y_2", "y02_bot_Y_3", "y03_bot_Y_4", "y04_bot_Y_5", "y05_bot_Y_6",
    // TOP Y (col 26-29, copyNo 26-29)
    "y00_top_Y_1", "y01_top_Y_2", "y02_top_Y_3", "y03_top_Y_4"
  };
  for (int i = 0; i < 30; i++) {
    anaMan->CreateNtupleDColumn(G4String(barNames[i]));
  }
  // Position columns (cm)
  anaMan->CreateNtupleDColumn("x_in");             // col 30
  anaMan->CreateNtupleDColumn("y_in");             // col 31
  anaMan->CreateNtupleDColumn("x_out");            // col 32
  anaMan->CreateNtupleDColumn("y_out");            // col 33
  // Angle columns (mrad)
  anaMan->CreateNtupleDColumn("theta_x_in");       // col 34: from TOP X1 vs X2
  anaMan->CreateNtupleDColumn("theta_x_out");      // col 35: from BOT X1 vs X2
  anaMan->CreateNtupleDColumn("delta_theta_x");    // col 36: θ_out - θ_in
  anaMan->CreateNtupleDColumn("theta_y_deflect");  // col 37
  anaMan->CreateNtupleDColumn("theta_scatt");      // col 38: total |θ| (mrad)
  anaMan->CreateNtupleDColumn("theta_in_deg");     // col 39: theta_x_in (degrees)
  anaMan->CreateNtupleDColumn("theta_scatt_deg");  // col 40: delta_theta_x (degrees)
  anaMan->CreateNtupleDColumn("theta_scatt_total_deg"); // col 41
  // Ideal tracker columns (cm)
  anaMan->CreateNtupleDColumn("x_ideal"); // col 42
  anaMan->CreateNtupleDColumn("y_ideal"); // col 43
  anaMan->CreateNtupleDColumn("z_ideal"); // col 44
  anaMan->FinishNtuple();

  // Tạo ntuple mới cho góc lý tưởng
  anaMan->CreateNtuple("ideal_angle", "Ideal detector scattering angle");
  anaMan->CreateNtupleDColumn("theta_ideal_deg");
  anaMan->FinishNtuple();

  // 2D histograms: color map
  // Heatmap axes in mm, starting from 0 as requested.
  // TOP: 4 bins with 13 mm/bin -> edges: 0,13,26,39,52
  // BOT: 6 bins with 25 mm/bin -> edges: 0,25,50,75,100,125,150
  const G4double posInMaxMm = 52.0;
  const G4double posOutMaxMm = 150.0;

  anaMan->CreateH2("pos_in",  "Hit position BEFORE target (top layer);X position (mm);Y position (mm)",
                   4, 0.0, posInMaxMm, 4, 0.0, posInMaxMm);    // H2 id=0
  anaMan->CreateH2("pos_out", "Hit position AFTER target (bottom layer);X position (mm);Y position (mm)",
                   6, 0.0, posOutMaxMm, 6, 0.0, posOutMaxMm);    // H2 id=1

  // 1D histograms: góc (độ), chỉ fill event hợp lệ
  anaMan->CreateH1("theta_scatt_deg",
                   "X scattering angle (#theta_{out} - #theta_{in});#Delta#theta_{x} (#circ);Events",
                   50, -5.0, 5.0);   // H1 id=0, range +-5°, bin 0.2°
  anaMan->CreateH1("theta_in_deg",
                   "Incoming angle before target;#theta_{in} (#circ);Events",
                   50, -5.0, 5.0);   // H1 id=1, range +-5°, bin 0.2°
}

RunAction::~RunAction() {}

void RunAction::BeginOfRunAction(const G4Run *) {
  // inform the runManager to save random number seed
  G4RunManager::GetRunManager()->SetRandomNumberStore(false);

  // Get analysis manager
  auto anaMan = G4AnalysisManager::Instance();


  // Open an output file
  //
  G4String fileName = "Tomo_chan.root";
  anaMan->OpenFile(fileName);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

void RunAction::EndOfRunAction(const G4Run *) {
  auto anaMan = G4AnalysisManager::Instance();
  anaMan->Write();
  anaMan->CloseFile();
}
