#include <iostream>
#include <fstream>
#include <string>
#include "level.h"
#include "util.h"
using namespace std;

// Checks whether a character is a valid entity symbol
bool isEntitySymbol(char ch) {
    return ch == ENT_MASTER_KEY || ch == ENT_ENERGY_PACK || ch == ENT_EMERGENCY_TOOLKIT || ch == ENT_CLUE_4 || ch == ENT_FUSE || ch == ENT_CAT || ch == ENT_CONTROL_PANEL || ch == ENT_LIFT_PASS || ch == ENT_PASSENGER || ch == ENT_MEDICAL_KIT || ch == ENT_EMERGENCY_CARD || ch == ENT_CLUE_2 || ch == ENT_CLUE_7 || ch == ENT_CABINET_TRAIN_KEY || ch == ENT_CAT_CARRIER || ch == ENT_OBSERVATION_TOKEN;
}

// Reads building.txt and fills horizontalConn, roomEntities, and entityCounts
bool loadBuildingMap(const char* filename, char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1], char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "ERROR: Cannot open building map file: " << filename << "\n";
        return false;
    }
    //Initialise all arrays
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f][r][e] = ENT_NONE;
            }
            if (r < ROOMS_PER_FLOOR - 1) {
                horizontalConn[f][r] = CONN_NONE;
            }
        }
    }
    bool floorLoaded[NUM_FLOORS] = { false };
    string line;
    while (getline(file, line)) {
        int floorNumber = -1;
        int labelPositions[ROOMS_PER_FLOOR];
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            labelPositions[r] = -1;
        //Identify a complete floor label line
        for (int f = 1; f <= NUM_FLOORS; f++) {
            bool allLabelsFound = true;
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
                string label = "F" + to_string(f) + "-R" + to_string(r);
                size_t pos = line.find(label);
                if (pos == string::npos) {
                    allLabelsFound = false;
                    break;
                }
                labelPositions[r - 1] = static_cast<int>(pos);
            }
            if (allLabelsFound) {
                floorNumber = f;
                break;
            }
        }
        //Skip lines that do not contain all four room labels
        if (floorNumber == -1) {
            continue;
        }
        int f = floorNumber - 1;
        //Extract horizontal connections
        for (int r = 0; r < ROOMS_PER_FLOOR - 1; r++) {
            int start = labelPositions[r] + 5;
            int end = labelPositions[r + 1];
            for (int p = start; p < end; p++) {
                char ch = line[p];
                if (ch == CONN_DOOR || ch == CONN_WINDOW || ch == CONN_SOLID_WALL) {
                    horizontalConn[f][r] = ch;
                    break;
                }
                if (ch == CONN_LOCKED_DOOR) {
                    if (p + 1 < end && line[p + 1] == '1') {
                        continue;
                    }
                    horizontalConn[f][r] = CONN_LOCKED_DOOR;
                    break;
                }
            }
        }
        // The next line contains the room entities
        string entityLine;
        if (!getline(file, entityLine)) {
            cerr << "ERROR: Missing entity line for floor " << floorNumber << "\n";
            return false;
        }
        // Extract entities using room boundaries
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            int labelPos = labelPositions[r];
            size_t leftBorder = entityLine.rfind('|', labelPos);
            size_t rightBorder = entityLine.find('|', labelPos);
            if (leftBorder == string::npos || rightBorder == string::npos) {
                continue;
            }
            for (size_t p = leftBorder + 1; (p < rightBorder && entityCounts[f][r] < MAX_ENTITIES_PER_ROOM); p++) {
                char ch = entityLine[p];
                if (isEntitySymbol(ch)) {
                    roomEntities[f][r][entityCounts[f][r]] = ch;
                    entityCounts[f][r]++;
                }
            }
        }
        floorLoaded[f] = true;
    }
    file.close();
    // Ensure all five floors were successfully loaded
    for (int f = 0; f < NUM_FLOORS; f++) {
        if (!floorLoaded[f]) {
            cerr << "ERROR: Floor " << f + 1 << " could not be loaded.\n";
            return false;
        }
    }
    return true;
}

