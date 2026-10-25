#ifndef ZONE_CLASSIFIER_H
#define ZONE_CLASSIFIER_H

// holds the structural strengths from three access points
struct RSSIFingerprint {
    int ap1;
    int ap2;
    int ap3;
};

// work out how different two readings are
int calculateDistance(
    RSSIFingerprint reading,
    RSSIFingerprint reference
);

// find which zone the readings are closest to
int classifyZone(RSSIFingerprint reading);

#endif