//
// ********************************************************************
// * PhysicsList.cc                                                   *
// * Implementation of FTFP_BERT physics list                         *
// *                                                                  *
// * From proposal: "Physics List: FTFP_BERT (standard for hadron     *
// * therapy)"                                                        *
// *                                                                  *
// * FTFP_BERT is the recommended physics list for:                   *
// * - Hadron therapy applications                                    *
// * - Proton interactions in the 1 MeV - 100 GeV range               *
// * - Accurate multiple Coulomb scattering                           *
// ********************************************************************
//

#include "PhysicsList.hh"

#include "G4DecayPhysics.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4EmExtraPhysics.hh"
#include "G4IonPhysics.hh"
#include "G4StoppingPhysics.hh"
#include "G4HadronElasticPhysics.hh"
#include "G4HadronPhysicsFTFP_BERT.hh"
#include "G4NeutronTrackingCut.hh"

#include "G4SystemOfUnits.hh"

PhysicsList::PhysicsList()
    : G4VModularPhysicsList()
{
    // Default cut value
    SetDefaultCutValue(0.1*mm);
    
    G4int ver = 1;  // Verbosity level
    SetVerboseLevel(ver);
    
    // ========================================================================
    // FTFP_BERT Physics List Components
    // ========================================================================
    
    // EM Physics - Option 4 provides best accuracy for MCS
    // Critical for accurate multiple Coulomb scattering simulation
    RegisterPhysics(new G4EmStandardPhysics_option4(ver));
    
    // Decay physics
    RegisterPhysics(new G4DecayPhysics(ver));
    
    // Hadron elastic physics
    RegisterPhysics(new G4HadronElasticPhysics(ver));
    
    // Hadron inelastic physics - FTFP_BERT
    // BERT (Bertini cascade) for E < 5 GeV
    // FTFP (Fritiof Precompound) for E > 3 GeV
    RegisterPhysics(new G4HadronPhysicsFTFP_BERT(ver));
    
    // Stopping physics (for stopping particles)
    RegisterPhysics(new G4StoppingPhysics(ver));
    
    // Ion physics
    RegisterPhysics(new G4IonPhysics(ver));
    
    // Neutron tracking cut
    RegisterPhysics(new G4NeutronTrackingCut(ver));
    
    // Extra EM physics (synchrotron radiation, etc.)
    RegisterPhysics(new G4EmExtraPhysics(ver));
    
    G4cout << "\n========================================" << G4endl;
    G4cout << "Physics List: FTFP_BERT configured" << G4endl;
    G4cout << "- EM Physics: Option 4 (best MCS accuracy)" << G4endl;
    G4cout << "- Hadronic: FTFP_BERT (standard for hadron therapy)" << G4endl;
    G4cout << "========================================\n" << G4endl;
}

PhysicsList::~PhysicsList()
{
}

void PhysicsList::SetCuts()
{
    // Set production cuts
    // These are important for accurate simulation of low-energy secondaries
    
    // Use default cut for all particles
    SetCutsWithDefault();
    
    // For proton CT, we want accurate tracking in the phantom region
    // Lower cuts give better accuracy but slower simulation
    
    // Production cut for gammas (important for EM showers)
    SetCutValue(0.1*mm, "gamma");
    
    // Production cut for electrons (important for delta rays)
    SetCutValue(0.1*mm, "e-");
    
    // Production cut for positrons
    SetCutValue(0.1*mm, "e+");
    
    // Production cut for protons
    SetCutValue(0.1*mm, "proton");
    
    // Print cut values
    DumpCutValuesTable();
}
