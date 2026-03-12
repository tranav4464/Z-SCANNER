//
// ********************************************************************
// * EventAction.cc                                                   *
// * Event action implementation for track reconstruction             *
// *                                                                  *
// * Implements analysis pipeline from proposal:                      *
// * - Reconstruct tracks from upstream/downstream hits               *
// * - Compute scattering angles (arccosine of dot product)           *
// * - Identify material traversed                                    *
// * - Output data for statistical analysis                           *
// * Note: supporting WEPL studies are computed in Python from        *
// * simulation-side EntryEnergy/ExitEnergy                           *
// ********************************************************************
//

#include "EventAction.hh"
#include "AnalysisManager.hh"
#include "DetectorConstruction.hh"

#include "G4Event.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"

#include <cmath>

EventAction::EventAction()
    : G4UserEventAction(),
      fUpstream1Hit(0,0,0), fUpstream2Hit(0,0,0),
      fDownstream1Hit(0,0,0), fDownstream2Hit(0,0,0),
      fUpstream1Valid(false), fUpstream2Valid(false),
      fDownstream1Valid(false), fDownstream2Valid(false),
      fMaterialTraversed("Unknown"),
      fEntryEnergy(0), fExitEnergy(0),
      fEntryMomentum(0,0,1), fExitMomentum(0,0,1),
      fNuclearInteraction(false)
{
}

EventAction::~EventAction()
{
}

void EventAction::BeginOfEventAction(const G4Event* /*event*/)
{
    // Reset all event variables
    fUpstream1Hit = G4ThreeVector(0,0,0);
    fUpstream2Hit = G4ThreeVector(0,0,0);
    fDownstream1Hit = G4ThreeVector(0,0,0);
    fDownstream2Hit = G4ThreeVector(0,0,0);
    
    
    fUpstream1Valid = false;
    fUpstream2Valid = false;
    fDownstream1Valid = false;
    fDownstream2Valid = false;
    
    fMaterialTraversed = "Unknown";
    
    fEntryEnergy = 0;
    fExitEnergy = 0;
    
    fEntryMomentum = G4ThreeVector(0,0,1);
    fExitMomentum = G4ThreeVector(0,0,1);

    fNuclearInteraction = false;
}

void EventAction::EndOfEventAction(const G4Event* event)
{
    // ========================================================================
    // TRACK RECONSTRUCTION
    // From proposal: upstream and downstream trajectories are
    // reconstructed from the four DWC hits with straight-line segments.
    // ========================================================================
    
    G4int eventID = event->GetEventID();
    
    // Check if we have valid hits on all 4 tracking planes
    if (!fUpstream1Valid || !fUpstream2Valid || 
        !fDownstream1Valid || !fDownstream2Valid) {
        // Incomplete track - skip this event
        return;
    }
    
    // ========================================================================
    // SCATTERING ANGLE CALCULATION
    // From proposal: "The scattering angle θ is computed as the arccosine 
    // of the dot product of the normalized vectors."
    // ========================================================================
    
    // Compute incoming direction from upstream hits
    G4ThreeVector incomingDir = (fUpstream2Hit - fUpstream1Hit).unit();
    
    // Compute outgoing direction from downstream hits
    G4ThreeVector outgoingDir = (fDownstream2Hit - fDownstream1Hit).unit();
    
    // Scattering angle = arccos(v_in · v_out)
    G4double cosTheta = incomingDir.dot(outgoingDir);
    
    // Clamp to [-1, 1] to handle numerical errors
    if (cosTheta > 1.0) cosTheta = 1.0;
    if (cosTheta < -1.0) cosTheta = -1.0;
    
    G4double scatteringAngle = std::acos(cosTheta);  // in radians
    
    // Also calculate projected scattering angles (θx and θy)
    G4double thetaX = std::atan2(outgoingDir.x(), outgoingDir.z()) - 
                      std::atan2(incomingDir.x(), incomingDir.z());
    G4double thetaY = std::atan2(outgoingDir.y(), outgoingDir.z()) - 
                      std::atan2(incomingDir.y(), incomingDir.z());
    
    // ========================================================================
    // VERTEX RECONSTRUCTION / DCA CHECK
    // Calculate Distance of Closest Approach (DCA) between incoming and outgoing
    // rays to verify "meeting up" (skew line distance).
    // ========================================================================
    
    G4ThreeVector v1 = incomingDir;
    G4ThreeVector v2 = outgoingDir;
    G4ThreeVector P1 = fUpstream1Hit;
    G4ThreeVector P2 = fDownstream1Hit;
    
    G4ThreeVector crossProd = v1.cross(v2);
    G4double crossMag = crossProd.mag();
    G4double dca = 0.0;
    
    if (crossMag > 1e-9) { // Avoid division by zero if parallel
        dca = std::abs((P1 - P2).dot(crossProd)) / crossMag;
    } else {
        // Lines are parallel, just take distance between points projected to center
        // Simplified: just take 0 for parallel as they "meet" at infinity or are same line
        dca = 0.0; 
    }
    
    // ========================================================================
    // QUALITY CUTS
    // From proposal: "Track-quality cuts plus truncated RMS reject hard-scatter 
    // tails" and "Events with high χ² values are rejected to filter out nuclear 
    // interactions and pileup."
    // ========================================================================
    
    // Reject nuclear interactions (flagged in SteppingAction)
    if (fNuclearInteraction) {
        return;
    }
    
    // Reject extreme scattering angles (likely nuclear scatter)
    // Highland formula predicts ~10-20 mrad for 0.7 GeV protons through 5cm PMMA
    // Cut at 5 sigma ≈ 100 mrad
    if (scatteringAngle > 100 * mrad) {
        return;
    }
    
    // Get phantom angle for tomography binning
    // Retrieve from DetectorConstruction via RunManager
    const DetectorConstruction* detConstruction = 
        static_cast<const DetectorConstruction*>(
            G4RunManager::GetRunManager()->GetUserDetectorConstruction());
    G4double phantomAngle = detConstruction->GetPhantomRotation();
    
    // ========================================================================
    // FILL DATA
    // ========================================================================
    
    AnalysisManager::Instance()->FillEvent(
        eventID,
        fUpstream1Hit,
        fUpstream2Hit,
        fDownstream1Hit,
        fDownstream2Hit,
        scatteringAngle,
        thetaX,
        thetaY,
        fEntryEnergy,
        fExitEnergy,
        fMaterialTraversed,
        fNuclearInteraction,
        phantomAngle,
        dca
    );
    
    // Print progress every 10000 events
    if (eventID % 10000 == 0 && eventID > 0) {
        G4cout << "Event " << eventID << ": "
               << "Material=" << fMaterialTraversed
               << ", Scatter=" << scatteringAngle/mrad << " mrad"
               << ", Entry=" << fEntryEnergy/MeV << " MeV"
               << G4endl;
    }
}
