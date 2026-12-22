// diag_rms.C — run with: root -l -b -q 'diag_rms.C'
void diag_rms(const char* resDir = "Results_pi1GeV_TR",
              const char* save = "analysis_results_MP", int thr = 200)
{
    printf("%-3s %7s %8s %8s | %8s %7s | %8s %8s | %6s %6s %6s | %8s\n",
           "run", "N", "mu_core", "sig_core", "RMS_full", "err_mu4",
           "RMS_60", "tail>5ns", "n<25", "n60_100", "n>100", "var(>100)");
    for (int r = 1; r <= 9; ++r) {
        TString p = Form("%s/local_%04d/%s/analysisThr%d.root", resDir, r, save, thr);
        TFile* f = TFile::Open(p, "READ");
        if (!f || f->IsZombie()) continue;
        TTree* t = (TTree*)f->Get("analyzedHits_planeZ0");
        int planeID, mcFlag, rawClSize;
        double rawTiming, rawCorrTiming;
        t->SetBranchAddress("planeID", &planeID);
        t->SetBranchAddress("mcFlag", &mcFlag);
        t->SetBranchAddress("rawClSize", &rawClSize);
        t->SetBranchAddress("rawTiming", &rawTiming);
        t->SetBranchAddress("rawCorrTiming", &rawCorrTiming);

        std::vector<double> vals;
        TH1D h("h", "", 6050, -5, 600);
        for (Long64_t i = 0; i < t->GetEntries(); ++i) {
            t->GetEntry(i);
            if (planeID != 1 || mcFlag != 0 || rawClSize <= 0 || rawTiming <= 0) continue;
            if (rawCorrTiming < -5 || rawCorrTiming > 600) continue;
            vals.push_back(rawCorrTiming);
            h.Fill(rawCorrTiming);
        }
        TF1 g("g", "gaus", 28, 35);
        h.Fit(&g, "RQN");
        double mu = g.GetParameter(1), sig = g.GetParameter(2);

        double s1 = 0, s2 = 0, s4 = 0, s1_60 = 0, s2_60 = 0, varLate = 0;
        long long n = vals.size(), n60 = 0, nEarly = 0, nMid = 0, nLate = 0, nTail5 = 0;
        for (double x : vals) s1 += x;
        double mean = s1 / n;
        for (double x : vals) {
            double d = x - mean;
            s2 += d*d; s4 += d*d*d*d;
            if (x <= 60.0) { s1_60 += x; n60++; }
            if (x < 25.0) nEarly++;
            if (x > 60.0 && x <= 100.0) nMid++;
            if (x > 100.0) { nLate++; varLate += (x - mu)*(x - mu); }
            if (std::abs(x - mu) > 5.0) nTail5++;
        }
        double mean60 = s1_60 / n60;
        for (double x : vals) if (x <= 60.0) s2_60 += (x - mean60)*(x - mean60);
        double varFull = s2 / n, rmsFull = std::sqrt(varFull);
        double mu4 = s4 / n;
        double errRms = std::sqrt(std::max(0.0, mu4 - varFull*varFull) / n) / (2.0 * rmsFull);
        double rms60 = std::sqrt(s2_60 / n60);

        printf("%-3d %7lld %8.4f %8.5f | %8.4f %7.4f | %8.4f %8.5f | %6lld %6lld %6lld | %8.4f\n",
               r, n, mu, sig, rmsFull, errRms, rms60, (double)nTail5 / n,
               nEarly, nMid, nLate, varLate / n);
        f->Close();
    }
}
