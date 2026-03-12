//
// ********************************************************************
// * PrimaryGeneratorAction.hh                                        *
// * Post-selection proton beam generator for T9 beamline simulation  *
// *                                                                  *
// * Beam parameters from proposal:                                   *
// * - Momentum: 0.7 GeV/c                                            *
// * - Momentum spread: 1% Gaussian                                   *
// * - Divergence: 5 mrad                                             *
// * - Spot size: 30mm Gaussian                                       *
// ********************************************************************
//

#ifndef PrimaryGeneratorAction_h
#define PrimaryGeneratorAction_h 1

#include "G4VUserPrimaryGeneratorAction.hh"
#include "G4ParticleGun.hh"
#include "globals.hh"

class G4ParticleGun;
class G4Event;
class PrimaryGeneratorMessenger;

class PrimaryGeneratorAction : public G4VUserPrimaryGeneratorAction
{
public:
    PrimaryGeneratorAction();
    ~PrimaryGeneratorAction() override;

    void GeneratePrimaries(G4Event* event) override;

    // Access to particle gun
    const G4ParticleGun* GetParticleGun() const { return fParticleGun; }

    // Setters for beam parameters
    void SetBeamMomentum(G4double mom) { fBeamMomentum = mom; }
    void SetMomentumSpread(G4double spread) { fMomentumSpread = spread; }
    void SetBeamDivergence(G4double div) { fBeamDivergence = div; }
    void SetBeamSpotSize(G4double size) { fBeamSpotSize = size; }

    // Getters
    G4double GetBeamMomentum() const { return fBeamMomentum; }
    G4double GetMomentumSpread() const { return fMomentumSpread; }
    G4double GetBeamDivergence() const { return fBeamDivergence; }
    G4double GetBeamSpotSize() const { return fBeamSpotSize; }

private:
    G4ParticleGun* fParticleGun;
    PrimaryGeneratorMessenger* fMessenger;

    // Beam parameters (from proposal)
    G4double fBeamMomentum;     // 0.7 GeV/c
    G4double fMomentumSpread;   // 1% = 0.01
    G4double fBeamDivergence;   // 5 mrad
    G4double fBeamSpotSize;     // 30 mm FWHM -> sigma
};

#endif
