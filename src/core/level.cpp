#include <iostream>
#include <fstream>
#include <cstring>
#include "level.h"
#include "util.h"

// Reads building.txt and fills horizontalConn, roomEntities, and entityCounts arrays
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int  entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "ERROR: Cannot open building map file: " << filename << "\n";
        return false;
    }

    // Zero-initialise all arrays before parsing
    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = 0;

            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                roomEntities[f][r][e] = ENT_NONE;

            if (r < ROOMS_PER_FLOOR - 1)
                horizontalConn[f][r] = CONN_NONE;
        }
    }

    char line[MAX_LINE_LEN];

    while (file.getline(line, MAX_LINE_LEN))
    {
        int len = (int)strlen(line);

        // Scan each character looking for the pattern F<1-5>-R<1-4>
        for (int i = 0; i + 4 < len; i++)
        {
            if (line[i]   == 'F' &&
                line[i+1] >= '1' && line[i+1] <= '5' &&
                line[i+2] == '-' &&
                line[i+3] == 'R' &&
                line[i+4] >= '1' && line[i+4] <= '4')
            {
                // 1-based labels to 0-based indices
                int f = (line[i+1] - '0') - 1;
                int r = (line[i+4] - '0') - 1;

                // Scan characters after the label to find entities and connections
                int pos = i + 5;
                while (pos < len && entityCounts[f][r] < MAX_ENTITIES_PER_ROOM)
                {
                    char ch = line[pos];
                    pos++;

                    // Skip spaces and pipe border characters
                    if (ch == ' ' || ch == '|')
                        continue;

                    // Connection symbol between rooms goes into horizontalConn
                    if (ch == CONN_DOOR        ||
                        ch == CONN_WINDOW      ||
                        ch == CONN_LOCKED_DOOR ||
                        ch == CONN_SOLID_WALL)
                    {
                        if (r < ROOMS_PER_FLOOR - 1)
                            horizontalConn[f][r] = ch;
                        break; 
                    }

                    // printable character is an entity
                    roomEntities[f][r][entityCounts[f][r]] = ch;
                    entityCounts[f][r]++;
                }
            }
        }
    }

    file.close();
    return true;
}

// Safe defaults, so a missing file or missing key is no issue
bool loadInitialState(const char* filename,
                      int&  playerFloor,
                      int&  playerRoom,
                      int&  energy,
                      int&  time,
                      int&  score,
                      char  inventory[MAX_INVENTORY_CAPACITY],
                      int&  inventoryCount,
                      bool  objectives[NUM_OBJECTIVES],
                      int&  emergencyTripsLeft)
{
    // Apply safe defaults before touching the file
    playerFloor        = 0;
    playerRoom         = 0;
    energy             = INITIAL_ENERGY;
    time               = INITIAL_TIME;
    score              = INITIAL_SCORE;
    inventoryCount     = 0;
    emergencyTripsLeft = 3;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = ENT_NONE;

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = false;

    std::ifstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "WARNING: Cannot open state file: " << filename << " — using defaults.\n";
        return false;
    }

    char line[MAX_LINE_LEN];

    while (file.getline(line, MAX_LINE_LEN))
    {
        trimWhitespace(line);
        if (line[0] == '\0' || line[0] == '#')
            continue;

        // Split line 
        char* eq = strchr(line, '=');
        if (!eq) continue;

        *eq = '\0';           // terminate key 
        char* key   = line;
        char* value = eq + 1;

        trimWhitespace(key);
        trimWhitespace(value);

        if (stringEquals(key, "playerFloor"))
            playerFloor = clampInt(atoi(value) - 1, 0, NUM_FLOORS - 1);

        else if (stringEquals(key, "playerRoom"))
            playerRoom = clampInt(atoi(value) - 1, 0, ROOMS_PER_FLOOR - 1);

        else if (stringEquals(key, "energy"))
            energy = clampInt(atoi(value), 0, MAX_ENERGY);

        else if (stringEquals(key, "time"))
            time = clampInt(atoi(value), 0, MAX_TIME);

        else if (stringEquals(key, "score"))
            score = atoi(value);

        else if (stringEquals(key, "emergencyTripsLeft"))
            emergencyTripsLeft = clampInt(atoi(value), 0, 10);

        else if (stringEquals(key, "inventory"))
        {
            // value,string of entity symbols
            int vlen = (int)strlen(value);
            inventoryCount = 0;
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
            // Format: objective = <index> <0|1>
            char* p = value;
            while (*p == ' ') p++;
            int idx = atoi(p);
            while (*p >= '0' && *p <= '9') p++;
            while (*p == ' ') p++;
            int val = atoi(p);

            if (idx >= 0 && idx < NUM_OBJECTIVES)
                objectives[idx] = (val != 0);
        }
    }

    file.close();
    return true;
}

// ture if room & floor not blocked by solid walls
bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor < 0 || startFloor >= NUM_FLOORS)
    {
        std::cerr << "INVALID: startFloor " << startFloor << " out of range.\n";
        return false;
    }

    if (startRoom < 0 || startRoom >= ROOMS_PER_FLOOR)
    {
        std::cerr << "INVALID: startRoom " << startRoom << " out of range.\n";
        return false;
    }

    // Left wall exists only if there is a room to the left
    bool leftBlocked = (startRoom > 0) &&
                       (horizontalConn[startFloor][startRoom - 1] == CONN_SOLID_WALL);

    // Right wall exists only if there is a room to the right
    bool rightBlocked = (startRoom < ROOMS_PER_FLOOR - 1) &&
                        (horizontalConn[startFloor][startRoom] == CONN_SOLID_WALL);

    // Boxed, both are solid walls
    bool hasLeft  = (startRoom > 0);
    bool hasRight = (startRoom < ROOMS_PER_FLOOR - 1);

    if (hasLeft && hasRight && leftBlocked && rightBlocked)
    {
        std::cerr << "INVALID: Room is boxed in by solid walls on both sides.\n";
        return false;
    }

    return true;
}

// changes an entity symbol character to name
const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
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