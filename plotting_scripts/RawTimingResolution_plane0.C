// plotting_scripts/RawTimingResolution_plane0.C
// ---------------------------------------------------------------------------
// Raw (pre-rejection) time resolution of the SIGNAL sensor (S1, planeID==1) of
// plane Z=0 (tree analyzedHits_planeZ0).
//
//   rawCorrTiming = (earliest hit time in rawCluster) - firstPixY * 0.0125
//
// rawCluster is the cluster BEFORE ValidateCluster removes corrupted /
// background hits, so rawCorrTiming keeps the background contamination.
//
// Reads:
//     <resDir>/local_<RUN>/<save>/analysisThr<THR>.root
//     tree: analyzedHits_planeZ0
//     branches: planeID, mcFlag, rawCorrTiming, rawClSize
//
// Selection: planeID == 1 (signal sensor) && mcFlag == 0 (signal only)
//            && rawClSize > 0 && rawCorrTiming > 0
//
// Usage (from malta_simulation_224x512/):
//   root -l -b -q 'plotting_scripts/RawTimingResolution_plane0.C(1)'
//   root -l -b -q 'plotting_scripts/RawTimingResolution_plane0.C(1,"Results_pi1GeV_TR","analysis_results_MP",200,"Plots_pi1GeV_TR")'
//
// run == 0  -> loop over all runs listed in configs/bkg_rate.csv (first column)
// run  > 0  -> process that single run
// ---------------------------------------------------------------------------

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <iomanip>

#include "TFile.h"
#include "TTree.h"
#include "TH1D.h"
#include "TF1.h"
#include "TCanvas.h"
#include "TLatex.h"
#include "TStyle.h"
#include "TROOT.h"
#include "TSystem.h"
#include "TString.h"
#include "TMath.h"

// ==================== USER CONFIG (edit here) ====================
const int    PLANE     = 1;                 // signal sensor S1 in analyzedHits_planeZ0

const char*  RES_DIR   = "Results_pi1GeV_TR";
const char*  SAVE      = "analysis_results_MP";
const int    THRESHOLD = 200;
const char*  OUT_DIR   = "Plots_pi1GeV_TR";
const char*  CSV_PATH  = "configs/bkg_rate.csv";

// timing histogram range [ns] and binning (0.1 ns/bin)
const double T_MIN = 0.0, T_MAX = 600.0;
const int    NBINS = 6000;

// Gaussian core fit window [ns]. Fixed on purpose: the signal peak is stable
// around ~31.5 ns and a fixed window is much more robust against background
// tails than an automatically widened window.
const double FIT_MIN = 28.0;
const double FIT_MAX = 35.0;
// ================================================================

