#include "logger.h"
#include "util.h"
#include <iostream>
#include <fstream>

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    //Opening file for writing
    std::ofstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    //Writing player position as 1-based values
    file << "playerFloor = " << (playerFloor + 1) << "\n";
    file << "playerRoom = "  << (playerRoom  + 1) << "\n";

    //Writing resource values
    file << "energy = "             << energy             << "\n";
    file << "time = "               << time               << "\n";
    file << "score = "              << score              << "\n";
    file << "emergencyTripsLeft = " << emergencyTripsLeft << "\n";

    //Writing inventory symbols on one line
    file << "inventory = ";
    for (int i = 0; i < inventoryCount; i++)
        file << inventory[i];
    file << "\n";

    //Writing each objective as index and 0 or 1
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        file << "objective = " << i << " " << (objectives[i] ? 1 : 0) << "\n";

    //Writing room entities floor by floor room by room
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            file << "room = " << (f + 1) << " " << (r + 1) << " ";
            for (int e = 0; e < entityCounts[f][r]; e++)
                file << roomEntities[f][r][e];
            file << "\n";
        }
    }

    file.close();
    return true;
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    //Opening file for reading
    std::ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

    char line[MAX_LINE_LEN];

    while (file.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);

        //Skipping blank lines and comments
        if (line[0] == '\0' || line[0] == '#')
            continue;

        //Finding = to split key and value using our own function
        char* eq = stringFindChar(line, '=');
        if (!eq) continue;

        *eq = '\0';
        char* key   = line;
        char* value = eq + 1;

        trimWhitespace(key);
        trimWhitespace(value);

        //Matching keys and assigning values
        if (stringEquals(key, "playerFloor"))
            playerFloor = clampInt(stringToInt(value) - 1, 0, NUM_FLOORS - 1);

        else if (stringEquals(key, "playerRoom"))
            playerRoom = clampInt(stringToInt(value) - 1, 0, ROOMS_PER_FLOOR - 1);

        else if (stringEquals(key, "energy"))
            energy = clampInt(stringToInt(value), 0, MAX_ENERGY);

        else if (stringEquals(key, "time"))
            time = clampInt(stringToInt(value), 0, MAX_TIME);

        else if (stringEquals(key, "score"))
            score = stringToInt(value);

        else if (stringEquals(key, "emergencyTripsLeft"))
            emergencyTripsLeft = clampInt(stringToInt(value), 0, 10);

        else if (stringEquals(key, "inventory"))
        {
            //Reading inventory symbols from value string
            inventoryCount = 0;
            int vlen = stringLength(value);
            for (int i = 0; i < vlen && inventoryCount < MAX_INVENTORY_CAPACITY; i++)
            {
                if (value[i] != ' ')
                {
                    inventory[inventoryCount] = value[i];
                    inventoryCount++;
                }
            }
        }

        else if (stringEquals(key, "objective"))
        {
            //Format is: index then 0 or 1
            char* p = value;
            while (*p == ' ') p++;
            int idx = stringToInt(p);
            while (*p >= '0' && *p <= '9') p++;
            while (*p == ' ') p++;
            int val = stringToInt(p);

            if (idx >= 0 && idx < NUM_OBJECTIVES)
                objectives[idx] = (val != 0);
        }

        else if (stringEquals(key, "room"))
        {
            //Format is: floor room entitysymbols
            char* p = value;
            while (*p == ' ') p++;
            int f = stringToInt(p) - 1;
            while (*p >= '0' && *p <= '9') p++;
            while (*p == ' ') p++;
            int r = stringToInt(p) - 1;
            while (*p >= '0' && *p <= '9') p++;

            //Reading entity symbols for this room
            if (f >= 0 && f < NUM_FLOORS && r >= 0 && r < ROOMS_PER_FLOOR)
            {
                entityCounts[f][r] = 0;
                while (*p != '\0' && entityCounts[f][r] < MAX_ENTITIES_PER_ROOM)
                {
                    if (*p != ' ')
                    {
                        roomEntities[f][r][entityCounts[f][r]] = *p;
                        entityCounts[f][r]++;
                    }
                    p++;
                }
            }
        }
    }

    file.close();
    return true;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    //Opening file for writing
    std::ofstream file(filename);
    if (!file.is_open())
    {
        return;
    }

    //Writing header
    file << "==========================================\n";
    file << "           GAME SUMMARY REPORT\n";
    file << "==========================================\n\n";

    //Writing result
    file << "Result         : " << (victory ? "MISSION SUCCESS" : "MISSION FAILED") << "\n\n";

    //Writing final resource values
    file << "Final Score    : " << score           << "\n";
    file << "Energy Left    : " << remainingEnergy << "\n";
    file << "Time Left      : " << remainingTime   << "\n\n";

    //Writing objectives status
    const char* objectiveNames[NUM_OBJECTIVES] = {
        "Master Key Collected",
        "Clue Digit 4 Found",
        "Clue Digit 2 Found",
        "Clue Digit 7 Found",
        "Cabinet Unlocked",
        "Train Key Obtained",
        "Fuse Collected",
        "Fuse Installed",
        "Lift Pass Obtained",
        "Lift 2 Activated",
        "Passenger Rescued",
        "Cat Carrier Found",
        "Cat Secured",
        "Train Prepared",
        "Mission Won",
        "Mission Failed"
    };

    file << "Objectives:\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        file << "  " << objectiveNames[i] << " : " << (objectives[i] ? "YES" : "NO") << "\n";

    file << "\n==========================================\n";

    file.close();
}