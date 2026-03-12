//
// ********************************************************************
// * DetectorConstruction.cc                                          *
// * Implementation of the post-selection proton experimental         *
// * geometry                                                         *
// *                                                                  *
// * Based on BL4S 2026 proposal specifications:                      *
// * - Phantom: 10cm diameter, 5cm thick PMMA cylinder                *
// * - Inserts: 2cm diameter PVC, PEEK, Al, PMMA reference            *
// * - Tracking: 2 upstream + 2 downstream BL4S DWC planes            *
// * - Optional passive BL4S entrance trigger/PID material package    *
// * - Supporting WEPL studies use simulated entry/exit energy;       *
// *   scattering variance is the primary discrimination signal       *
// ********************************************************************
//

#include "DetectorConstruction.hh"
#include "DetectorMessenger.hh"

#include <cmath>

#include "G4RunManager.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "G4VisAttributes.hh"
#include "G4Colour.hh"
#include "G4SDManager.hh"
#include "G4GeometryManager.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4SolidStore.hh"

DetectorConstruction::DetectorConstruction()
    : G4VUserDetectorConstruction(),
      fWorldMat(nullptr), fPMMA(nullptr), fPVC(nullptr), fPEEK(nullptr),
      fAluminum(nullptr), fG10(nullptr), fKapton(nullptr), fScintillator(nullptr),
      fWorldLog(nullptr),
      fTrackerUpstream1Log(nullptr), fTrackerUpstream2Log(nullptr),
      fTrackerDownstream1Log(nullptr), fTrackerDownstream2Log(nullptr),
      fPhantomLog(nullptr),
      fPVCInsertLog(nullptr), fPEEKInsertLog(nullptr),
      fAlInsertLog(nullptr), fPMMAInsertLog(nullptr),
      fPhantomPhys(nullptr), fPhantomRotation(nullptr),
      fPhantomAngle(0.0),
      fCheckOverlaps(true)
{
    // Geometry parameters from proposal
    
    // Phantom: 10cm diameter, 5cm thick PMMA cylinder
    fPhantomDiameter = 10.0 * cm;
    fPhantomThickness = 5.0 * cm;
    
    // Inserts: 2cm diameter cylindrical inserts
    fInsertDiameter = 2.0 * cm;
    fInsertRadius = fInsertDiameter / 2.0;
    // Place inserts at 3cm from center (to fit 4 inserts in 10cm diameter phantom)
    fInsertOffset = 3.0 * cm;
    
    // Tracking planes: Delay Wire Chambers (DWC)
    // BL4S hardware provides a 10cm x 10cm active area with ~300 um resolution.
    fTrackerSize = 10.0 * cm;
    // Material budget: 200um G10 + 50um Kapton per plane (from proposal)
    // Now modeled as separate layers for accuracy
    fG10Thickness = 200.0 * um;
    fKaptonThickness = 50.0 * um;
    fTriggerScintThickness = 5.0 * mm;
    fCherenkovWindowThickness = 250.0 * um;
    
    // Upstream separation >50cm for lever arm (from proposal: "greater than 50cm")
    fUpstreamSeparation = 60.0 * cm;
    fDownstreamSeparation = 60.0 * cm;
    
    // Positions along beam axis (z=0 at phantom center)
    // Derived from separations to maintain consistency
    fPhantomPos = 0.0 * cm;
    fUpstream2Pos = -40.0 * cm;    // Closest upstream tracker
    fUpstream1Pos = fUpstream2Pos - fUpstreamSeparation;     // Far upstream tracker
    fDownstream1Pos = 40.0 * cm;   // Closest downstream tracker
    fDownstream2Pos = fDownstream1Pos + fDownstreamSeparation; // Far downstream tracker
    
    // Initialize rotation matrix
    fPhantomRotation = new G4RotationMatrix();
    
    // Phantom enabled by default (can be disabled for calibration)
    fPhantomEnabled = true;

    // Fixed BL4S entrance trigger/PID material package enabled by default.
    // This remains a passive material model, not a full detector-response simulation.
    fBeamlinePackageEnabled = true;
    
    // All inserts enabled by default (can be disabled for control measurements)
    fPVCEnabled = true;
    fPEEKEnabled = true;
    fAlEnabled = true;
    fPMMAInsertEnabled = true;
    
    // Create messenger for UI commands
    fMessenger = new DetectorMessenger(this);
}