void RawTimingResolution_plane0(int run = 0,
                                const char* resDir = "",
                                const char* save = "",
                                int thr = -1,
                                const char* outDir = "",
                                const char* csvPath = "")
{
    if (resDir[0] == '\0')  resDir  = RES_DIR;
    if (save[0]   == '\0')  save    = SAVE;
    if (thr    <  0)        thr     = THRESHOLD;
    if (outDir[0] == '\0')  outDir  = OUT_DIR;
    if (csvPath[0] == '\0') csvPath = CSV_PATH;

    gROOT->SetStyle("ATLAS");
    gStyle->SetOptStat(0);

    // ---- run list -----------------------------------------------------------
    std::vector<int> runs;
    if (run > 0)
    {
        runs.push_back(run);
    }
    else
    {
        std::ifstream in(csvPath);
        if (!in)
        {
            std::cerr << "Cannot open " << csvPath << std::endl;
            return;
        }
        std::string line;
        std::getline(in, line); // header
        while (std::getline(in, line))
        {
            if (line.empty()) continue;
            std::stringstream ss(line);
            std::string cell;
            std::vector<std::string> c;
            while (std::getline(ss, cell, ',')) c.push_back(cell);
            if (c.empty() || c[0].empty()) continue;
            if (c[0].find_first_not_of("0123456789") != std::string::npos) continue;
            runs.push_back(std::stoi(c[0]));
        }
    }
    if (runs.empty())
    {
        std::cerr << "No runs found" << std::endl;
        return;
    }

    gSystem->mkdir(outDir, kTRUE);

    std::string summaryPath = TString::Format("%s/raw_timing_res_plane0.csv", outDir).Data();
    std::ofstream summary(summaryPath, std::ios::out | std::ios::trunc);
    if (!summary)
    {
        std::cerr << "Cannot open " << summaryPath << std::endl;
        return;
    }
    summary << "run,N,mean_core,sigma_core,sigmaErr,RMS_total,tailFrac,chi2,ndf" << std::endl;

    // ---- loop over runs -----------------------------------------------------
    for (int runNum : runs)
    {
        TString live = TString::Format("Results/local_%04d/%s/analysisThr%d.root", runNum, save, thr);
        TString arch = TString::Format("%s/local_%04d/%s/analysisThr%d.root", resDir, runNum, save, thr);
        TString path = (!gSystem->AccessPathName(live.Data())) ? live : arch;

        TFile* f = TFile::Open(path.Data(), "READ");
        if (!f || f->IsZombie())
        {
            std::cerr << "Cannot open " << path << " (skip run " << runNum << ")" << std::endl;
            if (f && f->IsZombie()) { f->Close(); }
            continue;
        }
        TTree* t = (TTree*)f->Get("analyzedHits_planeZ0");
        if (!t)
        {
            std::cerr << "No tree analyzedHits_planeZ0 in " << path << std::endl;
            f->Close();
            continue;
        }

        // Create histogram in memory, NOT inside the open TFile
        gROOT->cd();

        int    planeID, mcFlag, rawClSize;
        double rawCorrTiming;
        t->SetBranchAddress("planeID",       &planeID);
        t->SetBranchAddress("mcFlag",        &mcFlag);
        t->SetBranchAddress("rawClSize",     &rawClSize);
        t->SetBranchAddress("rawCorrTiming", &rawCorrTiming);

        TH1D* h = new TH1D(Form("hRawT_%d", runNum),
                           Form("S1 raw corrected timing, run %d;rawCorrTiming [ns];entries", runNum),
                           NBINS, T_MIN, T_MAX);

        Long64_t n = t->GetEntries();
        for (Long64_t i = 0; i < n; ++i)
        {
            t->GetEntry(i);
            if (planeID != PLANE)      continue;
            if (mcFlag != 0)           continue; // signal only
            if (rawClSize <= 0)        continue;
            if (rawCorrTiming <= 0)    continue; // unmatched sentinel
            if (rawCorrTiming < T_MIN || rawCorrTiming > T_MAX) continue;
            h->Fill(rawCorrTiming);
        }
        f->Close();

        Long64_t entries = h->GetEntries();
        std::cout << "\nRun " << runNum << ": entries = " << entries << std::endl;
        if (entries < 20)
        {
            std::cout << "  Too few entries for a fit, skipping." << std::endl;
            summary << runNum << "," << entries << ",,,,," << std::endl;
            delete h;
            continue;
        }

        double meanFull = h->GetMean();
        double rmsFull  = h->GetRMS();
        

        double fitLo = FIT_MIN;
        double fitHi = FIT_MAX;
        if (fitLo < 0 || fitHi <= fitLo)
        {
            fitLo = meanFull - 3.0 * rmsFull;
            fitHi = meanFull + 3.0 * rmsFull;
            if (fitLo < T_MIN) fitLo = T_MIN;
            if (fitHi > T_MAX) fitHi = T_MAX;
        }

        // Core RMS computed only inside the fixed fit window.
        // h->GetRMS() over the full range is dominated by background tails
        // and is not a reliable timing-resolution estimator.
        int binLo = h->FindBin(fitLo);
        int binHi = h->FindBin(fitHi);
        double sumw = 0., sumx = 0., sumx2 = 0.;
        for (int b = binLo; b <= binHi; ++b)
        {
            double c = h->GetBinContent(b);
            double x = h->GetBinCenter(b);
            sumw  += c;
            sumx  += c * x;
            sumx2 += c * x * x;
        }
        double mean = (sumw > 0) ? sumx / sumw : 0.;
        double rms  = (sumw > 1) ? TMath::Sqrt(TMath::Abs(sumx2 / sumw - mean * mean)) : 0.;

        double sigma = 0., sigmaErr = 0., amp = 0., mu = 0., muErr = 0.;
        double chi2 = 0.;
        int    ndf  = 0;

        TF1* g = new TF1(Form("gRaw_%d", runNum), "gaus", fitLo, fitHi);
        g->SetParameters(h->GetMaximum(), mean, rms);
        h->Fit(g, "RQN");

        amp      = g->GetParameter(0);
        mu       = g->GetParameter(1);
        muErr    = g->GetParError(1);
        sigma    = g->GetParameter(2);
        sigmaErr = g->GetParError(2);
        chi2     = g->GetChisquare();
        ndf      = g->GetNDF();

        // Degradation-sensitive observables.
        // sigma(core) is by construction insensitive to background tails.
        // RMS(total) and the >3-sigma tail fraction capture the degradation.
        double peak = h->GetBinCenter(h->GetMaximumBin());
        double total = h->Integral();
        double tailFrac = 0.;
        if (total > 0 && sigma > 0)
        {
            double lo = peak - 3.0 * sigma;
            double hi = peak + 3.0 * sigma;
            int bLo = h->FindBin(lo);
            int bHi = h->FindBin(hi);
            tailFrac = 1.0 - h->Integral(bLo, bHi) / total;
        }

        std::cout << "  mean(core)  = " << mu << " +/- " << muErr << " ns" << std::endl;
        std::cout << "  sigma(core) = " << sigma << " +/- " << sigmaErr << " ns" << std::endl;
        std::cout << "  RMS(total)  = " << rmsFull << " ns" << std::endl;
        std::cout << "  tailFrac(3sigma) = " << tailFrac << std::endl;
        std::cout << "  chi2/ndf = " << chi2 << "/" << ndf
                  << " = " << (ndf > 0 ? chi2 / ndf : 0.0) << std::endl;

        TCanvas* c = new TCanvas(Form("cRawT_%d", runNum), "S1 raw timing", 900, 700);
        h->Draw("E1");

        if (sigma > 0.)
        {
            TF1* gdraw = new TF1(Form("gDraw_%d", runNum), "gaus", fitLo, fitHi);
            gdraw->SetParameters(amp, mu, sigma);
            gdraw->SetLineColor(kBlue);
            gdraw->SetLineWidth(3);
            gdraw->Draw("same");
        }

        TLatex l;
        l.SetNDC();
        l.SetTextSize(0.045);
        l.SetTextFont(42);
        l.DrawLatex(0.58, 0.90, Form("N = %lld", entries));
        l.DrawLatex(0.58, 0.82, Form("#sigma_{core} = %.3f #pm %.3f ns", sigma, sigmaErr));
        l.DrawLatex(0.58, 0.74, Form("RMS_{total} = %.2f ns", rmsFull));
        l.DrawLatex(0.58, 0.66, Form("tail (>3#sigma) = %.2f%%", 100.0 * tailFrac));
        l.DrawLatex(0.58, 0.58, Form("mean = %.2f ns", mu));

        c->Update();
        c->SaveAs(Form("%s/RawTimingResolution_plane0_run%04d.png", outDir, runNum));
        c->SaveAs(Form("%s/RawTimingResolution_plane0_run%04d.pdf", outDir, runNum));
        std::cout << "Saved " << outDir << "/RawTimingResolution_plane0_run"
                  << Form("%04d", runNum) << ".png|pdf" << std::endl;

        summary << runNum << "," << entries << "," << mu << "," << sigma << ","
                << sigmaErr << "," << rmsFull << "," << tailFrac << ","
                << chi2 << "," << ndf << std::endl;

        delete c;
        delete g;
        delete h;
    }

    summary.close();
    std::cout << "\nSummary written to " << summaryPath << std::endl;
}
