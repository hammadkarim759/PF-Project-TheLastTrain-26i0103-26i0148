#include "switches.h"
#include "physics.h"
#include "util.h"
#include <iostream>
using namespace std;

// Door lock mechanics, lifts, and cabinet verification without structures

// lift 1 only runs b/w floor 1 and floor 2
bool canUseLift1(int fromFloor, int toFloor)
{
    if (fromFloor == 1 && toFloor == 2)
    {
        return true;
    }
    if (fromFloor == 2 && toFloor == 1)
    {
        return true;
    }
    return false;
}

// lift 2 stops at floor 2, 4 and 5 (skips floor 3)
// will works if fuse is installed or if an emergency trip is left
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    bool fromHasLift = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool toHasLift = (toFloor == 2 || toFloor == 4 || toFloor == 5);

    if (fromHasLift == false || toHasLift == false || fromFloor == toFloor)
    {
        return false;
    }

    if (lift2Operational == true)
    {
        return true;
    }
    if (emergencyTripsLeft > 0)
    {
        return true;
    }
    return false;
}

// lockedd door on floor 3 opens only with the Master KeY
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

// putsfuse in the control panel, will repairs lift 2
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score)
{
    if (hasItem(inventory, inventoryCount, ENT_FUSE) == false)
    {
        return false;
    }
    if (objectives[OBJ_FUSE_INSTALLED] == true)
    {
        return false;
    }

    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    return true;
}

// will bw right only and only if all 3 clues are found ANDD the digits are 427 :)
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_CLUE_4] == false || objectives[OBJ_CLUE_2] == false || objectives[OBJ_CLUE_7] == false)
    {
        return false;
    }
    return stringEquals(enteredCode, CABINET_CODE);
}