DetectorConstruction::~DetectorConstruction()
{
    delete fPhantomRotation;
    delete fMessenger;
}

void DetectorConstruction::DefineMaterials()
{
    G4NistManager* nist = G4NistManager::Instance();
    
    // World material: Air
    fWorldMat = nist->FindOrBuildMaterial("G4_AIR");
    
    // Aluminum (standard)
    fAluminum = nist->FindOrBuildMaterial("G4_Al");
    
    // G10 (fiberglass-epoxy composite, FR4) for tracker material budget
    // Real G10/FR4: ~60% SiO2 glass fiber + ~40% epoxy, density ~1.80 g/cm³
    fG10 = new G4Material("G10", 1.80*g/cm3, 5);
    fG10->AddElement(nist->FindOrBuildElement("Si"), 0.2405);
    fG10->AddElement(nist->FindOrBuildElement("O"),  0.2832);
    fG10->AddElement(nist->FindOrBuildElement("C"),  0.3502);
    fG10->AddElement(nist->FindOrBuildElement("H"),  0.0389);
    fG10->AddElement(nist->FindOrBuildElement("N"),  0.0872);
    
    // Kapton (polyimide) for tracker material budget
    fKapton = nist->FindOrBuildMaterial("G4_KAPTON");

    // Plastic scintillator for the fixed BL4S entrance trigger paddles
    fScintillator = nist->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
    
    // ========================================================================
    // PMMA (Polymethyl methacrylate) - C5H8O2
    // Density: 1.18 g/cm³ (proposal specification)
    // X0 = 34.4 cm (radiation length)
    // Used for phantom body and reference insert
    // ========================================================================
    fPMMA = new G4Material("PMMA", 1.18*g/cm3, 3);
    fPMMA->AddElement(nist->FindOrBuildElement("C"), 5);
    fPMMA->AddElement(nist->FindOrBuildElement("H"), 8);
    fPMMA->AddElement(nist->FindOrBuildElement("O"), 2);
    
    // ========================================================================
    // Get elements needed for PVC and PEEK
    // ========================================================================
    G4Element* C = nist->FindOrBuildElement("C");
    G4Element* H = nist->FindOrBuildElement("H");
    G4Element* O = nist->FindOrBuildElement("O");
    G4Element* Cl = nist->FindOrBuildElement("Cl");

    // ========================================================================
    // PVC (Polyvinyl chloride) - (C2H3Cl)n
    // Key feature: Contains CHLORINE (Z=17)
    // Density: 1.40 g/cm³ (rigid uPVC, ISO 1183; tunes WEPL degeneracy with PEEK)
    // X0 = 18.20 cm (PDG formula), Z/A = 0.51201, I = 108.2 eV
    // Higher Z causes stronger MCS; I-value suppresses stopping power
    // ========================================================================
    fPVC = new G4Material("PVC", 1.40*g/cm3, 3);
    fPVC->AddElement(C, 2);   // 2 Carbon
    fPVC->AddElement(H, 3);   // 3 Hydrogen
    fPVC->AddElement(Cl, 1);  // 1 Chlorine (Z=17)

    // ========================================================================
    // PEEK (Polyether ether ketone) - (C19H12O3)n
    // Contains ONLY C, H, O (all Z <= 8)
    // Density: 1.32 g/cm³ (Victrex PEEK 450G commercial standard)
    // X0 = 31.41 cm (PDG formula verified), Z/A = 0.52023, I = 74.05 eV
    // WEPL-degenerate with PVC at < 0.2%: Cl effect on electron density (+4.4%)
    // largely cancels the I-value suppression in the Bethe log factor (-4.4%).
    // X0 ratio PEEK/PVC = 1.73 -> 31% higher scattering RMS for PVC.
    // ========================================================================
    fPEEK = new G4Material("PEEK", 1.32*g/cm3, 3);
    fPEEK->AddElement(C, 19);  // 19 Carbon
    fPEEK->AddElement(H, 12);  // 12 Hydrogen
    fPEEK->AddElement(O,  3);  //  3 Oxygen

    // Print material table
    G4cout << "\n========================================" << G4endl;
    G4cout << "Materials Defined for Proton CT Simulation" << G4endl;
    G4cout << "========================================" << G4endl;
    G4cout << "PMMA (Reference):  density = " << fPMMA->GetDensity()/(g/cm3) << " g/cm3" << G4endl;
    G4cout << "PVC  (Cl, Z=17):   density = " << fPVC->GetDensity()/(g/cm3)
           << " g/cm3,  X0 = 18.20 cm" << G4endl;
    G4cout << "PEEK (C,H,O only): density = " << fPEEK->GetDensity()/(g/cm3)
           << " g/cm3,  X0 = 31.41 cm" << G4endl;
    G4cout << "Aluminum (Hi-Z):   density = " << fAluminum->GetDensity()/(g/cm3) << " g/cm3" << G4endl;
    G4cout << "PVC/PEEK WEPL contrast: < 0.2% (WEPL-degenerate)" << G4endl;
    G4cout << "PVC/PEEK X0 ratio: " << 31.41/18.20 << " -> scatter RMS ratio = "
           << std::sqrt(31.41/18.20) << G4endl;
    G4cout << "========================================\n" << G4endl;
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
    // Clean up old geometry if rebuilding
    G4GeometryManager::GetInstance()->OpenGeometry();
    G4PhysicalVolumeStore::GetInstance()->Clean();
    G4LogicalVolumeStore::GetInstance()->Clean();
    G4SolidStore::GetInstance()->Clean();
    
    DefineMaterials();
    return DefineVolumes();
}

