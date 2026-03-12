//
// ********************************************************************
// * DetectorMessenger.cc                                             *
// * Messenger class for detector UI commands                         *
// ********************************************************************
//

#include "DetectorMessenger.hh"
#include "DetectorConstruction.hh"

#include <sstream>

#include "G4UIdirectory.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"
#include "G4UIcmdWithABool.hh"
#include "G4UIcommand.hh"
#include "G4UIparameter.hh"

DetectorMessenger::DetectorMessenger(DetectorConstruction* det)
    : G4UImessenger(),
      fDetectorConstruction(det)
{
    fProtonCTDir = new G4UIdirectory("/protonCT/");
    fProtonCTDir->SetGuidance("Proton CT simulation control commands.");
    
    fDetDir = new G4UIdirectory("/protonCT/det/");
    fDetDir->SetGuidance("Detector geometry commands.");
    
    // Phantom rotation angle command (for tomography)
    fPhantomAngleCmd = new G4UIcmdWithADoubleAndUnit("/protonCT/det/setPhantomAngle", this);
    fPhantomAngleCmd->SetGuidance("Set phantom rotation angle for tomography.");
    fPhantomAngleCmd->SetParameterName("angle", false);
    fPhantomAngleCmd->SetUnitCategory("Angle");
    fPhantomAngleCmd->SetDefaultUnit("deg");
    fPhantomAngleCmd->SetRange("angle>=0. && angle<360.");
    fPhantomAngleCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
    
    // Phantom enable/disable command (for calibration runs)
    fPhantomEnableCmd = new G4UIcmdWithABool("/protonCT/det/setPhantomEnabled", this);
    fPhantomEnableCmd->SetGuidance("Enable/disable phantom for calibration runs.");
    fPhantomEnableCmd->SetGuidance("Set to false for empty-target calibration.");
    fPhantomEnableCmd->SetParameterName("enabled", false);
    fPhantomEnableCmd->AvailableForStates(G4State_PreInit, G4State_Idle);

    // Entrance trigger/PID material package command
    fBeamlinePackageEnableCmd =
        new G4UIcmdWithABool("/protonCT/det/setBeamlinePackageEnabled", this);
    fBeamlinePackageEnableCmd->SetGuidance(
        "Enable/disable the lightweight BL4S entrance trigger/PID material package.");
    fBeamlinePackageEnableCmd->SetGuidance(
        "This models passive upstream material before the upstream DWC pair only.");
    fBeamlinePackageEnableCmd->SetParameterName("enabled", false);
    fBeamlinePackageEnableCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
    
    // Per-insert enable/disable command (for control measurements)
    fInsertEnableCmd = new G4UIcommand("/protonCT/det/setInsertEnabled", this);
    fInsertEnableCmd->SetGuidance("Enable/disable a single insert for control measurements.");
    fInsertEnableCmd->SetGuidance("Usage: /protonCT/det/setInsertEnabled <name> <bool>");
    fInsertEnableCmd->SetGuidance("Names: PVC, PEEK, Al, PMMA");
    G4UIparameter* nameParam = new G4UIparameter("insertName", 's', false);
    nameParam->SetGuidance("Insert name: PVC, PEEK, Al, or PMMA");
    fInsertEnableCmd->SetParameter(nameParam);
    G4UIparameter* boolParam = new G4UIparameter("enabled", 'b', false);
    boolParam->SetGuidance("true to enable, false to disable");
    fInsertEnableCmd->SetParameter(boolParam);
    fInsertEnableCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

DetectorMessenger::~DetectorMessenger()
{
    delete fPhantomAngleCmd;
    delete fPhantomEnableCmd;
    delete fBeamlinePackageEnableCmd;
    delete fInsertEnableCmd;
    delete fDetDir;
    delete fProtonCTDir;
}

void DetectorMessenger::SetNewValue(G4UIcommand* command, G4String newValue)
{
    if (command == fPhantomAngleCmd) {
        fDetectorConstruction->SetPhantomRotation(
            fPhantomAngleCmd->GetNewDoubleValue(newValue));
    }
    else if (command == fPhantomEnableCmd) {
        fDetectorConstruction->SetPhantomEnabled(
            fPhantomEnableCmd->GetNewBoolValue(newValue));
    }
    else if (command == fBeamlinePackageEnableCmd) {
        fDetectorConstruction->SetBeamlinePackageEnabled(
            fBeamlinePackageEnableCmd->GetNewBoolValue(newValue));
    }
    else if (command == fInsertEnableCmd) {
        std::istringstream is(newValue);
        G4String insertName;
        G4bool enabled;
        is >> insertName >> std::boolalpha >> enabled;
        // Handle "true"/"false" or "1"/"0"
        if (newValue.find("false") != std::string::npos || newValue.find("0") != std::string::npos) {
            enabled = false;
        } else {
            enabled = true;
        }
        fDetectorConstruction->SetInsertEnabled(insertName, enabled);
    }
}
