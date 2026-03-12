//
// ********************************************************************
// * PrimaryGeneratorAction.cc                                        *
// * Implementation of post-selection proton beam generator           *
// *                                                                  *
// * Beam parameters from proposal:                                   *
// * - Momentum: 0.7 GeV/c (chosen to maximize CNR while ensuring     *
// *   full penetration)                                              *
// * - Momentum spread: Δp/p = 1% (Gaussian)                          *
// * - Beam divergence: 5 mrad                                        *
// * - Beam spot: 30mm FWHM Gaussian (samples both PVC and PEEK      *
// *   inserts; partial coverage, not uniform illumination)          *
// ********************************************************************
//

#include "PrimaryGeneratorAction.hh"
#include "PrimaryGeneratorMessenger.hh"

#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4ParticleDefinition.hh"
#include "G4SystemOfUnits.hh"
#include "G4PhysicalConstants.hh"
#include "Randomize.hh"

PrimaryGeneratorAction::PrimaryGeneratorAction()
    : G4VUserPrimaryGeneratorAction(),
      fParticleGun(nullptr),
      fMessenger(nullptr)
{
    // Create particle gun with single particle per event.
    // This generator represents the proton-enriched post-selection sample
    // obtained after the standard T9 beamline tuning and PID chain.
    G4int nofParticles = 1;
    fParticleGun = new G4ParticleGun(nofParticles);
    
    // ========================================================================
    // BEAM PARAMETERS FROM PROPOSAL
    // ========================================================================
    
    // Momentum: 0.7 GeV/c
    // "The choice of 0.7 GeV/c beam momentum is deliberate. Lower momenta 
    //  increase scattering contrast but risk stopping protons inside the 
    //  phantom; higher momenta reduce the scattering signal."
    fBeamMomentum = 0.7 * GeV;  // 700 MeV/c
    
    // Momentum spread: 1% Gaussian
    // "Beam Parameters: Δp/p = 1% (Gaussian)"
    fMomentumSpread = 0.01;  // 1%
    
    // Beam divergence: 5 mrad
    // "5 mrad divergence"
    fBeamDivergence = 5.0 * mrad;
    
    // Beam spot size: 30 mm FWHM Gaussian
    // 30 mm FWHM Gaussian beam spot sampling both PVC and PEEK inserts
    // (inserts at ±3 cm are partially covered, not uniformly illuminated)
    // FWHM = 2.355 * sigma, so for 30mm FWHM, sigma = 30/2.355 = 12.74mm
    fBeamSpotSize = 30.0 * mm / 2.355;  // Convert FWHM to sigma
    
    // Get proton definition
    G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
    G4ParticleDefinition* proton = particleTable->FindParticle("proton");
    
    // Set particle type to proton.
    // The raw T9 beam is mixed; the simulation starts after proton selection.
    fParticleGun->SetParticleDefinition(proton);
    
    // Initial position: upstream of first tracker
    // Beam travels along +z direction
    fParticleGun->SetParticlePosition(G4ThreeVector(0, 0, -120*cm));
    
    // Initial direction: along z-axis (will be modified with divergence)
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(0, 0, 1));
    
    // Create messenger for beam parameter commands
    fMessenger = new PrimaryGeneratorMessenger(this);
    
    G4cout << "\n========================================" << G4endl;
    G4cout << "Primary Generator configured:" << G4endl;
    G4cout << "  Particle: proton" << G4endl;
    G4cout << "  Momentum: " << fBeamMomentum/GeV << " GeV/c" << G4endl;
    G4cout << "  Momentum spread: " << fMomentumSpread*100 << "%" << G4endl;
    G4cout << "  Divergence: " << fBeamDivergence/mrad << " mrad" << G4endl;
    G4cout << "  Spot size (sigma): " << fBeamSpotSize/mm << " mm" << G4endl;
    G4cout << "========================================\n" << G4endl;
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
    delete fParticleGun;
    delete fMessenger;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* event)
{
    // ========================================================================
    // GENERATE PROTON WITH REALISTIC BEAM PROPERTIES
    // ========================================================================
    
    // --- Momentum with Gaussian spread ---
    // Sample momentum from Gaussian distribution centered at nominal momentum
    G4double momentum = G4RandGauss::shoot(fBeamMomentum, fBeamMomentum * fMomentumSpread);
    
    // Calculate kinetic energy from momentum
    // E^2 = (pc)^2 + (mc^2)^2
    // T = E - mc^2
    G4double protonMass = fParticleGun->GetParticleDefinition()->GetPDGMass();
    G4double totalEnergy = std::sqrt(momentum*momentum + protonMass*protonMass);
    G4double kineticEnergy = totalEnergy - protonMass;
    
    fParticleGun->SetParticleEnergy(kineticEnergy);
    
    // --- Position with Gaussian beam profile ---
    // Sample x and y positions from Gaussian distribution
    G4double x0 = G4RandGauss::shoot(0.0, fBeamSpotSize);
    G4double y0 = G4RandGauss::shoot(0.0, fBeamSpotSize);
    G4double z0 = -120.0 * cm;  // Start upstream of trackers
    
    fParticleGun->SetParticlePosition(G4ThreeVector(x0, y0, z0));
    
    // --- Direction with beam divergence ---
    // Small angle approximation: theta_x and theta_y are Gaussian
    G4double theta_x = G4RandGauss::shoot(0.0, fBeamDivergence);
    G4double theta_y = G4RandGauss::shoot(0.0, fBeamDivergence);
    
    // Direction vector (normalized)
    // For small angles: dx ≈ theta_x, dy ≈ theta_y, dz ≈ 1
    G4double dx = std::sin(theta_x);
    G4double dy = std::sin(theta_y);
    G4double dz = std::sqrt(1.0 - dx*dx - dy*dy);
    
    fParticleGun->SetParticleMomentumDirection(G4ThreeVector(dx, dy, dz));
    
    // Generate the primary vertex
    fParticleGun->GeneratePrimaryVertex(event);
}