G4VPhysicalVolume* DetectorConstruction::DefineVolumes()
{
    // ========================================================================
    // WORLD VOLUME
    // Large enough to contain entire setup
    // ========================================================================
    G4double worldSizeXY = 1.0 * m;
    G4double worldSizeZ = 4.0 * m;  // Long enough for all components
    
    G4Box* worldSolid = new G4Box("World",
                                   worldSizeXY/2, worldSizeXY/2, worldSizeZ/2);
    
    fWorldLog = new G4LogicalVolume(worldSolid, fWorldMat, "World");
    
    G4VPhysicalVolume* worldPhys = new G4PVPlacement(
        nullptr,                // no rotation
        G4ThreeVector(),        // at origin
        fWorldLog,              // logical volume
        "World",                // name
        nullptr,                // mother volume
        false,                  // no boolean operation
        0,                      // copy number
        fCheckOverlaps);        // checking overlaps
    
    // Make world invisible
    fWorldLog->SetVisAttributes(G4VisAttributes::GetInvisible());
    
    // ========================================================================
    // CONSTRUCT ALL COMPONENTS
    // ========================================================================
    ConstructBeamlinePackage();
    ConstructTrackingPlanes();
    ConstructPhantom();
    
    return worldPhys;
}

void DetectorConstruction::ConstructBeamlinePackage()
{
    // ========================================================================
    // LIGHTWEIGHT BL4S ENTRANCE PACKAGE
    // Represents the fixed entrance trigger/PID stack as passive upstream material
    // before the upstream DWC pair. This conditions the delivered beam phase space
    // without adding explicit mixed-beam or Cherenkov-response simulation.
    // ========================================================================

    if (!fBeamlinePackageEnabled) {
        G4cout << "BL4S entrance trigger/PID package DISABLED" << G4endl;
        return;
    }

    const G4double packageSize = 12.0 * cm;
    const G4double scint1Pos = fUpstream1Pos - 16.0 * cm;
    const G4double scint2Pos = fUpstream1Pos - 12.0 * cm;
    const G4double cher1InPos = fUpstream1Pos - 8.0 * cm;
    const G4double cher1OutPos = fUpstream1Pos - 6.0 * cm;
    const G4double cher2InPos = fUpstream1Pos - 5.0 * cm;
    const G4double cher2OutPos = fUpstream1Pos - 3.0 * cm;

    G4Box* scintSolid = new G4Box("BeamTriggerScint",
                                   packageSize/2, packageSize/2, fTriggerScintThickness/2);
    G4Box* windowSolid = new G4Box("CherenkovWindow",
                                    packageSize/2, packageSize/2, fCherenkovWindowThickness/2);

    G4LogicalVolume* scintLog =
        new G4LogicalVolume(scintSolid, fScintillator, "BeamTriggerScint");
    G4LogicalVolume* windowLog =
        new G4LogicalVolume(windowSolid, fKapton, "CherenkovWindow");

    G4VisAttributes* scintVisAtt = new G4VisAttributes(G4Colour(0.95, 0.85, 0.10, 0.45));
    scintVisAtt->SetForceSolid(true);
    scintLog->SetVisAttributes(scintVisAtt);

    G4VisAttributes* windowVisAtt = new G4VisAttributes(G4Colour(0.55, 0.10, 0.75, 0.35));
    windowVisAtt->SetForceSolid(true);
    windowLog->SetVisAttributes(windowVisAtt);

    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, scint1Pos),
        scintLog, "BeamTriggerScint1", fWorldLog, false, 0, fCheckOverlaps);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, scint2Pos),
        scintLog, "BeamTriggerScint2", fWorldLog, false, 1, fCheckOverlaps);

    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, cher1InPos),
        windowLog, "Cherenkov1WindowIn", fWorldLog, false, 0, fCheckOverlaps);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, cher1OutPos),
        windowLog, "Cherenkov1WindowOut", fWorldLog, false, 1, fCheckOverlaps);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, cher2InPos),
        windowLog, "Cherenkov2WindowIn", fWorldLog, false, 2, fCheckOverlaps);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, cher2OutPos),
        windowLog, "Cherenkov2WindowOut", fWorldLog, false, 3, fCheckOverlaps);

    G4cout << "BL4S entrance trigger/PID package constructed:" << G4endl;
    G4cout << "  Trigger scintillators at z = " << scint1Pos/cm << " and "
           << scint2Pos/cm << " cm" << G4endl;
    G4cout << "  Cherenkov windows from z = " << cher1InPos/cm << " to "
           << cher2OutPos/cm << " cm" << G4endl;
}

