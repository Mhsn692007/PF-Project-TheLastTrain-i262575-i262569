#include "switches.h"
#include "util.h"
#include "physics.h"

// Door lock mechanics, lifts, and cabinet verification without structures
bool canUseLift1(int fromFloor, int toFloor) {
    //Check if floors are valid
    if ((fromFloor == 1 || fromFloor == 2) && (toFloor == 1 || toFloor == 2)) {
        return true;
    }
    return false;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    //Check floor validity
    if ((fromFloor != 2 && fromFloor != 4 && fromFloor != 5) || (toFloor != 2 && toFloor != 4 && toFloor != 5)) {
        return false;
    }
    if (fromFloor == toFloor) {
        return false;
    }
    //Check if lift2 fixed
    if (lift2Operational) {
        return true;
    }
    //Check if emergency trips left
    else if (emergencyTripsLeft > 0) {
        return true;
    }
    return false;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    //Check if master key in inventory to unlock locked door
    bool hasKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
    if (hasKey) {
        return true;
    }
    return false;
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& score) {
    //Check if fuse item in inventory
    bool hasFuse = hasItem(inventory, inventoryCount, ENT_FUSE);
    if (!hasFuse) {
        return false;
    }
    //Check if fuse already installed
    bool fuseInstalled = objectives[OBJ_FUSE_INSTALLED];
    if (fuseInstalled) {
        return false;
    }
    //Fix fuse box
    //Remove fuse from inventory after use
    bool removeFuse = removeItem(inventory, inventoryCount, ENT_FUSE);
    if (!removeFuse) {
        return false;
    }
    //Set objectives to true
    objectives[OBJ_FUSE_COLLECTED] = true;
    objectives[OBJ_FUSE_INSTALLED] = true;
    objectives[OBJ_LIFT2_ACTIVE] = true;
    //Increment score accordingly
    applyScoreDelta(score, 20);
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    //Check for null pointer
    if (enteredCode == nullptr) {
        return false;
    }
    //Using string compare function from cstring library to compare entered code with correct code
    if (stringEquals(enteredCode, "427") && objectives[OBJ_CLUE_4] && objectives[OBJ_CLUE_2] && objectives[OBJ_CLUE_7]) {
        return true;
    }
    return false;
}