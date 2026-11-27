#include "viewer_iface.h"
#include "util.h"
#include <iostream>
#include <fstream>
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

void renderAsciiBuilding(int playerFloor, int playerRoom) {
    printHeader("Building");
    ifstream file("data/building.txt");
    if (!file.is_open()) {
        cout << "Unable to open building map." << endl;
        return;
    }
    char ch;
    char label[6];
    bool hasContent = false;
    while (file.get(ch)) {
        if (ch == 'F') {
            label[0] = ch;
            for (int i = 1; i <= 4; i++) {
                label[i] = file.get();
            }
            label[5] = '\0';
            if (((label[1] - '0') == playerFloor) && ((label[4] - '0') == playerRoom)) {
                cout << "[P]  ";
            }
            else {
                cout << label;
            }
            continue;
        }
        if (ch == 'D' && !hasContent) {
            streampos position = file.tellg();
            char next1, next2;
            if (file.get(next1) && file.get(next2)) {
                if (next1 == ' ' && next2 == '=') {
                    break;
                }
            }
            file.clear();
            file.seekg(position);
        }
        if (ch == '\n') {
            hasContent = false;
        }
        else if (ch != ' ' && ch != '\t') {
            hasContent = true;
        }
        cout << ch;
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