void DetectorConstruction::ConstructTrackingPlanes()
{
    // ========================================================================
    // TRACKING PLANES (Delay Wire Chambers - DWC)
    // From proposal:
    // - Resolution: ~300 micrometers
    // - Material budget: 200um G10 + 50um Kapton per plane
    // - Lever arm >50cm between planes
    // - Geometric resolution: ~0.6 mrad (factor 10 below physics signal)
    // ========================================================================
    
    // Separate G10 and Kapton layers as per proposal
    G4Box* g10Solid = new G4Box("G10Layer",
                                 fTrackerSize/2, fTrackerSize/2, fG10Thickness/2);
    G4Box* kaptonSolid = new G4Box("KaptonLayer",
                                    fTrackerSize/2, fTrackerSize/2, fKaptonThickness/2);
    
    // Visualization attributes
    G4VisAttributes* g10VisAtt = new G4VisAttributes(G4Colour(0.0, 0.0, 1.0, 0.5)); // Blue
    g10VisAtt->SetForceSolid(true);
    G4VisAttributes* kaptonVisAtt = new G4VisAttributes(G4Colour(1.0, 0.6, 0.0, 0.5)); // Orange
    kaptonVisAtt->SetForceSolid(true);
    
    // ---- UPSTREAM TRACKER 1 (furthest from phantom) ----
    // G10 layer (200 um)
    fTrackerUpstream1Log = new G4LogicalVolume(g10Solid, fG10, "TrackerUpstream1");
    fTrackerUpstream1Log->SetVisAttributes(g10VisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fUpstream1Pos - fKaptonThickness/2),
        fTrackerUpstream1Log, "TrackerUpstream1", fWorldLog, false, 0, fCheckOverlaps);
    // Kapton layer (50 um)
    G4LogicalVolume* kaptonUp1Log = new G4LogicalVolume(kaptonSolid, fKapton, "KaptonUpstream1");
    kaptonUp1Log->SetVisAttributes(kaptonVisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fUpstream1Pos + fG10Thickness/2),
        kaptonUp1Log, "KaptonUpstream1", fWorldLog, false, 0, fCheckOverlaps);
    
    // ---- UPSTREAM TRACKER 2 (closest to phantom) ----
    fTrackerUpstream2Log = new G4LogicalVolume(g10Solid, fG10, "TrackerUpstream2");
    fTrackerUpstream2Log->SetVisAttributes(g10VisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fUpstream2Pos - fKaptonThickness/2),
        fTrackerUpstream2Log, "TrackerUpstream2", fWorldLog, false, 0, fCheckOverlaps);
    G4LogicalVolume* kaptonUp2Log = new G4LogicalVolume(kaptonSolid, fKapton, "KaptonUpstream2");
    kaptonUp2Log->SetVisAttributes(kaptonVisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fUpstream2Pos + fG10Thickness/2),
        kaptonUp2Log, "KaptonUpstream2", fWorldLog, false, 0, fCheckOverlaps);
    
    // ---- DOWNSTREAM TRACKER 1 (closest to phantom) ----
    fTrackerDownstream1Log = new G4LogicalVolume(g10Solid, fG10, "TrackerDownstream1");
    fTrackerDownstream1Log->SetVisAttributes(g10VisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fDownstream1Pos - fKaptonThickness/2),
        fTrackerDownstream1Log, "TrackerDownstream1", fWorldLog, false, 0, fCheckOverlaps);
    G4LogicalVolume* kaptonDown1Log = new G4LogicalVolume(kaptonSolid, fKapton, "KaptonDownstream1");
    kaptonDown1Log->SetVisAttributes(kaptonVisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fDownstream1Pos + fG10Thickness/2),
        kaptonDown1Log, "KaptonDownstream1", fWorldLog, false, 0, fCheckOverlaps);
    
    // ---- DOWNSTREAM TRACKER 2 (furthest from phantom) ----
    fTrackerDownstream2Log = new G4LogicalVolume(g10Solid, fG10, "TrackerDownstream2");
    fTrackerDownstream2Log->SetVisAttributes(g10VisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fDownstream2Pos - fKaptonThickness/2),
        fTrackerDownstream2Log, "TrackerDownstream2", fWorldLog, false, 0, fCheckOverlaps);
    G4LogicalVolume* kaptonDown2Log = new G4LogicalVolume(kaptonSolid, fKapton, "KaptonDownstream2");
    kaptonDown2Log->SetVisAttributes(kaptonVisAtt);
    new G4PVPlacement(nullptr, G4ThreeVector(0, 0, fDownstream2Pos + fG10Thickness/2),
        kaptonDown2Log, "KaptonDownstream2", fWorldLog, false, 0, fCheckOverlaps);
    
    G4cout << "Tracking planes constructed:" << G4endl;
    G4cout << "  Upstream 1 at z = " << fUpstream1Pos/cm << " cm" << G4endl;
    G4cout << "  Upstream 2 at z = " << fUpstream2Pos/cm << " cm" << G4endl;
    G4cout << "  Upstream lever arm = " << (fUpstream2Pos - fUpstream1Pos)/cm << " cm" << G4endl;
    G4cout << "  Downstream 1 at z = " << fDownstream1Pos/cm << " cm" << G4endl;
    G4cout << "  Downstream 2 at z = " << fDownstream2Pos/cm << " cm" << G4endl;
    G4cout << "  Downstream lever arm = " << (fDownstream2Pos - fDownstream1Pos)/cm << " cm" << G4endl;
}

