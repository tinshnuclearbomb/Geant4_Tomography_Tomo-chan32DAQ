#ifndef IdealTrackerSD_hh
#define IdealTrackerSD_hh 1

#include "G4VSensitiveDetector.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
#include <vector>

class G4Step;
class G4HCofThisEvent;

class IdealTrackerSD : public G4VSensitiveDetector {
public:
    IdealTrackerSD(const G4String& name);
    virtual ~IdealTrackerSD();

    virtual G4bool ProcessHits(G4Step* aStep, G4TouchableHistory* ROhist);

    // Store hit positions for output
    std::vector<G4ThreeVector> hitPositions;
};

#endif
