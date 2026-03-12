//
// ********************************************************************
// * SteppingAction.cc                                                *
// * Stepping action to record hits and energy deposits               *
// *                                                                  *
// * Records:                                                         *
// * - Hit positions at all 4 tracking planes                         *
// * - Simulated entry and exit kinetic energies for supporting WEPL  *
// *   studies                                                         *
// * - Material traversed in phantom                                  *
// * - Nuclear interaction flags                                      *
// ********************************************************************
//

#include "SteppingAction.hh"
#include "EventAction.hh"

#include "G4Step.hh"
#include "G4Track.hh"
#include "G4VPhysicalVolume.hh"
#include "G4LogicalVolume.hh"
#include "G4SystemOfUnits.hh"
#include "G4VProcess.hh"

SteppingAction::SteppingAction(EventAction* eventAction)
    : G4UserSteppingAction(),
      fEventAction(eventAction)
{
}

SteppingAction::~SteppingAction()
{
}

void SteppingAction::UserSteppingAction(const G4Step* step)
{
    // Get track and particle information
    G4Track* track = step->GetTrack();
    G4String particleName = track->GetDefinition()->GetParticleName();
    
    // Only track primary protons
    if (track->GetParentID() != 0) return;
    if (particleName != "proton") return;
    
    // Get volume information
    G4StepPoint* preStep = step->GetPreStepPoint();
    G4StepPoint* postStep = step->GetPostStepPoint();
    
    G4VPhysicalVolume* preVolume = preStep->GetPhysicalVolume();
    G4VPhysicalVolume* postVolume = postStep->GetPhysicalVolume();
    
    if (!preVolume || !postVolume) return;
    
    G4String preName = preVolume->GetName();
    G4String postName = postVolume->GetName();
    
    // ========================================================================
    // TRACKING PLANE HITS
    // Record position when proton crosses each tracking plane
    // From proposal: "resolution ~300 micrometers"
    // ========================================================================
    
    // Upstream Tracker 1 (furthest from phantom)
    if (postName == "TrackerUpstream1" && preName != "TrackerUpstream1") {
        G4ThreeVector hitPos = postStep->GetPosition();
        // Add Gaussian smearing for realistic detector resolution (300 um)
        G4double sigma = 300.0 * um;
        hitPos.setX(hitPos.x() + G4RandGauss::shoot(0, sigma));
        hitPos.setY(hitPos.y() + G4RandGauss::shoot(0, sigma));
        fEventAction->SetUpstream1Hit(hitPos);
    }
    
    // Upstream Tracker 2 (closest to phantom)
    if (postName == "TrackerUpstream2" && preName != "TrackerUpstream2") {
        G4ThreeVector hitPos = postStep->GetPosition();
        G4double sigma = 300.0 * um;
        hitPos.setX(hitPos.x() + G4RandGauss::shoot(0, sigma));
        hitPos.setY(hitPos.y() + G4RandGauss::shoot(0, sigma));
        fEventAction->SetUpstream2Hit(hitPos);
        
        // Record entry energy and momentum before phantom
        fEventAction->SetEntryEnergy(preStep->GetKineticEnergy());
        fEventAction->SetEntryMomentum(preStep->GetMomentumDirection());
    }
    
    // Downstream Tracker 1 (closest to phantom)
    if (postName == "TrackerDownstream1" && preName != "TrackerDownstream1") {
        G4ThreeVector hitPos = postStep->GetPosition();
        G4double sigma = 300.0 * um;
        hitPos.setX(hitPos.x() + G4RandGauss::shoot(0, sigma));
        hitPos.setY(hitPos.y() + G4RandGauss::shoot(0, sigma));
        fEventAction->SetDownstream1Hit(hitPos);
        
        // Record exit energy and momentum after phantom
        fEventAction->SetExitEnergy(postStep->GetKineticEnergy());
        fEventAction->SetExitMomentum(postStep->GetMomentumDirection());
    }
    
    // Downstream Tracker 2 (furthest from phantom)
    if (postName == "TrackerDownstream2" && preName != "TrackerDownstream2") {
        G4ThreeVector hitPos = postStep->GetPosition();
        G4double sigma = 300.0 * um;
        hitPos.setX(hitPos.x() + G4RandGauss::shoot(0, sigma));
        hitPos.setY(hitPos.y() + G4RandGauss::shoot(0, sigma));
        fEventAction->SetDownstream2Hit(hitPos);
    }
    
    // ========================================================================
    // PHANTOM MATERIAL IDENTIFICATION
    // Track which material insert the proton passes through
    // ========================================================================
    
    if (preName == "PVCInsert") {
        fEventAction->SetMaterialTraversed("PVC");
    }
    else if (preName == "PEEKInsert") {
        fEventAction->SetMaterialTraversed("PEEK");
    }
    else if (preName == "AlInsert") {
        fEventAction->SetMaterialTraversed("Aluminum");
    }
    else if (preName == "PMMAInsert") {
        fEventAction->SetMaterialTraversed("PMMAref");
    }
    else if (preName == "Phantom" &&
             postName != "PVCInsert" && postName != "PEEKInsert" &&
             postName != "AlInsert" && postName != "PMMAInsert") {
        // In PMMA body - only set if no insert already identified
        if (fEventAction->GetMaterialTraversed() == "Unknown") {
            fEventAction->SetMaterialTraversed("PMMA");
        }
    }
    
    // ========================================================================
    // NUCLEAR INTERACTION DETECTION
    // From proposal: "Track-quality cuts plus truncated RMS reject 
    // hard-scatter tails"
    // ========================================================================
    
    const G4VProcess* process = postStep->GetProcessDefinedStep();
    if (process) {
        G4String processName = process->GetProcessName();
        // Check for hadronic inelastic processes
        if (processName.contains("Inelastic") || 
            (processName.contains("hadElastic") && 
            step->GetDeltaEnergy() < -10*MeV)) {  // Large energy transfer
            fEventAction->SetNuclearInteraction(true);
        }
    }
    
    // Also flag if proton stops unexpectedly (large angle scatter)
    if (track->GetTrackStatus() == fStopAndKill && 
        postStep->GetKineticEnergy() < 1*MeV) {
        // Check if it's in the phantom (unexpected stop)
        if (preName == "Phantom" || preName == "PVCInsert" ||
            preName == "PEEKInsert" || preName == "AlInsert" ||
            preName == "PMMAInsert") {
            fEventAction->SetNuclearInteraction(true);
        }
    }
}
