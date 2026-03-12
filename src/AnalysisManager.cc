//
// ********************************************************************
// * AnalysisManager.cc                                               *
// * Analysis manager for data output and statistics                  *
// *                                                                  *
// * From proposal:                                                   *
// * "Scattering width is quantified using truncated RMS estimators   *
// * with outlier rejection to suppress non-Gaussian nuclear          *
// * interaction tails."                                              *
// ********************************************************************
//

#include "AnalysisManager.hh"

#include "G4SystemOfUnits.hh"

#include <iomanip>

AnalysisManager* AnalysisManager::fInstance = nullptr;

AnalysisManager* AnalysisManager::Instance()
{
    if (!fInstance) {
        fInstance = new AnalysisManager();
    }
    return fInstance;
}

AnalysisManager::AnalysisManager()
    : fIsBooked(false)
{
}

AnalysisManager::~AnalysisManager()
{
    if (fDataFile.is_open()) {
        fDataFile.close();
    }
    fInstance = nullptr;
}

void AnalysisManager::Book(const G4String& filename)
{
    if (fIsBooked) {
        fDataFile.close();
    }
    
    fDataFile.open(filename);
    
    if (!fDataFile.is_open()) {
        G4cerr << "ERROR: Cannot open output file: " << filename << G4endl;
        return;
    }
    
    // Write CSV header
    fDataFile << "EventID,";
    fDataFile << "Up1_X,Up1_Y,Up1_Z,";
    fDataFile << "Up2_X,Up2_Y,Up2_Z,";
    fDataFile << "Down1_X,Down1_Y,Down1_Z,";
    fDataFile << "Down2_X,Down2_Y,Down2_Z,";
    fDataFile << "ScatterAngle_mrad,";
    fDataFile << "ThetaX_mrad,ThetaY_mrad,";
    fDataFile << "EntryEnergy_MeV,ExitEnergy_MeV,";
    fDataFile << "Material,";
    fDataFile << "NuclearInteraction,";
    fDataFile << "PhantomAngle_deg,";
    fDataFile << "DCA_mm" << std::endl;
    
    fIsBooked = true;
    
    G4cout << "Data file opened: " << filename << G4endl;
}

void AnalysisManager::Save()
{
    if (fDataFile.is_open()) {
        fDataFile.close();
        G4cout << "Data file saved and closed." << G4endl;
    }
    fIsBooked = false;
}

void AnalysisManager::FillEvent(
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
    G4double DCA_mm)
{
    if (!fIsBooked) return;

    // CRITICAL FIX: Thread-safe file writing
    // Lock mutex to prevent multiple threads from writing simultaneously
    std::lock_guard<std::mutex> lock(fFileMutex);

    fDataFile << eventID << ",";
    fDataFile << std::fixed << std::setprecision(4);
    fDataFile << upstream1.x()/mm << "," << upstream1.y()/mm << "," << upstream1.z()/mm << ",";
    fDataFile << upstream2.x()/mm << "," << upstream2.y()/mm << "," << upstream2.z()/mm << ",";
    fDataFile << downstream1.x()/mm << "," << downstream1.y()/mm << "," << downstream1.z()/mm << ",";
    fDataFile << downstream2.x()/mm << "," << downstream2.y()/mm << "," << downstream2.z()/mm << ",";
    fDataFile << std::setprecision(6);
    fDataFile << scatteringAngle/mrad << ",";
    fDataFile << thetaX/mrad << "," << thetaY/mrad << ",";
    fDataFile << entryEnergy/MeV << "," << exitEnergy/MeV << ",";
    fDataFile << material << ",";
    fDataFile << (nuclearInteraction ? 1 : 0) << ",";
    fDataFile << phantomAngle/deg << ",";
    fDataFile << DCA_mm << std::endl;
    // Mutex automatically released when lock_guard goes out of scope
}




