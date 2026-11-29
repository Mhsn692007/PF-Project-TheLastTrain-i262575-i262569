#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft) {
    printHeader("Player Dashboard");
    cout << "Player Location:" << endl;
    cout << "Floor: " << playerFloor << " Room: " << playerRoom << endl;
    cout << "Energy: " << energy << endl;
    cout << "Time: " << time << endl;
    cout << "Score: " << score << endl;
    printHeader("Inventory");
    cout << "Items: ";
    if (inventoryCount == 0) {
        cout << "Empty" << endl;
    }
    else {
        for (int i = 0; i < inventoryCount; i++) {
            cout << inventory[i] << " ";
        }
        cout << endl;
    }
    cout << "Emergency Trips Left: " << emergencyTripsLeft << endl;
}

void renderRoomDetails(int floor, int room, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount) {
    printHeader("Room Details");
    cout << "Player Location: F" << floor << " R" << room << endl;
    cout << "Entities: ";
    if (entityCount == 0) {
        cout << "No entities present" << endl;
    }
    else {
        for (int i = 0; i < entityCount; i++) {
            cout << roomEntities[floor - 1][room - 1][i] << " ";
        }
        cout << endl;
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom, const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], const int entityCount[NUM_FLOORS][ROOMS_PER_FLOOR]
) {
    printHeader("Building");
    ifstream file("data/building.txt");
    if (!file.is_open()) {
        cout << "Unable to open building map." << endl;
        return;
    }
    string line;
    while (getline(file, line)) {
        //Stop reading after the building map
        if (line.find("D = Ordinary door") == 0) {
            break;
        }
        int labelPositions[ROOMS_PER_FLOOR];
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            labelPositions[r] = -1;
        }
        int currentFloor = -1;
        //Locate room labels in the current line
        for (int f = 1; f <= NUM_FLOORS; f++) {
            bool foundFloor = false;
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
                string label = "F";
                label += char('0' + f);
                label += "-R";
                label += char('0' + r);
                size_t position = line.find(label);
                if (position != string::npos) {
                    currentFloor = f;
                    labelPositions[r - 1] = (int)position;
                    foundFloor = true;
                }
            }
            if (foundFloor) {
                break;
            }
        }
        //If this line contains no room labels, print normally
        if (currentFloor == -1) {
            cout << line << endl;
            continue;
        }
        //Replace current player location with [P]
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (labelPositions[r] == -1) {
                continue;
            }
            if (currentFloor == playerFloor && r + 1 == playerRoom) {
                line.replace(labelPositions[r], 5, "[P]  ");
            }
        }
        //Read the entity line immediately below the room labels
        string entityLine;
        if (!getline(file, entityLine)) {
            cout << line << endl;
            break;
        }
        //Ensure entity line is long enough
        if (entityLine.length() < line.length()) {
            entityLine.resize(line.length(), ' ');
        }
        //Update entities for every room on this floor
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            if (labelPositions[r] == -1) {
                continue;
            }
            //Find room boundaries using the entity line
            int leftBoundary = -1;
            int rightBoundary = -1;
            for (int i = labelPositions[r]; i >= 0; i--) {
                if (entityLine[i] == '|') {
                    leftBoundary = i;
                    break;
                }
            }
            for (int i = labelPositions[r]; i < (int)entityLine.length(); i++) {
                if (entityLine[i] == '|') {
                    rightBoundary = i;
                    break;
                }
            }
            if (leftBoundary == -1 || rightBoundary == -1) {
                continue;
            }
            //Clear existing entities inside the room
            for (int i = leftBoundary + 1; i < rightBoundary; i++) {
                entityLine[i] = ' ';
            }
            //Current entity count
            int count = entityCount[currentFloor - 1][r];
            if (count < 0) {
                count = 0;
            }
            if (count > MAX_ENTITIES_PER_ROOM) {
                count = MAX_ENTITIES_PER_ROOM;
            }
            //Construct entity string
            string entities = "";
            for (int i = 0; i < count; i++) {
                if (roomEntities[currentFloor - 1][r][i] != ' ') {
                    if (!entities.empty()) {
                        entities += " ";
                    }
                    entities += roomEntities[currentFloor - 1][r][i];
                }
            }
            //Centre entities
            int roomWidth = rightBoundary - leftBoundary - 1;
            if (!entities.empty() && (int)entities.length() <= roomWidth) {
                int startPosition = leftBoundary + 1 +
                    (roomWidth - (int)entities.length()) / 2;
                for (int i = 0; i < (int)entities.length(); i++) {
                    entityLine[startPosition + i] = entities[i];
                }
            }
        }
        // Display updated room layout
        cout << line << endl;
        cout << entityLine << endl;
    }
    file.close();
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    printHeader("Objectives");
    if (objectives[OBJ_MASTER_KEY]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Master Key" << endl;
    if (objectives[OBJ_CLUE_4]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Clue 4" << endl;
    if (objectives[OBJ_CLUE_2]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Clue 2" << endl;
    if (objectives[OBJ_CLUE_7]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Clue 7" << endl;
    if (objectives[OBJ_CABINET_UNLOCKED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Cabinet Unlocked" << endl;
    if (objectives[OBJ_TRAIN_KEY]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Train Key" << endl;
    if (objectives[OBJ_FUSE_COLLECTED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Collect Fuse" << endl;
    if (objectives[OBJ_FUSE_INSTALLED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Install Fuse" << endl;
    if (objectives[OBJ_LIFT_PASS]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Lift Pass" << endl;
    if (objectives[OBJ_LIFT2_ACTIVE]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Lift 2 Active" << endl;
    if (objectives[OBJ_PASSENGER_RESCUED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Rescue Passenger" << endl;
    if (objectives[OBJ_CAT_CARRIER]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Find Cat Carrier" << endl;
    if (objectives[OBJ_CAT_SECURED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Secure Cat" << endl;
    if (objectives[OBJ_TRAIN_PREPARED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Prepare Train" << endl;
    if (objectives[OBJ_MISSION_WON]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Won Mission" << endl;
    if (objectives[OBJ_MISSION_FAILED]) {
        cout << "[x]";
    }
    else {
        cout << "[ ]";
    }
    cout << " Mission Failed" << endl;
}