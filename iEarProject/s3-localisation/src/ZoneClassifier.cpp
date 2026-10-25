# include "ZoneClassifier.h"
# include <cstdlib>

// example readings for three zones to be replaced with the lab readings later
static const RSSIFingerprint zoneReferences[3] = {
    {-45, -70, -85}, // zone 1
    {-65, -48, -68}, // zone 2
    {-82, -67, -43} // zone 3
};

// compare the signal strengths
int calculateDistance(
    RSSIFingerprint reading,
    RSSIFingerprint reference
) {
    return abs(reading.ap1 - reference.ap1)
        + abs(reading.ap2 - reference.ap2)
        + abs(reading.ap3 - reference.ap3);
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
    
