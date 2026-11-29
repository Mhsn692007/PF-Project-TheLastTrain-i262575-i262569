#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

// Modular simulation loop using primitive variables
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (time == 0 || energy == 0) {
        return true;
    }
    else if (objectives[OBJ_MISSION_WON] == true) {
        return true;
    }
    else{
        return false;
    }
}

bool handleMoveCommand(int targetFloor, int targetRoom, int& currentFloor, int& currentRoom, int& energy, int& time, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int& emergencyTripsLeft, bool lift2Operational, int& score, bool objectives[NUM_OBJECTIVES], bool& lockedDoorUnlocked, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
    //Floor validation
    if (targetFloor > 5 || targetFloor < 1 || targetRoom > 4 || targetRoom < 1) {
        return false;
    }
    if (currentFloor == targetFloor && targetRoom == currentRoom) {
        return false;
    }

    //Horizontal Connections
    char outConnType;
    bool connected = isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, outConnType);
    //Handling locked doors
    if (connected && outConnType == CONN_LOCKED_DOOR) {
        if (currentFloor != 3 || (currentRoom != 1 && currentRoom != 2)) {
            return false;
        }
        if (!lockedDoorUnlocked) {
            if (!handleUseCommand(ENT_MASTER_KEY, currentFloor, currentRoom, energy, time, score, inventory, inventoryCount, objectives, lockedDoorUnlocked, roomEntities, entityCount)) {
                return false;
            }
        }
        if (!canTraverse(targetFloor, targetRoom, outConnType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
            return false;
        }
        lockedDoorUnlocked = true;
    }
    //Staircases and Lifts
    if (!connected) {
        //Staircases
        if (targetRoom == 1 && currentRoom == 1) {
            //Stair 1
            if ((targetFloor == 1 && currentFloor == 2) || (currentFloor == 1 && targetFloor == 2)) {
                outConnType = CONN_STAIRCASE_1;
                connected = true;
            }
            //Stair 2
            else if ((currentFloor == 2 && targetFloor == 3) || (currentFloor == 3 && targetFloor == 2)) {
                outConnType = CONN_STAIRCASE_2;
                connected = true;
            }
            //Stair 3
            else if ((currentFloor == 4 && targetFloor == 5) || (currentFloor == 5 && targetFloor == 4)) {
                outConnType = CONN_STAIRCASE_3;
                connected = true;
            }
        }
        
        //Lifts
        //Lift 1
        else if ((currentRoom == 2 || currentRoom == 3) && (currentFloor == 1 || currentFloor == 2) && currentFloor != targetFloor) {
            outConnType = CONN_LIFT_1;
            connected = canUseLift1(currentFloor, targetFloor) && canTraverse(targetFloor, targetRoom, outConnType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
        }
        //Lift 2
        else if(currentRoom == 4 && (currentFloor == 2 || currentFloor == 5 || currentFloor == 4) && currentFloor != targetFloor) {
            outConnType = CONN_LIFT_2;
            connected = canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft) && canTraverse(targetFloor, targetRoom, outConnType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
        }
    }

    //Movement Costs
    if (connected) {
        if (outConnType == CONN_DOOR || outConnType == CONN_STAIRCASE_1 || outConnType == CONN_STAIRCASE_2 || outConnType == CONN_STAIRCASE_3 || outConnType == CONN_LOCKED_DOOR) {
            applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
        }
        else if (outConnType == CONN_WINDOW) {
            applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
        }
        else if (outConnType == CONN_LIFT_1 || outConnType == CONN_LIFT_2) {
            applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
        }

        //Resource Updating
        if (outConnType == CONN_LIFT_2 && !lift2Operational) {
            emergencyTripsLeft--;
        }

        //Updating Player position
        currentFloor = targetFloor;
        currentRoom = targetRoom;
    }
    else {
        return false;
    }

    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom, int& energy, int& time, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount, bool objectives[NUM_OBJECTIVES], int& score) {
    //Room and floor validation
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
        return false;
    }
    //Inspection costs
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    //Display entities in room
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES]) {
    //Validation
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1) {
        return false;
    }
    //Checking for item in room
    bool hasitem = false;
    for (int i = 0; i < entityCount; i++) {
        if (itemSymbol == roomEntities[currentFloor - 1][currentRoom - 1][i]) {
            hasitem = true;
        }
    }
    //If item not in room or inventory full
    if (!hasitem || inventoryCount >= MAX_INVENTORY_CAPACITY) {
        return false;
    }
    //Adding item to inventory
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED]) {
        return false;
    }
    if (!addItem(inventory, inventoryCount, itemSymbol)) {
        return false;
    }
    //Removing item from the room
    for (int i = 0; i < entityCount; i++) {
        if (itemSymbol == roomEntities[currentFloor - 1][currentRoom - 1][i]) {
            roomEntities[currentFloor - 1][currentRoom - 1][i] = ' ';
            for (int j = i; j < entityCount - 1; j++) {
                roomEntities[currentFloor - 1][currentRoom - 1][j] = roomEntities[currentFloor - 1][currentRoom - 1][j+1];
                roomEntities[currentFloor - 1][currentRoom - 1][j+1] = ' ';
            }
            break;
        }
    }
    entityCount--;
    //Updating time and energy
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    //Updating objectives and scores
    switch (itemSymbol) {
        case ENT_MASTER_KEY:
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
            break;
        case ENT_CLUE_4:
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            break;
        case ENT_CLUE_2:
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            break;
        case ENT_CLUE_7:
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            break;
        case ENT_CABINET_TRAIN_KEY:
            if (!objectives[OBJ_CABINET_UNLOCKED]) {
                return false;
            }
            objectives[OBJ_TRAIN_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
            break;
        case ENT_FUSE:
            objectives[OBJ_FUSE_COLLECTED] = true;
            break;
        case ENT_LIFT_PASS:
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            break;
        case ENT_CAT_CARRIER:
            objectives[OBJ_CAT_CARRIER] = true;
            break;
        case ENT_ENERGY_PACK:
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            removeItem(inventory, inventoryCount, itemSymbol);
            break;
        case ENT_EMERGENCY_TOOLKIT:
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            removeItem(inventory, inventoryCount, itemSymbol);
            break;
        case ENT_OBSERVATION_TOKEN:
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            removeItem(inventory, inventoryCount, itemSymbol);
            break;
        default:
            break;
    }
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], bool& lockedDoorUnlocked, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
    //Validation
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR) {
        return false;
    }
    //Checking if item exists in inventory
    bool inInventory = false;
    for (int i = 0; i < inventoryCount; i++) {
        if (itemSymbol == inventory[i]) {
            inInventory = true;
        }
    }
    if (!inInventory) {
        return false;
    }
    //Checking if item can be used in current room
    switch (itemSymbol) {
        case ENT_MASTER_KEY:
            if (currentFloor != 3 || (currentRoom != 1 && currentRoom != 2 || lockedDoorUnlocked)) {
                return false;
            }
            break;
        case ENT_FUSE:
            if (currentFloor != 3 || currentRoom != 4) {
                return false;
            }
            if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
                return false;
            }
            break;
        case ENT_MEDICAL_KIT:
            if (currentFloor != 4 || currentRoom != 1) {
                return false;
            }
            objectives[OBJ_PASSENGER_RESCUED] = true;
            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
            removeItem(inventory, inventoryCount, itemSymbol);
            entityCount = 0;
            roomEntities[currentFloor - 1][currentRoom - 1][0] = ENT_NONE;
            break;
        case ENT_CAT_CARRIER:
            if (currentFloor != 3 || currentRoom != 3) {
                return false;
            }
            removeItem(inventory, inventoryCount, itemSymbol);
            addItem(inventory, inventoryCount, ENT_CAT);
            objectives[OBJ_CAT_SECURED] = true;
            applyScoreDelta(score, SCORE_SECURE_CAT);
            for (int i = 0; i < entityCount; i++) {
                if (ENT_CAT == roomEntities[currentFloor - 1][currentRoom - 1][i]) {
                    roomEntities[currentFloor - 1][currentRoom - 1][i] = ' ';
                    for (int j = i; j < entityCount - 1; j++) {
                        roomEntities[currentFloor - 1][currentRoom - 1][j] = roomEntities[currentFloor - 1][currentRoom - 1][j+1];
                        roomEntities[currentFloor - 1][currentRoom - 1][j+1] = ' ';
                    }
                    break;
                }
            }
            entityCount--;
            break;
        default:
            return false;
    }
    //Apply energy and time cost
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom, bool objectives[NUM_OBJECTIVES], int& score, char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int& entityCount) {
    //Validation
    if (currentFloor < 1 || currentFloor > NUM_FLOORS || currentRoom > ROOMS_PER_FLOOR || currentRoom < 1) {
        return false;
    }
    if (currentFloor != 5 || currentRoom != 1) {
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        return false;
    }

    //Checking if player has all three codes
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        return false;
    }
    //Check if code is correct
    if (!verifyCabinetCode(code, objectives)) {
        return false;
    }
    //Mark cabinet as unlocked
    objectives[OBJ_CABINET_UNLOCKED] = true;
    //Award points
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    return true;
}

