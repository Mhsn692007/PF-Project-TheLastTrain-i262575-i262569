#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "util.h"
#include "viewer_iface.h"
#include <iostream>
using namespace std;

int main() {
    // Player state primitives
    int playerFloor        = 1;
    int playerRoom         = 1;
    int energy             = INITIAL_ENERGY;
    int time               = INITIAL_TIME;
    int score              = INITIAL_SCORE;
    int inventoryCount     = 0;
    int emergencyTripsLeft = 0;

    // Inventory array
    char inventory[MAX_INVENTORY_CAPACITY];
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = ENT_NONE;

    // Objective state booleans
    bool objectives[NUM_OBJECTIVES];
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;

    // Building connectivity and entity parallel arrays
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int  entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    // Zero initialise entityCounts
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            entityCounts[f][r] = 0;

    // File paths
    const char* mapFile       = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";
    const char* saveFile      = "out/save.txt";
    const char* reportFile    = "out/report.txt";

    // Load building map from file
    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts))
    {
        cerr << "ERROR: Could not load " << mapFile << "\n";
        return 1;
    }

    // Load initial player state from file
    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        cerr << "WARNING: Could not load " << initStateFile << " — using defaults.\n";
    }
    if (playerFloor == 0 && playerRoom == 0) {
        do {
            cout << "Select starting room." << endl;
            cout << "Enter floor (1-5): ";
            cin >> playerFloor;
            cout << "Enter room (1-4): ";
            cin >> playerRoom;

            if (playerFloor < 1 || playerFloor > NUM_FLOORS || playerRoom < 1 || playerRoom > ROOMS_PER_FLOOR || !validateStartingRoom(playerFloor - 1, playerRoom - 1, horizontalConn)) {
                cout << "Invalid starting room!" << endl;
                playerFloor = 0;
                playerRoom = 0;
            }
        } while (playerFloor == 0 || playerRoom == 0);
    }
    // Save initial state so save.txt exists before first render
    saveGameStateToFile(saveFile, playerFloor - 1, playerRoom - 1, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);
    // startup banner
    printHeader("The Last Train Game");
    // main game simulation loop
    runSimulation(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft, horizontalConn, roomEntities, entityCounts);

    // Game ended — final summary report
    bool victory = objectives[OBJ_MISSION_WON];
    writeGameSummaryReport(reportFile, score, energy, time, objectives, victory);

    // end banner
    cout << "===========================================\n";
    if (victory)
        cout << "     MISSION SUCCESS — WELL DONE!         \n";
    else
        cout << "     MISSION FAILED — BETTER LUCK NEXT TIME\n";
    cout << "===========================================\n";
    cout << "Final Score : " << score  << "\n";
    cout << "Energy Left : " << energy << "\n";
    cout << "Time Left   : " << time   << "\n";
    cout << "Summary saved to: " << reportFile << "\n";

    return 0;
}