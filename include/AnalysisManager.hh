//
// ********************************************************************
// * AnalysisManager.hh                                               *
// * Manager for ROOT/CSV data output                                 *
// ********************************************************************
//

#ifndef AnalysisManager_h
#define AnalysisManager_h 1

#include "globals.hh"
#include "G4ThreeVector.hh"
#include <fstream>
#include <mutex>

class AnalysisManager
{
public:
    static AnalysisManager* Instance();
    ~AnalysisManager();

    void Book(const G4String& filename);
    void Save();

    // Fill event data
    void FillEvent(
        G4int eventID,
        G4ThreeVector upstream1,
        G4ThreeVector upstream2,
        G4ThreeVector downstream1,
        G4ThreeVector downstream2,
        G4double scatteringAngle,
        G4double thetaX,
        G4double thetaY,
        G4double entryEnergy,
        G4double exitEnergy,
        const G4String& material,
        G4bool nuclearInteraction,
        G4double phantomAngle,
        G4double DCA_mm
    );

private:
    AnalysisManager();
    static AnalysisManager* fInstance;

    std::ofstream fDataFile;
    std::mutex fFileMutex;  // Thread-safe file writing
    G4bool fIsBooked;

};

#endif
