void styleAxisTop(TH2D* h) {
  h->GetXaxis()->SetNdivisions(4, false);
  h->GetYaxis()->SetNdivisions(4, false);
  h->GetXaxis()->SetLimits(0.0, 52.0);
  h->GetYaxis()->SetLimits(0.0, 52.0);
}

void styleAxisBot(TH2D* h) {
  h->GetXaxis()->SetNdivisions(6, false);
  h->GetYaxis()->SetNdivisions(6, false);
  h->GetXaxis()->SetLimits(0.0, 150.0);
  h->GetYaxis()->SetLimits(0.0, 150.0);
}

void draw_heatmaps_exact_ticks() {
  gStyle->SetOptStat(1110);

  TFile* f = TFile::Open("Tomo_chan_4GeV_5kEvents_Pb.root", "READ");
  if (!f || f->IsZombie()) {
    Error("draw_heatmaps_exact_ticks", "Cannot open Tomo_chan.root");
    return;
  }

  TH2D* hIn = (TH2D*)f->Get("pos_in");
  TH2D* hOut = (TH2D*)f->Get("pos_out");
  if (!hIn || !hOut) {
    Error("draw_heatmaps_exact_ticks", "Missing pos_in or pos_out histograms");
    return;
  }

  TCanvas* c1 = new TCanvas("c_pos_in", "pos_in", 900, 800);
  c1->SetRightMargin(0.14);
  c1->SetLeftMargin(0.10);
  c1->SetBottomMargin(0.10);
  c1->SetTopMargin(0.08);
  styleAxisTop(hIn);
  hIn->Draw("COLZ TEXT");
  gPad->SetFixedAspectRatio();
  c1->SaveAs("pos_in_exact_ticks.png");

  TCanvas* c2 = new TCanvas("c_pos_out", "pos_out", 900, 800);
  c2->SetRightMargin(0.14);
  c2->SetLeftMargin(0.10);
  c2->SetBottomMargin(0.10);
  c2->SetTopMargin(0.08);
  styleAxisBot(hOut);
  hOut->Draw("COLZ TEXT");
  gPad->SetFixedAspectRatio();
  c2->SaveAs("pos_out_exact_ticks.png");
}
