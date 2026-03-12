//
// ********************************************************************
// * RunAction.cc                                                     *
// * Run action implementation for data collection                    *
// ********************************************************************
//

#include "RunAction.hh"
#include "AnalysisManager.hh"

#include "G4Run.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"

RunAction::RunAction()
    : G4UserRunAction()
{
}

RunAction::~RunAction()
{
}

void RunAction::BeginOfRunAction(const G4Run* run)
{
    // Get run ID
    G4int runID = run->GetRunID();
    
    // Only Master thread handles file output
    if (IsMaster()) {
        G4cout << "\n========================================" << G4endl;
        G4cout << "Starting Run " << runID << G4endl;
        G4cout << "Number of events: " << run->GetNumberOfEventToBeProcessed() << G4endl;
        G4cout << "========================================\n" << G4endl;
        
        // Book analysis output file
        std::stringstream filename;
        filename << "protonct_run" << runID << ".csv";
        AnalysisManager::Instance()->Book(filename.str());
    }
    
    // Inform the runManager to save random number seed
    G4RunManager::GetRunManager()->SetRandomNumberStore(false);
}

void RunAction::EndOfRunAction(const G4Run* run)
{
    G4int nofEvents = run->GetNumberOfEvent();
    if (nofEvents == 0) return;
    
    // Only Master thread handles file output and summary
    if (IsMaster()) {
        G4cout << "\n========================================" << G4endl;
        G4cout << "Run " << run->GetRunID() << " completed" << G4endl;
        G4cout << "Events processed: " << nofEvents << G4endl;
        G4cout << "========================================\n" << G4endl;
        
        // Save data (analysis done in Python)
        AnalysisManager::Instance()->Save();
    }
}
