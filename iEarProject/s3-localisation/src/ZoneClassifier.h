#ifndef ZONE_CLASSIFIER_H
#define ZONE_CLASSIFIER_H

constexpr int NUM_ACCESS_POINTS = 6;

// holds the structural strengths from three access points
struct RSSIFingerprint {
    int rssi[NUM_ACCESS_POINTS];
};

// work out how different two readings are
int calculateDistance(
    RSSIFingerprint reading,
    RSSIFingerprint reference
);

// find which zone the readings are closest to
int classifyZone(RSSIFingerprint reading);

#endif