#include "physics.h"
#include "switches.h"
#include "util.h"
#include <iostream>
using namespace std;

// Movement validation and resource adjustments without structures

// gonna check if two rooms touch eachother (door, window, stairss or lift)
// outConnType will tell us which kind of connection was found
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
	outConnType = CONN_NONE;

// both rooms inside the buildingg
	if (fromF < 1 || fromF > NUM_FLOORS || toF < 1 || toF > NUM_FLOORS)
	{
		return false;
	}
	if (fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR)
	{
		return false;
	}

// same floor, rooms next to each other
	if (fromF == toF)
	{
		if (toR == fromR + 1 || toR == fromR - 1)
		{                                         // connection between R1 to R2 is at gap 0, R2 t R3 at gap 1, R3 to R4 at gap 2
			int gap = fromR - 1;
			if (toR < fromR)
			{
				gap = toR - 1;
			}

			char found = horizontalConn[fromF - 1][gap];

			if (found == CONN_DOOR || found == CONN_WINDOW || found == CONN_LOCKED_DOOR)
			{
				outConnType = found;
				return true;
			}
			else if (found == CONN_SOLID_WALL)
			{
				outConnType = CONN_SOLID_WALL;
			}
		}
		return false;
	}

// staircases join room 1 of two floors only
	if (fromR == 1 && toR == 1)
	{
		if ((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1))
		{
			outConnType = CONN_STAIRS;
			return true;
		}
		if ((fromF == 2 && toF == 3) || (fromF == 3 && toF == 2))
		{
			outConnType = CONN_STAIRS;
			return true;
		}
		if ((fromF == 4 && toF == 5) || (fromF == 5 && toF == 4))
		{
			outConnType = CONN_STAIRS;
			return true;
		}
	}

// lift 1 joins rooom 2 & 3 of floor 1 & floor 2
	if ((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1))
	{
		if ((fromR == 2 || fromR == 3) && (toR == 2 || toR == 3))
		{
			outConnType = CONN_LIFT1;
			return true;
		}
	}
    
// lift 2 joins room 4 of floor 2, 4 and 5
	if (fromR == 4 && toR == 4)
	{
		bool fromHasLift = (fromF == 2 || fromF == 4 || fromF == 5);
		bool toHasLift = (toF == 2 || toF == 4 || toF == 5);
		if (fromHasLift == true && toHasLift == true)
		{
			outConnType = CONN_LIFT2;
			return true;
		}
	}

	return false;
}

// gonna check if the playerr s allowed to pass through ts conn
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
	if (connType == CONN_DOOR || connType == CONN_WINDOW || connType == CONN_STAIRS)
	{
		return true;
	}

	if (connType == CONN_LOCKED_DOOR)
	{
		return unlockFloor3Door(inventory, inventoryCount);
	}

	if (connType == CONN_LIFT1)
	{
		if ((targetFloor == 1 || targetFloor == 2) && (targetRoom == 2 || targetRoom == 3))
		{
			return true;
		}
		return false;
	}

	if (connType == CONN_LIFT2)
	{
		if (targetRoom != 4 || (targetFloor != 2 && targetFloor != 4 && targetFloor != 5))
		{
			return false;
		}

		if (lift2Operational == true)
		{
			// normal operation needs the Lift Pass
			return hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
		}
		// lift is not repaired yet, only emergency trips work
		if (emergencyTripsLeft > 0)
		{
			return true;
		}
		return false;
	}

	return false;
}

// add changes to energy and time & keep them both b/w 0 and max
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{
	energy = energy + deltaEnergy;
	time = time + deltaTime;
	energy = clampInt(energy, 0, MAX_ENERGY);
	time = clampInt(time, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore)
{
	score = score + deltaScore;
	if (score < 0)
	{
		score = 0;
	}
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
	for (int i = 0; i < inventoryCount; i++)
	{
		if (inventory[i] == itemSymbol)
		{
			return true;
		}
	}
	return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
	if (inventoryCount >= MAX_INVENTORY_CAPACITY)
	{
		return false;
	}
	inventory[inventoryCount] = itemSymbol;
	inventoryCount++;
	return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{
	int position = -1;
	for (int i = 0; i < inventoryCount; i++)
	{
		if (inventory[i] == itemSymbol && position == -1)
		{
			position = i;
		}
	}

	if (position == -1)
	{
		return false;
	}

// shifts remaining stuff to left
	for (int i = position; i < inventoryCount - 1; i++)
	{
		inventory[i] = inventory[i + 1];
	}
	inventoryCount--;
	inventory[inventoryCount] = ENT_NONE;
	return true;
}