//
// ********************************************************************
// * ActionInitialization.cc                                          *
// * User action initialization                                       *
// ********************************************************************
//

#include "ActionInitialization.hh"
#include "PrimaryGeneratorAction.hh"
#include "RunAction.hh"
#include "EventAction.hh"
#include "SteppingAction.hh"

ActionInitialization::ActionInitialization()
    : G4VUserActionInitialization()
{
}

ActionInitialization::~ActionInitialization()
{
}

void ActionInitialization::BuildForMaster() const
{
    // Run action for master thread (for multi-threading)
    SetUserAction(new RunAction());
}

void ActionInitialization::Build() const
{
    // Primary generator
    SetUserAction(new PrimaryGeneratorAction());
    
    // Run action
    SetUserAction(new RunAction());
    
    // Event action
    EventAction* eventAction = new EventAction();
    SetUserAction(eventAction);
    
    // Stepping action
    SetUserAction(new SteppingAction(eventAction));
}
