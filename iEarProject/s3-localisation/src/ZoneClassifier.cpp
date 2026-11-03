# include "ZoneClassifier.h"
# include <cstdlib>

// example readings for three zones to be replaced with the lab readings later
static const RSSIFingerprint zoneReferences[3] = {
    {-45, -70, -85, -80, -65, -75}, // zone 1
    {-65, -48, -68, -65, -50, -70}, // zone 2
    {-82, -67, -43, -55, -75, 48} // zone 3
};

// compare the signal strengths
int calculateDistance(
    RSSIFingerprint reading,
    RSSIFingerprint reference
) {
    int totalDistance = 0;

    for (int i = 0; i < NUM_ACCESS_POINTS; i++) {
        int diff = abs(reading.rssi[i] - reference.rssi[i]);
        totalDistance += diff;
    }

    return totalDistance;
}

// find the closest matching zone 
int classifyZone(RSSIFingerprint reading) {
    int closestZone = 1;

    int smallestDistance = calculateDistance(
        reading, zoneReferences[0]
    );

    for (int i = 1; i < 3; i++) {
        int distance = calculateDistance(
            reading, zoneReferences[i]
        );

        if (distance < smallestDistance) {
            smallestDistance = distance;
            closestZone = i + 1;
        }
    }

    return closestZone;
}
    
