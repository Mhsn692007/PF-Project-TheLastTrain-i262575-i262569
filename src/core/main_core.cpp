#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>

int main()
{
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
    const char* saveFile      = "data/save.txt";
    const char* reportFile    = "data/report.txt";

    // Load building map from file
    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts))
    {
        std::cerr << "ERROR: Could not load " << mapFile << "\n";
        return 1;
    }

    // Load initial player state from file
    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft))
    {
        std::cerr << "WARNING: Could not load " << initStateFile << " — using defaults.\n";
    }

    // Convert 1-based values from file to 0-based for internal use
    // loadInitialState already handles 

    // Save initial state so save.txt exists before first render
    saveGameStateToFile(saveFile,
                        playerFloor, playerRoom,
                        energy, time, score,
                        inventory, inventoryCount,
                        objectives, emergencyTripsLeft,
                        roomEntities, entityCounts);

    // startup banner
    std::cout << "===========================================\n";
    std::cout << "     THE LAST TRAIN - GAME START          \n";
    std::cout << "===========================================\n";

    //initial dashboard and building state
    renderDashboard(playerFloor, playerRoom, energy, time, score,
                    inventory, inventoryCount, emergencyTripsLeft);

    renderAsciiBuilding(playerFloor, playerRoom);

    renderObjectivesChecklist(objectives);

    // main game simulation loop
    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    // Game ended — final summary report
    bool victory = objectives[OBJ_MISSION_WON];

    writeGameSummaryReport(reportFile,
                           score, energy, time,
                           objectives, victory);

    // end banner
    std::cout << "===========================================\n";
    if (victory)
        std::cout << "     MISSION SUCCESS — WELL DONE!         \n";
    else
        std::cout << "     MISSION FAILED — BETTER LUCK NEXT TIME\n";
    std::cout << "===========================================\n";
    std::cout << "Final Score : " << score  << "\n";
    std::cout << "Energy Left : " << energy << "\n";
    std::cout << "Time Left   : " << time   << "\n";
    std::cout << "Summary saved to: " << reportFile << "\n";

    return 0;
}