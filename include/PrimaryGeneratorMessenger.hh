//
// ********************************************************************
// * PrimaryGeneratorMessenger.hh                                     *
// * Messenger class for beam parameter commands                      *
// ********************************************************************
//

#ifndef PrimaryGeneratorMessenger_h
#define PrimaryGeneratorMessenger_h 1

#include "G4UImessenger.hh"
#include "globals.hh"

class PrimaryGeneratorAction;
class G4UIdirectory;
class G4UIcmdWithADoubleAndUnit;
class G4UIcmdWithADouble;

class PrimaryGeneratorMessenger : public G4UImessenger
{
public:
    PrimaryGeneratorMessenger(PrimaryGeneratorAction* gun);
    ~PrimaryGeneratorMessenger() override;

    void SetNewValue(G4UIcommand* command, G4String newValue) override;

private:
    PrimaryGeneratorAction* fPrimaryGenerator;

    G4UIdirectory* fGunDir;
    
    G4UIcmdWithADoubleAndUnit* fMomentumCmd;
    G4UIcmdWithADouble* fMomentumSpreadCmd;
    G4UIcmdWithADoubleAndUnit* fDivergenceCmd;
    G4UIcmdWithADoubleAndUnit* fSpotSizeCmd;
};

#endif