void DetectorConstruction::ConstructPhantom()
{
    // ========================================================================
    // PHANTOM ASSEMBLY
    // From proposal:
    // - PMMA cylinder: 10cm diameter, 5cm thick
    // - Four 2cm diameter inserts: PVC, PEEK, Aluminum, PMMA reference
    // - Mounted on rotation stage for 60 angular projections
    // ========================================================================
    
    // Check if phantom is enabled (disabled for calibration runs)
    if (!fPhantomEnabled) {
        G4cout << "\nPhantom DISABLED for calibration run (empty target)" << G4endl;
        return;
    }
    
    // Main phantom body (PMMA cylinder)
    G4Tubs* phantomSolid = new G4Tubs("Phantom",
                                       0,                      // inner radius
                                       fPhantomDiameter/2,     // outer radius = 5cm
                                       fPhantomThickness/2,    // half-length = 2.5cm
                                       0.*deg, 360.*deg);      // full cylinder
    
    fPhantomLog = new G4LogicalVolume(phantomSolid, fPMMA, "Phantom");
    
    G4VisAttributes* phantomVisAtt = new G4VisAttributes(G4Colour(0.9, 0.9, 0.9, 0.3)); // Light gray, transparent
    phantomVisAtt->SetForceSolid(true);
    fPhantomLog->SetVisAttributes(phantomVisAtt);
    
    // Set rotation matrix (fresh matrix to avoid cumulative rotation)
    delete fPhantomRotation;
    fPhantomRotation = new G4RotationMatrix();
    fPhantomRotation->rotateZ(fPhantomAngle);
    
    fPhantomPhys = new G4PVPlacement(
        fPhantomRotation,
        G4ThreeVector(0, 0, fPhantomPos),
        fPhantomLog,
        "Phantom",
        fWorldLog,
        false,
        0,
        fCheckOverlaps);
    
    // ========================================================================
    // INSERT CYLINDERS (placed as daughters of phantom)
    // Arranged in a cross pattern at 3cm from center
    // ========================================================================
    
    // Shrink insert half-z by 1 um to avoid coincident boundary surfaces
    // with the mother phantom volume (Geant4 navigator ambiguity fix)
    G4Tubs* insertSolid = new G4Tubs("Insert",
                                      0,                      // inner radius
                                      fInsertRadius,          // outer radius = 1cm
                                      fPhantomThickness/2 - 1e-3*mm,  // epsilon shorter than phantom
                                      0.*deg, 360.*deg);
    
    // ---- PVC INSERT (at +x) ----
    // Critical material: contains Cl (Z=17), expected to scatter ~36% more than PEEK
    if (fPVCEnabled) {
        fPVCInsertLog = new G4LogicalVolume(insertSolid, fPVC, "PVCInsert");
        G4VisAttributes* pvcVisAtt = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0, 0.8)); // Red
        pvcVisAtt->SetForceSolid(true);
        fPVCInsertLog->SetVisAttributes(pvcVisAtt);
        
        new G4PVPlacement(
            nullptr,
            G4ThreeVector(fInsertOffset, 0, 0),  // +x direction
            fPVCInsertLog,
            "PVCInsert",
            fPhantomLog,
            false,
            0,
            fCheckOverlaps);
    } else {
        G4cout << "  PVC insert DISABLED (replaced by PMMA body)" << G4endl;
    }
    
    // ---- PEEK INSERT (at -x) ----
    // WEPL-degenerate reference: only C, H, O (Z <= 8)
    // X0 = 31.41 cm vs PVC X0 = 18.20 cm -> scatter contrast without WEPL contrast
    if (fPEEKEnabled) {
        fPEEKInsertLog = new G4LogicalVolume(insertSolid, fPEEK, "PEEKInsert");
        G4VisAttributes* peekVisAtt = new G4VisAttributes(G4Colour(0.0, 1.0, 0.0, 0.8)); // Green
        peekVisAtt->SetForceSolid(true);
        fPEEKInsertLog->SetVisAttributes(peekVisAtt);

        new G4PVPlacement(
            nullptr,
            G4ThreeVector(-fInsertOffset, 0, 0),  // -x direction
            fPEEKInsertLog,
            "PEEKInsert",
            fPhantomLog,
            false,
            0,
            fCheckOverlaps);
    } else {
        G4cout << "  PEEK insert DISABLED (replaced by PMMA body)" << G4endl;
    }
    
    // ---- ALUMINUM INSERT (at +y) ----
    // High-Z control material (Z=13)
    if (fAlEnabled) {
        fAlInsertLog = new G4LogicalVolume(insertSolid, fAluminum, "AlInsert");
        G4VisAttributes* alVisAtt = new G4VisAttributes(G4Colour(0.7, 0.7, 0.7, 0.8)); // Gray
        alVisAtt->SetForceSolid(true);
        fAlInsertLog->SetVisAttributes(alVisAtt);
        
        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, fInsertOffset, 0),  // +y direction
            fAlInsertLog,
            "AlInsert",
            fPhantomLog,
            false,
            0,
            fCheckOverlaps);
    } else {
        G4cout << "  Aluminum insert DISABLED (replaced by PMMA body)" << G4endl;
    }
    
    // ---- PMMA REFERENCE INSERT (at -y) ----
    // In-situ calibration standard for differential measurements
    if (fPMMAInsertEnabled) {
        fPMMAInsertLog = new G4LogicalVolume(insertSolid, fPMMA, "PMMAInsert");
        G4VisAttributes* pmmaInsVisAtt = new G4VisAttributes(G4Colour(0.0, 0.0, 1.0, 0.8)); // Blue
        pmmaInsVisAtt->SetForceSolid(true);
        fPMMAInsertLog->SetVisAttributes(pmmaInsVisAtt);
        
        new G4PVPlacement(
            nullptr,
            G4ThreeVector(0, -fInsertOffset, 0),  // -y direction
            fPMMAInsertLog,
            "PMMAInsert",
            fPhantomLog,
            false,
            0,
            fCheckOverlaps);
    } else {
        G4cout << "  PMMA reference insert DISABLED (replaced by PMMA body)" << G4endl;
    }
    
    G4cout << "\nPhantom constructed:" << G4endl;
    G4cout << "  PMMA body: " << fPhantomDiameter/cm << " cm diameter x " 
           << fPhantomThickness/cm << " cm thick" << G4endl;
    G4cout << "  Insert diameter: " << fInsertDiameter/cm << " cm" << G4endl;
    G4cout << "  Insert positions: " << fInsertOffset/cm << " cm from center" << G4endl;
    G4cout << "  PVC at (+x), PEEK at (-x), Al at (+y), PMMA ref at (-y)" << G4endl;
    G4cout << "  Current rotation angle: " << fPhantomAngle/deg << " degrees" << G4endl;
}

