//
// ********************************************************************
// * PrimaryGeneratorMessenger.cc                                     *
// * Messenger class for beam parameter commands                      *
// ********************************************************************
//

#include "PrimaryGeneratorMessenger.hh"
#include "PrimaryGeneratorAction.hh"

#include "G4UIdirectory.hh"
#include "G4UIcmdWithADoubleAndUnit.hh"
#include "G4UIcmdWithADouble.hh"

PrimaryGeneratorMessenger::PrimaryGeneratorMessenger(PrimaryGeneratorAction* gun)
    : G4UImessenger(),
      fPrimaryGenerator(gun)
{
    fGunDir = new G4UIdirectory("/protonCT/gun/");
    fGunDir->SetGuidance("Beam parameter commands.");
    
    // Beam momentum command
    fMomentumCmd = new G4UIcmdWithADoubleAndUnit("/protonCT/gun/setMomentum", this);
    fMomentumCmd->SetGuidance("Set beam momentum.");
    fMomentumCmd->SetParameterName("momentum", false);
    fMomentumCmd->SetUnitCategory("Energy");  // Momentum has same dimension as Energy/c
    fMomentumCmd->SetDefaultUnit("GeV");
    fMomentumCmd->SetRange("momentum>0.");
    fMomentumCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
    
    // Momentum spread command
    fMomentumSpreadCmd = new G4UIcmdWithADouble("/protonCT/gun/setMomentumSpread", this);
    fMomentumSpreadCmd->SetGuidance("Set fractional momentum spread (e.g., 0.01 for 1%).");
    fMomentumSpreadCmd->SetParameterName("spread", false);
    fMomentumSpreadCmd->SetRange("spread>=0. && spread<1.");
    fMomentumSpreadCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
    
    // Beam divergence command
    fDivergenceCmd = new G4UIcmdWithADoubleAndUnit("/protonCT/gun/setDivergence", this);
    fDivergenceCmd->SetGuidance("Set beam divergence (RMS angle).");
    fDivergenceCmd->SetParameterName("divergence", false);
    fDivergenceCmd->SetUnitCategory("Angle");
    fDivergenceCmd->SetDefaultUnit("mrad");
    fDivergenceCmd->SetRange("divergence>=0.");
    fDivergenceCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
    
    // Beam spot size command
    fSpotSizeCmd = new G4UIcmdWithADoubleAndUnit("/protonCT/gun/setSpotSize", this);
    fSpotSizeCmd->SetGuidance("Set beam spot size (sigma).");
    fSpotSizeCmd->SetParameterName("size", false);
    fSpotSizeCmd->SetUnitCategory("Length");
    fSpotSizeCmd->SetDefaultUnit("mm");
    fSpotSizeCmd->SetRange("size>0.");
    fSpotSizeCmd->AvailableForStates(G4State_PreInit, G4State_Idle);
}

PrimaryGeneratorMessenger::~PrimaryGeneratorMessenger()
{
    delete fMomentumCmd;
    delete fMomentumSpreadCmd;
    delete fDivergenceCmd;
    delete fSpotSizeCmd;
    delete fGunDir;
}

void PrimaryGeneratorMessenger::SetNewValue(G4UIcommand* command, G4String newValue)
{
    if (command == fMomentumCmd) {
        fPrimaryGenerator->SetBeamMomentum(fMomentumCmd->GetNewDoubleValue(newValue));
    }
    else if (command == fMomentumSpreadCmd) {
        fPrimaryGenerator->SetMomentumSpread(fMomentumSpreadCmd->GetNewDoubleValue(newValue));
    }
    else if (command == fDivergenceCmd) {
        fPrimaryGenerator->SetBeamDivergence(fDivergenceCmd->GetNewDoubleValue(newValue));
    }
    else if (command == fSpotSizeCmd) {
        fPrimaryGenerator->SetBeamSpotSize(fSpotSizeCmd->GetNewDoubleValue(newValue));
    }
}
