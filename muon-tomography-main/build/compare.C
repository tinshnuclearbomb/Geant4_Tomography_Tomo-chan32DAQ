void compare() {
    TFile *f1 = new TFile("Tomo_pb.root");
    TTree *t1 = (TTree*)f1->Get("edep");

    TFile *f2 = new TFile("Tomo_chan.root");
    TTree *t2 = (TTree*)f2->Get("edep");

    cout << "=== Pb ===" << endl;
    cout << "Entries: " << t1->GetEntries() << endl;
    t1->Draw("theta_scatt_total_deg>>hpb(100,0,10)","","goff");
    TH1F *hpb = (TH1F*)gDirectory->Get("hpb");
    if (hpb) cout << "theta_scatt_total: Mean=" << hpb->GetMean() << "  RMS=" << hpb->GetRMS() << endl;
    t1->Draw("theta_scatt_deg>>hpb2(100,-5,5)","","goff");
    TH1F *hpb2 = (TH1F*)gDirectory->Get("hpb2");
    if (hpb2) cout << "theta_scatt_deg:   Mean=" << hpb2->GetMean() << "  RMS=" << hpb2->GetRMS() << endl;

    cout << endl << "=== Air ===" << endl;
    cout << "Entries: " << t2->GetEntries() << endl;
    t2->Draw("theta_scatt_total_deg>>hair(100,0,10)","","goff");
    TH1F *hair = (TH1F*)gDirectory->Get("hair");
    if (hair) cout << "theta_scatt_total: Mean=" << hair->GetMean() << "  RMS=" << hair->GetRMS() << endl;
    t2->Draw("theta_scatt_deg>>hair2(100,-5,5)","","goff");
    TH1F *hair2 = (TH1F*)gDirectory->Get("hair2");
    if (hair2) cout << "theta_scatt_deg:   Mean=" << hair2->GetMean() << "  RMS=" << hair2->GetRMS() << endl;
}