void DetectorConstruction::ConstructSDandField()
{
    // Sensitive detectors will be handled through SteppingAction
    // for simplicity and flexibility
}

void DetectorConstruction::SetPhantomRotation(G4double angle)
{
    fPhantomAngle = angle;
    
    if (fPhantomPhys) {
        // Update rotation for tomography
        delete fPhantomRotation;
        fPhantomRotation = new G4RotationMatrix();
        fPhantomRotation->rotateZ(angle);
        fPhantomPhys->SetRotation(fPhantomRotation);
        
        // Notify run manager of geometry change
        G4RunManager::GetRunManager()->GeometryHasBeenModified();
        
        G4cout << "Phantom rotated to " << angle/deg << " degrees" << G4endl;
    }
}

void DetectorConstruction::SetPhantomEnabled(G4bool enabled)
{
    fPhantomEnabled = enabled;
    G4cout << "Phantom " << (enabled ? "ENABLED" : "DISABLED (empty target)") << G4endl;
    
    // Rebuild geometry
    G4RunManager::GetRunManager()->ReinitializeGeometry();
}

void DetectorConstruction::SetBeamlinePackageEnabled(G4bool enabled)
{
    fBeamlinePackageEnabled = enabled;
    G4cout << "BL4S entrance trigger/PID package "
           << (enabled ? "ENABLED" : "DISABLED") << G4endl;

    // Rebuild geometry
    G4RunManager::GetRunManager()->ReinitializeGeometry();
}

