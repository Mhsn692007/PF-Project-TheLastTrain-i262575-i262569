#include "physics.h"
#include "state.h"
#include "util.h"
#include <cstdlib>

// Movement validation and resource adjustments without structures
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char& outConnType) {
    //Floor and Room validation
    if (fromF > 5 || fromF < 1 || toF > 5 || toF < 1 || fromR > 4 || fromR < 1 || toR > 4 || toR < 1) {
        return false;
    }
    //Checking if rooms are on same floor
    if (fromF != toF) {
        return false;
    }
    //Checking if rooms are adjacent
    if (abs(fromR - toR) != 1) {
        return false;
    }
    //Checking if there is a connection
    int roomIndex = (fromR < toR) ? fromR : toR;
    char conn = horizontalConn[fromF - 1][roomIndex- 1];
    if (conn == CONN_DOOR || conn == CONN_LOCKED_DOOR || conn == CONN_WINDOW) {
        outConnType = conn;
        return true;
    }
    else {
        outConnType = conn;
        return false;
    }
}

bool canTraverse(int targetFloor, int targetRoom, char connType, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft, bool lift2Operational) {
    if (targetFloor > 5 || targetFloor < 1 || targetRoom > 4 || targetRoom < 1) {
        return false;
    }
    bool hasKey, hasCard, hasPass;
    //Handling door and window
    if (connType == CONN_DOOR || connType == CONN_WINDOW) {
        return true;
    }
    //Handling locked door
    if (connType == CONN_LOCKED_DOOR) {
        if (targetFloor != 3 || (targetRoom != 1 && targetRoom != 2)) {
            return false;
        }
        hasKey = hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
        if (hasKey) {
            return true;
        }
    }
    //Handling lift 1
    if (connType == CONN_LIFT_1) {
        if ((targetFloor == 1 || targetFloor == 2) && (targetRoom == 2 || targetRoom == 3)) {
            return true;
        }
    }
    //Handling lift 2
    if (connType == CONN_LIFT_2) {
        hasCard = hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
        hasPass = hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
        if ((targetFloor == 2 || targetFloor == 4 || targetFloor == 5) && targetRoom == 4) {
            if (lift2Operational && hasPass) {
                return true;
            }
            else if (!lift2Operational && hasCard && emergencyTripsLeft > 0) {
                return true;
            }
        }
    }
    //Handling staircase 1
    if (connType == CONN_STAIRCASE_1) {
        if ((targetFloor == 1 || targetFloor == 2) && targetRoom == 1) {
            return true;
        }
    }
    //Handling staircase 2
    if (connType == CONN_STAIRCASE_2) {
        if ((targetFloor == 3 || targetFloor == 2) && targetRoom == 1) {
            return true;
        }
    }
    //Handling staircase 3
    if (connType == CONN_STAIRCASE_3) {
        if ((targetFloor == 5 || targetFloor == 4) && targetRoom == 1) {
            return true;
        }
    }
    return false;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    time += deltaTime;
    time = clampInt(time, 0, MAX_TIME);
    energy += deltaEnergy;
    energy = clampInt(energy, 0, MAX_ENERGY);
}

void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    //Inventory count validation
    if (inventoryCount > MAX_INVENTORY_CAPACITY || inventoryCount < 0) {
        return false;
    }
    //Loop to check item in inventory
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            return true;
        }
    }
    //Returning false if not found
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    //inventory validation
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    //Add item to the free index at next free position which will be at index inventorycount
    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    //Validation
    if (inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY) {
        return false;
    }
    //Loop through entire inventory to find required item
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {
            //Remove item
            inventory[i] = ' ';
            //Loop to keep inventory organized
            for (int j = i; j < inventoryCount - 1; j++) {
                inventory[j] = inventory[j+1];
                inventory[j+1] = ' ';
            }
            inventoryCount--;
            return true;
        }
    }
    return false;
}