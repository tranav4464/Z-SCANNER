//
// ********************************************************************
// * DetectorMessenger.hh                                             *
// * Messenger class for detector commands                            *
// ********************************************************************
//

#ifndef DetectorMessenger_h
#define DetectorMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class DetectorConstruction;
class G4UIdirectory;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithADouble;
class G4UIcmdWithABool;
class G4UIcommand;

class DetectorMessenger : public G4UImessenger
{
public:
    DetectorMessenger(DetectorConstruction* det);
    ~DetectorMessenger() override;

    void SetNewValue(G4UIcommand* command, G4String newValue) override;

private:
    DetectorConstruction* fDetectorConstruction;

    G4UIdirectory* fProtonCTDir;
    G4UIdirectory* fDetDir;
    
    G4UIcmdWithADoubleAndUnit* fPhantomAngleCmd;
    G4UIcmdWithABool* fPhantomEnableCmd;
    G4UIcmdWithABool* fBeamlinePackageEnableCmd;
    G4UIcommand* fInsertEnableCmd;
};

#endif
