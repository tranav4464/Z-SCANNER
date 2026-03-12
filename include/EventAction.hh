//
// ********************************************************************
// * EventAction.hh                                                   *
// * Event action for track reconstruction and scattering analysis    *
// *                                                                  *
// * Implements:                                                      *
// * - Track position recording at each detector plane                *
// * - Scattering angle calculation                                   *
// * - Data output for analysis                                       *
// * Note: supporting WEPL studies are computed in Python from        *
// * simulation-side EntryEnergy/ExitEnergy                           *
// ********************************************************************
//

#ifndef EventAction_h
#define EventAction_h 1

#include "G4UserEventAction.hh"
#include "G4ThreeVector.hh"
#include "globals.hh"

class EventAction : public G4UserEventAction
{
public:
    EventAction();
    ~EventAction() override;

    void BeginOfEventAction(const G4Event* event) override;
    void EndOfEventAction(const G4Event* event) override;

    // Setters for hit positions (called from SteppingAction)
    void SetUpstream1Hit(G4ThreeVector pos) { fUpstream1Hit = pos; fUpstream1Valid = true; }
    void SetUpstream2Hit(G4ThreeVector pos) { fUpstream2Hit = pos; fUpstream2Valid = true; }
    void SetDownstream1Hit(G4ThreeVector pos) { fDownstream1Hit = pos; fDownstream1Valid = true; }
    void SetDownstream2Hit(G4ThreeVector pos) { fDownstream2Hit = pos; fDownstream2Valid = true; }

    // Set which material the proton passed through
    void SetMaterialTraversed(const G4String& mat) { fMaterialTraversed = mat; }
    G4String GetMaterialTraversed() const { return fMaterialTraversed; }
    
    // Track energy
    void SetEntryEnergy(G4double e) { fEntryEnergy = e; }
    void SetExitEnergy(G4double e) { fExitEnergy = e; }

    // Track momentum direction
    void SetEntryMomentum(G4ThreeVector p) { fEntryMomentum = p; }
    void SetExitMomentum(G4ThreeVector p) { fExitMomentum = p; }

    // Nuclear interaction flag
    void SetNuclearInteraction(G4bool flag) { fNuclearInteraction = flag; }

private:
    // Hit positions at tracking planes
    G4ThreeVector fUpstream1Hit;
    G4ThreeVector fUpstream2Hit;
    G4ThreeVector fDownstream1Hit;
    G4ThreeVector fDownstream2Hit;
    

    G4bool fUpstream1Valid;
    G4bool fUpstream2Valid;
    G4bool fDownstream1Valid;
    G4bool fDownstream2Valid;

    // Material traversed in phantom
    G4String fMaterialTraversed;

    // Entry/exit energies
    G4double fEntryEnergy;
    G4double fExitEnergy;

    // Entry/exit momentum directions
    G4ThreeVector fEntryMomentum;
    G4ThreeVector fExitMomentum;

    // Nuclear interaction flag
    G4bool fNuclearInteraction;
};

#endif