void DetectorConstruction::SetInsertEnabled(const G4String& insertName, G4bool enabled)
{
    if (insertName == "PVC") {
        fPVCEnabled = enabled;
    } else if (insertName == "PEEK") {
        fPEEKEnabled = enabled;
    } else if (insertName == "Aluminum" || insertName == "Al") {
        fAlEnabled = enabled;
    } else if (insertName == "PMMAref" || insertName == "PMMA") {
        fPMMAInsertEnabled = enabled;
    } else {
        G4cerr << "Unknown insert name: " << insertName << G4endl;
        G4cerr << "Valid names: PVC, PEEK, Al, Aluminum, PMMA, PMMAref" << G4endl;
        return;
    }
    G4cout << insertName << " insert " << (enabled ? "ENABLED" : "DISABLED") << G4endl;
    
    // Rebuild geometry
    G4RunManager::GetRunManager()->ReinitializeGeometry();
}

G4bool DetectorConstruction::GetInsertEnabled(const G4String& insertName) const
{
    if (insertName == "PVC") return fPVCEnabled;
    if (insertName == "PEEK") return fPEEKEnabled;
    if (insertName == "Aluminum" || insertName == "Al") return fAlEnabled;
    if (insertName == "PMMAref" || insertName == "PMMA") return fPMMAInsertEnabled;
    G4cerr << "Unknown insert name: " << insertName << G4endl;
    return false;
}
