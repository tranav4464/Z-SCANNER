//
// ********************************************************************
// * PhysicsList.hh                                                   *
// * Physics list based on FTFP_BERT for hadron therapy               *
// * As specified in the proposal                                     *
// ********************************************************************
//

#ifndef PhysicsList_h
#define PhysicsList_h 1

#include "G4VModularPhysicsList.hh"
#include "globals.hh"

class PhysicsList : public G4VModularPhysicsList
{
public:
    PhysicsList();
    ~PhysicsList() override;

    void SetCuts() override;
};

#endif
