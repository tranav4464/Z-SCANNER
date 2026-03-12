//
// ********************************************************************
// * ProtonCT - Proton Computed Tomography Simulation                 *
// * Based on BL4S 2026 Proposal: "Two Ways of Seeing"                *
// *                                                                  *
// * Simulates proton multiple Coulomb scattering in phantoms         *
// * containing PVC, PEEK, Aluminum, and PMMA materials               *
// *                                                                  *
// * Beam: 0.7 GeV/c selected-proton sample at CERN T9                *
// ********************************************************************
//

#include "DetectorConstruction.hh"
#include "ActionInitialization.hh"
#include "PhysicsList.hh"

#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4UIExecutive.hh"
#include "G4SteppingVerbose.hh"
#include "Randomize.hh"

int main(int argc, char** argv)
{
    // Detect interactive mode (if no arguments) and define UI session
    G4UIExecutive* ui = nullptr;
    if (argc == 1) {
        ui = new G4UIExecutive(argc, argv);
    }

    // Set random seed based on system time for different runs
    CLHEP::HepRandom::setTheEngine(new CLHEP::RanecuEngine);
    G4long seed = time(NULL);
    CLHEP::HepRandom::setTheSeed(seed);

    // Use G4SteppingVerboseWithUnits for verbose output
    G4int precision = 4;
    G4SteppingVerbose::UseBestUnit(precision);

    // Construct the run manager
    auto* runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::Default);

    // Set mandatory initialization classes
    
    // Detector construction - Phantom + Tracking planes
    runManager->SetUserInitialization(new DetectorConstruction());

    // Physics list - FTFP_BERT as specified for hadron therapy
    runManager->SetUserInitialization(new PhysicsList());

    // User action initialization
    runManager->SetUserInitialization(new ActionInitialization());

    // Initialize visualization
    G4VisManager* visManager = new G4VisExecutive;
    visManager->Initialize();

    // Get the pointer to the User Interface manager
    G4UImanager* UImanager = G4UImanager::GetUIpointer();

    // Process macro or start UI session
    if (!ui) {
        // Batch mode
        G4String command = "/control/execute ";
        G4String fileName = argv[1];
        UImanager->ApplyCommand(command + fileName);
    }
    else {
        // Interactive mode
        UImanager->ApplyCommand("/control/execute macros/init_vis.mac");
        ui->SessionStart();
        delete ui;
    }

    // Job termination
    delete visManager;
    delete runManager;
    
    return 0;
}
