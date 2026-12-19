#pragma once
#include "DigitalProcessing_multiPlane.hh"
#include "Tracking_multiPlane.hh"
#include <string>
#include <vector>

struct Hit
{
    int x;
    int y;
    double t;
};
struct Cluster
{
    int clSize;
    double x;
    double y;
};
struct ClusterState
{
    std::vector<Hit>  cluster;
    std::vector<Hit>  rawCluster;
    double            currentX{};
    double            currentY{};
    int               currentPlaneID{-1};
    int               currentTrackID{-1};
    int               currentPixY{-1};
    int               currentMCFlag{-1};  
    double            currentTrackX{};
    double            currentTrackY{};
};
struct ClusteredHit
{
    int planeID;
    double x;
    double y;
    int clSize;
    double timing;
    double corrTiming;
    int mcFlag;
    //snip
    double rawTiming{};
    double rawCorrTiming{};
    int    rawClSize{};

    //snip
    double clusterTrackX; 
    double clusterTrackY;
    double trackX;
    double trackY;
};

void Clustering_multiPlane(double threshold, int runNumber, std::string saveName = "default");