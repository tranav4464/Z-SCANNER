//
// ********************************************************************
// * DetectorConstruction.hh                                          *
// * Defines the experimental geometry for the post-selection proton  *
// * T9 simulation                                                    *
// *                                                                  *
// * Components (from proposal):                                      *
// * - BL4S entrance trigger/PID material package (optional)          *
// * - 2 Upstream tracking planes (DWC, >50cm separation)             *
// * - Rotating phantom (PMMA cylinder with inserts)                  *
// * - 2 Downstream tracking planes                                   *
// * Supporting WEPL studies use simulated entry/exit energy; the     *
// * baseline geometry models post-selection proton tracking          *
// ********************************************************************
//

#ifndef DetectorConstruction_h
#define DetectorConstruction_h 1

#include "G4VUserDetectorConstruction.hh"
#include "G4RotationMatrix.hh"
#include "globals.hh"

class G4VPhysicalVolume;
class G4LogicalVolume;
class G4Material;
class G4VSensitiveDetector;
class DetectorMessenger;

class DetectorConstruction : public G4VUserDetectorConstruction
{
public:
    DetectorConstruction();
    ~DetectorConstruction() override;

    G4VPhysicalVolume* Construct() override;
    void ConstructSDandField() override;

    // Methods for phantom rotation (tomography)
    void SetPhantomRotation(G4double angle);
    G4double GetPhantomRotation() const { return fPhantomAngle; }
    
    // Methods for phantom enable/disable (calibration)
    void SetPhantomEnabled(G4bool enabled);
    G4bool GetPhantomEnabled() const { return fPhantomEnabled; }

    // Methods for optional BL4S entrance trigger/PID material package
    void SetBeamlinePackageEnabled(G4bool enabled);
    G4bool GetBeamlinePackageEnabled() const { return fBeamlinePackageEnabled; }

    // Methods for per-insert enable/disable (control measurements)
    void SetInsertEnabled(const G4String& insertName, G4bool enabled);
    G4bool GetInsertEnabled(const G4String& insertName) const;

    // Getters for geometry parameters
    G4double GetPhantomDiameter() const { return fPhantomDiameter; }
    G4double GetPhantomThickness() const { return fPhantomThickness; }
    G4double GetInsertDiameter() const { return fInsertDiameter; }

private:
    void DefineMaterials();
    G4VPhysicalVolume* DefineVolumes();
    
    void ConstructBeamlinePackage();
    void ConstructTrackingPlanes();
    void ConstructPhantom();

    // Materials
    G4Material* fWorldMat;
    G4Material* fPMMA;
    G4Material* fPVC;
    G4Material* fPEEK;
    G4Material* fAluminum;
    G4Material* fG10;
    G4Material* fKapton;
    G4Material* fScintillator;
    
    // Logical volumes for sensitive detectors
    G4LogicalVolume* fWorldLog;
    G4LogicalVolume* fTrackerUpstream1Log;
    G4LogicalVolume* fTrackerUpstream2Log;
    G4LogicalVolume* fTrackerDownstream1Log;
    G4LogicalVolume* fTrackerDownstream2Log;
    G4LogicalVolume* fPhantomLog;
    G4LogicalVolume* fPVCInsertLog;
    G4LogicalVolume* fPEEKInsertLog;
    G4LogicalVolume* fAlInsertLog;
    G4LogicalVolume* fPMMAInsertLog;

    // Physical volumes
    G4VPhysicalVolume* fPhantomPhys;
    G4RotationMatrix* fPhantomRotation;

    // Geometry parameters from proposal
    // Phantom: 10cm diameter, 5cm thick PMMA cylinder
    G4double fPhantomDiameter;
    G4double fPhantomThickness;
    
    // Inserts: 2cm diameter cylindrical inserts
    G4double fInsertDiameter;
    G4double fInsertRadius;
    G4double fInsertOffset;  // Distance from center

    // Tracking planes: BL4S DWCs
    G4double fTrackerSize;        // 10cm x 10cm active area
    G4double fG10Thickness;       // 200um G10 per plane (from proposal)
    G4double fKaptonThickness;    // 50um Kapton per plane (from proposal)
    G4double fTriggerScintThickness;    // Effective BL4S trigger paddle thickness
    G4double fCherenkovWindowThickness; // Effective BL4S threshold-Cherenkov window thickness
    G4double fUpstreamSeparation; // >50cm between upstream planes
    G4double fDownstreamSeparation;
    
    // Positions along beam axis (z)
    G4double fUpstream1Pos;
    G4double fUpstream2Pos;
    G4double fPhantomPos;
    G4double fDownstream1Pos;
    G4double fDownstream2Pos;

    // Phantom rotation angle for tomography
    G4double fPhantomAngle;
    
    // Phantom enable flag for calibration
    G4bool fPhantomEnabled;

    // BL4S entrance trigger/PID material package flag
    G4bool fBeamlinePackageEnabled;

    // Per-insert enable flags for control measurements
    G4bool fPVCEnabled;
    G4bool fPEEKEnabled;
    G4bool fAlEnabled;
    G4bool fPMMAInsertEnabled;

    // Messenger for UI commands
    DetectorMessenger* fMessenger;

    // Check for overlaps
    G4bool fCheckOverlaps;
};

#endif
