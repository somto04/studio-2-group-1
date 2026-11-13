#ifndef ZONE_CLASSIFIER_H
#define ZONE_CLASSIFIER_H

constexpr int NUM_ACCESS_POINTS = 6;

// Six RSSI measurements, one from each access point
struct RSSIFingerprint {
    int rssi[NUM_ACCESS_POINTS];
};

// A known measurement location in the lab
struct ReferenceFingerprint {
    RSSIFingerprint fingerprint;
    int x;
    int y;
};

// Estimated position and corresponding zone
struct LocationEstimate {
    int x;
    int y;
    int zone;
};

// Calculate squared Euclidean distance
long calculateDistance(
    const RSSIFingerprint &a,
    const RSSIFingerprint &b
);

// Estimate position using KNN
LocationEstimate estimateLocation(
    const RSSIFingerprint &reading
);

// Retain compatibility with existing main.cpp
int classifyZone(RSSIFingerprint reading);

#endif