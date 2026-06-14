#include "IdealTrackerSD.hh"
#include "G4Step.hh"
#include "G4ThreeVector.hh"
#include "G4TouchableHistory.hh"
#include "G4VPhysicalVolume.hh"
#include "G4SDManager.hh"
#include "G4ios.hh"

IdealTrackerSD::IdealTrackerSD(const G4String& name)
    : G4VSensitiveDetector(name) {}

IdealTrackerSD::~IdealTrackerSD() {}

G4bool IdealTrackerSD::ProcessHits(G4Step* aStep, G4TouchableHistory* ROhist) {
    // Get the true position of the muon crossing the plane
    G4ThreeVector pos = aStep->GetPreStepPoint()->GetPosition();
    hitPositions.push_back(pos);
    // Optionally: print or store more info
    return true;
}