bool loadInitialState(const char* filename, int& playerFloor, int& playerRoom, int& energy, int& time, int& score, char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    // Apply default values
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 3;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = ENT_NONE;
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "ERROR: Cannot open state file: " << filename << "\n";
        return false;
    }
    bool foundStartRoom = false;
    bool foundEnergy = false;
    bool foundTime = false;
    bool foundScore = false;
    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        // Configuration uses KEY: VALUE format
        char* separator = stringFindChar(line, ':');
        if (separator == nullptr) {
            continue;
        }
        *separator = '\0';
        char* key = line;
        char* value = separator + 1;
        trimWhitespace(key);
        trimWhitespace(value);
        if (stringEquals(key, "START_ROOM")) {
            if (stringEquals(value, "PLAYER_SELECTS")) {
                // Zero indicates that the player must select a room
                playerFloor = 0;
                playerRoom = 0;
                foundStartRoom = true;
            }
        }
        else if (stringEquals(key, "INITIAL_ENERGY")) {
            energy = clampInt(stringToInt(value), 0, MAX_ENERGY);
            foundEnergy = true;
        }
        else if (stringEquals(key, "INITIAL_TIME")) {
            time = clampInt(stringToInt(value), 0, MAX_TIME);
            foundTime = true;
        }
        else if (stringEquals(key, "INITIAL_SCORE")) {
            score = stringToInt(value);
            foundScore = true;
        }
        else if (stringEquals(key, "INITIAL_INVENTORY")) {
            inventoryCount = 0;
            if (!stringEquals(value, "NONE")) {
                for (int i = 0; value[i] != '\0' && inventoryCount < MAX_INVENTORY_CAPACITY; i++) {
                    if (isEntitySymbol(value[i])) {
                        inventory[inventoryCount] = value[i];
                        inventoryCount++;
                    }
                }
            }
        }
    }
    file.close();
    if (!foundStartRoom || !foundEnergy || !foundTime || !foundScore) {
        cerr << "ERROR: Required initial-state values are missing.\n";
        return false;
    }
    return true;
}


// Validates the selected starting room (zero-based coordinates)
bool validateStartingRoom(int startFloor, int startRoom, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 0 || startFloor >= NUM_FLOORS) {
        cerr << "INVALID: Starting floor out of range.\n";
        return false;
    }
    if (startRoom < 0 || startRoom >= ROOMS_PER_FLOOR) {
        cerr << "INVALID: Starting room out of range.\n";
        return false;
    }
    bool leftBlocked = (startRoom > 0) && (horizontalConn[startFloor][startRoom - 1] == CONN_SOLID_WALL);
    bool rightBlocked = (startRoom < ROOMS_PER_FLOOR - 1) && (horizontalConn[startFloor][startRoom] == CONN_SOLID_WALL);
    bool hasLeft = (startRoom > 0);
    bool hasRight = (startRoom < ROOMS_PER_FLOOR - 1);
    if (hasLeft && hasRight && leftBlocked && rightBlocked) {
        cerr << "INVALID: Room is boxed in by solid walls.\n";
        return false;
    }
    return true;
}

// Converts an entity symbol into its name
const char* getEntityName(char entitySymbol) {
    switch (entitySymbol) {
        case ENT_MASTER_KEY:        return "Master Key";
        case ENT_ENERGY_PACK:       return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: return "Emergency Toolkit";
        case ENT_CLUE_4:            return "Clue Digit 4";
        case ENT_FUSE:              return "Fuse";
        case ENT_CAT:               return "Cat";
        case ENT_CONTROL_PANEL:     return "Control Panel";
        case ENT_LIFT_PASS:         return "Lift Pass";
        case ENT_PASSENGER:         return "Passenger";
        case ENT_MEDICAL_KIT:       return "Medical Kit";
        case ENT_EMERGENCY_CARD:    return "Emergency Access Card";
        case ENT_CLUE_2:            return "Clue Digit 2";
        case ENT_CLUE_7:            return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY: return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:       return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN: return "Observation Token";
        case ENT_NONE:              return "Empty";
        default:                    return "Unknown";
    }
}