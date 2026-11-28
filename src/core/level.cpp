#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <string>
using namespace std;

// Modular implementation using primitive arrays for map parsing and verification

// label like "F3-R2" in 1 line of the map
// it'll return the position of letter F, or -1 if label aint there
static int findRoomLabel(const char* line, int floor, int room)
{
    int i = 0;
    while (line[i] != '\0')
    {
        if (line[i] == 'F' && line[i + 1] == '0' + floor && line[i + 2] == '-' && line[i + 3] == 'R' && line[i + 4] == '0' + room)
        {
            return i;
        }
        i++;
    }
    return -1;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{

// start w empty buildingg
    for (int floor = 0; floor < NUM_FLOORS; floor++)
    {
        for (int gap = 0; gap < ROOMS_PER_FLOOR - 1; gap++)
        {
            horizontalConn[floor][gap] = CONN_NONE;
        }
        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
        {
            entityCounts[floor][room] = 0;
        for (int slot = 0; slot < MAX_ENTITIES_PER_ROOM; slot++)
        {
            roomEntities[floor][room][slot] = ENT_NONE;
        }
        }
    }

    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

// map line by line
    char mapLines[MAX_MAP_LINES][MAX_LINE_LEN];
    int lineCount = 0;
    while (lineCount < MAX_MAP_LINES && file.getline(mapLines[lineCount], MAX_LINE_LEN))
    {
        lineCount++;
    }
    file.close();

    int floorsFound = 0;

    for (int line = 0; line < lineCount - 1; line++)
    {
        for (int floor = 1; floor <= NUM_FLOORS; floor++)
        {                                                 // floor row have 4 room labels 
        int roomPositions[ROOMS_PER_FLOOR];
        bool allLabelsFound = true;

        for (int room = 1; room <= ROOMS_PER_FLOOR; room++)
        {
            roomPositions[room - 1] = findRoomLabel(mapLines[line], floor, room);
            if (roomPositions[room - 1] == -1)
            {
            allLabelsFound = false;
            }
        }

        if (allLabelsFound == false)
        {
            continue;
        }

        floorsFound++;

// theese D, W, L, # is the connection w the room on the left
        for (int gap = 1; gap < ROOMS_PER_FLOOR; gap++)
        {
        int position = roomPositions[gap];
        char symbol = ' ';
        if (position >= 2)
        {
          symbol = mapLines[line][position - 2];
        }

        if (symbol == '1' && position >= 3 && mapLines[line][position - 3] == 'L')
        {
          horizontalConn[floor - 1][gap - 1] = CONN_LIFT1;
        }
        else if (symbol == CONN_DOOR || symbol == CONN_WINDOW || symbol == CONN_LOCKED_DOOR || symbol == CONN_SOLID_WALL)
        {
          horizontalConn[floor - 1][gap - 1] = symbol;
        }
        }

// here line under the labels has items of each room 
        for (int room = 1; room <= ROOMS_PER_FLOOR; room++)
        {
            int startColumn = roomPositions[room - 1] - 1;
            if (startColumn < 0)
            {
                startColumn = 0;
            }
            int endColumn = roomPositions[room - 1] + 9;

            for (int column = startColumn; column <= endColumn && mapLines[line + 1][column] != '\0'; column++)
            {
                char symbol = mapLines[line + 1][column];

            if (symbol == ' ' || symbol == '|' || symbol == '\r')
            {
                continue;
            }
            if (stringEquals(getEntityName(symbol), "Unknown") == true)
            {
                continue;
            }

            int count = entityCounts[floor - 1][room - 1];
            if (count < MAX_ENTITIES_PER_ROOM)
            {
                roomEntities[floor - 1][room - 1][count] = symbol;
                entityCounts[floor - 1][room - 1] = count + 1;
            }
            }
        }
        }
    }

    if (floorsFound != NUM_FLOORS)
    {
        return false;
    }
    return true;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    ifstream file(filename);
    if (!file.is_open())
    {
        return false;
    }

// default values 
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    { 
        inventory[i] = ENT_NONE;
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    string key;
    string value;
    int ignoredNumber;

    while (file >> key)
    {
        if (key == "INITIAL_ENERGY:")
        {
            file >> energy;
        }
        else if (key == "INITIAL_TIME:")
        {
            file >> time;
        }
        else if (key == "INITIAL_SCORE:")
        {
            file >> score;
        }
        else if (key == "MAX_ENERGY:" || key == "MAX_TIME:")
        {
            file >> ignoredNumber;
        }
        else
        {
            file >> value;

        if (key == "START_ROOM:")
        {                                 // PLAYER_SELECTS  the player chooses, otherwis like F2-R3
            if (value.size() >= 5 && value[0] == 'F' && value[2] == '-' && value[3] == 'R')
            {
                playerFloor = value[1] - '0';
                playerRoom = value[4] - '0';
            }
        } 
        else if (key == "INITIAL_INVENTORY:")
        {
            for (unsigned int i = 0; i < value.size(); i++)
            {
                if (value[i] != ',' && value != "NONE")
                {
                    addItem(inventory, inventoryCount, value[i]);
                }
            }
        }
        else if (key == "CLUES_COLLECTED:")
        {
            for (unsigned int i = 0; i < value.size(); i++)
            {
                if (value[i] == '4')
            {
                objectives[OBJ_CLUE_4] = true;
            }
            else if (value[i] == '2')
            {
                objectives[OBJ_CLUE_2] = true;
            }
            else if (value[i] == '7')
            {
                objectives[OBJ_CLUE_7] = true;
            }
            }
        }
        else if (key == "PASSENGER_RESCUED:")
        {
            objectives[OBJ_PASSENGER_RESCUED] = (value == "YES");
        }
        else if (key == "CAT_RESCUED:")
        {
            objectives[OBJ_CAT_SECURED] = (value == "YES");
        }
        else if (key == "CABINET_UNLOCKED:")
        {
            objectives[OBJ_CABINET_UNLOCKED] = (value == "YES");
        }
        else if (key == "TRAIN_KEY_COLLECTED:")
        {
            objectives[OBJ_TRAIN_KEY] = (value == "YES");
        }
        else if (key == "FUSE_INSTALLED:")
        {
            objectives[OBJ_FUSE_INSTALLED] = (value == "YES");
            objectives[OBJ_LIFT2_ACTIVE] = (value == "YES");
        }
        else if (key == "LIFT_PASS_COLLECTED:")
        {
            objectives[OBJ_LIFT_PASS] = (value == "YES");
        }
        else if (key == "TRAIN_PREPARED:")
        {
            objectives[OBJ_TRAIN_PREPARED] = (value == "YES");
        }
// Game status and Player at ttrain no need at the start
        }
    }

// keep the no.s inside the allowed rnge
    energy = clampInt(energy, 0, MAX_ENERGY);
    time = clampInt(time, 0, MAX_TIME);
    if (score < 0)
    {
        score = 0;
    }
    return true;
}

// a start rom is valid if it exists and the player can leave it 
bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor < 1 || startFloor > NUM_FLOORS)
    {
        return false;
    }
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

// it'll check every room of building n see if one of them is connected to start room
    for (int floor = 1; floor <= NUM_FLOORS; floor++)
    { 
        for (int room = 1; room <= ROOMS_PER_FLOOR; room++)
        {
        char connType;
        if (isDirectlyConnected(startFloor, startRoom, floor, room, horizontalConn, connType) == true)
        {
            return true;
        }
        }
    }
    return false;
}