bool checkVictoryConditions(const bool objectives[NUM_OBJECTIVES], int playerFloor, int playerRoom, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    if (objectives[OBJ_PASSENGER_RESCUED] && objectives[OBJ_CAT_SECURED] && objectives[OBJ_LIFT2_ACTIVE] && objectives[OBJ_LIFT_PASS] && objectives[OBJ_CABINET_UNLOCKED] && hasItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY) && playerFloor == 5 && playerRoom == 2) {
        return true;
    }
    return false;
}

void runSimulation(int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    //Setting a flag for locked door use
    bool lockedDoorUnlocked = false;
    //Running loop till mission failure or success
    while (!objectives[OBJ_MISSION_FAILED] && !objectives[OBJ_MISSION_WON]) {
        //Rendering required details
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderAsciiBuilding(playerFloor, playerRoom, roomEntities, entityCounts);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
        renderObjectivesChecklist(objectives);
        //Checking end conditions
        if (checkEndConditions(energy, time, objectives)) {
            if (time == 0 || energy == 0) {
                objectives[OBJ_MISSION_FAILED] = true;
                objectives[OBJ_MISSION_WON] = false;
            }
            break;
        }
        int choice, targetFloor, targetRoom;
        char itemSymbol;
        char code[4];
        //Setting a flag for command success
        bool commandSuccess = false;
        //Loop till command success
        while (!commandSuccess) {
            printHeader("Command Menu");
            cout << "1. Move\n2. Inspect\n3. Collect\n4. Use\n5. Unlock (Only for Cabinet)" << endl;
            cout << "Enter command number: ";
            cin >> choice;
            if (choice < 1 || choice > 5 || cin.fail()) {
                cout << "Incorrect choice. Re-enter!" << endl;
                continue;
            }
            switch (choice) {
                case 1:
                    cout << "Enter target floor: ";
                    cin >> targetFloor;
                    cout << "Enter target room: ";
                    cin >> targetRoom;
                    if (cin.fail() || !handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom, energy, time, horizontalConn, inventory, inventoryCount, emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE], score, objectives, lockedDoorUnlocked, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])) {
                        cout << "Incorrect target floor or room!" << endl;
                    }
                    else {
                        cout << "Movement successful!" << endl;
                        commandSuccess = true;
                    }
                    break;
                case 2:
                    if (cin.fail() || !handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], objectives, score)) {
                        cout << "Inspect failed. Try again!" << endl; 
                    }
                    else {
                        cout << "Inspect successful!" << endl;
                        commandSuccess = true;
                    }
                    break;
                case 3:
                    cout << "Enter item symbol to collect: ";
                    cin >> itemSymbol;
                    if (cin.fail() || handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1], inventory, inventoryCount, objectives)) {
                        cout << "Collect successful!" << endl;
                        commandSuccess = true;
                    }
                    else {
                        cout << "Collect failed. Check inventory space and item symbol!" << endl;
                    }
                    break;
                case 4:
                    cout << "Enter item symbol to use: ";
                    cin >> itemSymbol;
                    if (cin.fail() || handleUseCommand(itemSymbol, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, lockedDoorUnlocked, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])) {
                        cout << "Item used successfully!" << endl;
                        commandSuccess = true;
                    }
                    else {
                        cout << "Incorrect use. Check item symbol and inventory space!" << endl;
                    }
                    break;
                case 5:
                    cout << "Enter cabinet code: ";
                    cin.width(sizeof(code));
                    cin >> code;
                    if (cin.fail() || handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1])) {
                        cout << "Cabinet unlocked!" << endl;
                        commandSuccess = true;
                        removeItem(inventory, inventoryCount, ENT_CLUE_4);
                        removeItem(inventory, inventoryCount, ENT_CLUE_2);
                        removeItem(inventory, inventoryCount, ENT_CLUE_7);
                    }
                    else {
                        cout << "Unable to unlock cabinet. Check your location, clues, and code." << endl;
                    }
                    break;
                default:
                    break;
            }
        }
        if (energy > 0 && time > 0 && checkVictoryConditions(objectives, playerFloor, playerRoom, inventory, inventoryCount)) {
            objectives[OBJ_TRAIN_PREPARED] = true;
            objectives[OBJ_MISSION_WON] = true;
            applyScoreDelta(score, SCORE_MISSION_VICTORY);
            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        }
    }
}