const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
        case ENT_MASTER_KEY:
        return "Master Key";
        case ENT_ENERGY_PACK:
        return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT:
        return "Emergency Toolkit";
        case ENT_CLUE_4:
        return "Clue Digit 4";
        case ENT_FUSE:
        return "Fuse";
        case ENT_CAT:
        return "Cat";
        case ENT_CONTROL_PANEL:
        return "Control Panel";
        case ENT_LIFT_PASS:
        return "Lift Pass";
        case ENT_PASSENGER:
        return "Injured Passenger";
        case ENT_MEDICAL_KIT:
        return "Medical Kit";
        case ENT_EMERGENCY_CARD:
        return "Emergency Access Card";
        case ENT_CLUE_2:
        return "Clue Digit 2";
        case ENT_CLUE_7:
        return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY:
        return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:
        return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN:
        return "Observation Token";
        default:
        return "Unknown";
    }
}

const char* getObjectiveName(int objectiveIndex)
{
    switch (objectiveIndex)
    {
        case OBJ_MASTER_KEY:
        return "Master Key collected";
        case OBJ_CLUE_4:
        return "Clue Digit 4 found";
        case OBJ_CLUE_2:
        return "Clue Digit 2 found";
        case OBJ_CLUE_7:
        return "Clue Digit 7 found";
        case OBJ_CABINET_UNLOCKED:
        return "Cabinet unlocked (code 427)";
        case OBJ_TRAIN_KEY:
        return "Train Key acquired";
        case OBJ_FUSE_COLLECTED:
        return "Fuse collected";
        case OBJ_FUSE_INSTALLED:
        return "Fuse installed at Control Panel";
        case OBJ_LIFT_PASS:
        return "Lift Pass collected";
        case OBJ_LIFT2_ACTIVE:
        return "Lift 2 activated";
        case OBJ_PASSENGER_RESCUED:
        return "Passenger rescued";
        case OBJ_CAT_CARRIER:
        return "Cat Carrier collected";
        case OBJ_CAT_SECURED:
        return "Cat secured";
        case OBJ_TRAIN_PREPARED:
        return "Train prepared and boarded";
        case OBJ_MISSION_WON:
        return "Mission won";
        case OBJ_MISSION_FAILED:
        return "Mission failed";
        default:
        return "Unknown";
    }
}