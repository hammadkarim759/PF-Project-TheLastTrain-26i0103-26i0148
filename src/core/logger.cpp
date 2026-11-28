#include "logger.h"
#include "util.h"
#include "level.h"
#include <fstream>
#include <string>
#include <iostream>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

static char** auditLines=NULL;
static int auditCount=0;
static int auditCapacity=0;

void addAuditEntry(const char* text){
    if(text==NULL){
        return;}

if(auditCount==auditCapacity){
    int newCapacity=auditCapacity+AUDIT_GROW_STEP;
    char** biggerArray=new char*[newCapacity];
    for(int i=0;i<auditCount;i++){
        biggerArray[i]=auditLines[i];}
    delete[] auditLines;
    auditLines=biggerArray;
    auditCapacity=newCapacity;
}

int length=0;
while(text[length]!='\0'){
    length++;}

char* copy=new char[length + 1];
for(int i=0;i<=length;i++){
    copy[i] = text[i];}

auditLines[auditCount]=copy;
auditCount++;
}

void clearAuditLog(){
for(int i=0;i<auditCount;i++){
    delete[] auditLines[i];
}
delete[] auditLines;

auditLines=NULL;
auditCount=0;
auditCapacity=0;
}

static bool readLabelAndNumber(ifstream& file,const char* expectedLabel,int& number){
string label;
file>>label>>number;

if(file.fail())
    return false;
return stringEquals(label.c_str(),expectedLabel);
}

bool saveGameStateToFile(const char* filename,int playerFloor,int playerRoom,int energy, int time, int score,
                        const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                        const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

ofstream file(filename);
if(!file.is_open()) return false;

file<<"PLAYER FLOOR: "<<playerFloor<<"\n";
file<<"PLAYER ROOM: "<<playerRoom<<"\n";
file<<"ENERGY: "<<energy<<"\n";
file<<"TIME: "<<time<<"\n";
file<<"SCORE: "<<score<<"\n";
file<<"INVENTORY COUNT: "<<inventoryCount<<"\n";
file<<"EMERGENCY TRIPS: "<<emergencyTripsLeft<<"\n";
file<<"INVENTORY:";
for(int i=0;i<inventoryCount;i++){
    file<<" "<<inventory[i];}
file<<"\n";

file<<"OBJECTIVES: ";
for(int i=0;i<NUM_OBJECTIVES;i++){
    file<< " "<< objectives[i];}
file<<"\n";
for(int floor=0;floor<NUM_FLOORS;floor++){
    for(int room=0;room<ROOMS_PER_FLOOR;room++){
        file<<"ROOM "<<floor+1<<" "<<room+1<<" "<<entityCounts[floor][room];
        for(int slot=0;slot<entityCounts[floor][room];slot++){
            file<<" "<<roomEntities[floor][room][slot];}
        file<<"\n";}}
file.close();
return true;
}

bool loadGameStateFromFile(const char* filename,int& playerFloor,int& playerRoom,
                           int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
ifstream file(filename);
if(!file.is_open()) 
return false;

int loadedFloor,loadedRoom,loadedEnergy,loadedTime,loadedScore,loadedInventoryCount, loadedTrips;
char loadedInventory[MAX_INVENTORY_CAPACITY];
bool loadedObjectives[NUM_OBJECTIVES];
char loadedEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int loadedCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

if(readLabelAndNumber(file,"PLAYER_FLOOR",loadedFloor)==false) 
    return false;  
if(readLabelAndNumber(file,"PLAYER_ROOM",loadedRoom)==false)
    return false;
if(readLabelAndNumber(file,"ENERGY",loadedEnergy)==false)
    return false;
if(readLabelAndNumber(file,"TIME",loadedTime)==false)
    return false;
if(readLabelAndNumber(file,"SCORE",loadedScore)==false)
    return false;
if(readLabelAndNumber(file,"EMERGENCY_TRIPS",loadedTrips)==false)
    return false;
if(readLabelAndNumber(file,"INVENTORY_COUNT",loadedInventoryCount)==false)
    return false;
if(loadedFloor<1 || loadedFloor>NUM_FLOORS || loadedRoom<1 || loadedRoom>ROOMS_PER_FLOOR)
    return false;
if(loadedEnergy<0 || loadedEnergy>MAX_ENERGY || loadedTime<0 || loadedTime>MAX_TIME || loadedScore<0)
    return false;
if(loadedTrips<0 || loadedTrips>EMERGENCY_TRIPS_GRANTED)
    return false;
if(loadedInventoryCount<0 || loadedInventoryCount>MAX_INVENTORY_CAPACITY)
    return false;

string label;

file>>label;
if(label!="INVENTORY")
    return false;
for(int i=0; i<MAX_INVENTORY_CAPACITY;i++)
    loadedInventory[i]=ENT_NONE;
for(int i=0; i<loadedInventoryCount;i++)
    file>>loadedInventory[i];

file>>label;
if(label!="OBJECTIVES")
    return false;
for(int i=0;i<NUM_OBJECTIVES;i++){
    int flag;
    file>>flag;
    loadedObjectives[i]=(flag==1);}

for(int floor=0;floor<NUM_FLOORS;floor++){
    for(int room=0;room<ROOMS_PER_FLOOR;room++){
        int savedFloor,savedRoom,savedCount;
        file>>label>>savedFloor>>savedRoom>>savedCount;
        if(file.fail() || label!="ROOM" || savedFloor!=floor+1 || savedRoom!=room+1)
            return false;
        if(savedCount<0 || savedCount>MAX_ENTITIES_PER_ROOM)
            return false;
        loadedCounts[floor][room]=savedCount;
        for(int slot=0;slot<MAX_ENTITIES_PER_ROOM;slot++)
            loadedEntities[floor][room][slot]=ENT_NONE;
        for(int slot=0;slot<savedCount; slot++)
            file>>loadedEntities[floor][room][slot];
    }    
}

if(file.fail())
    return false;
file.close();

playerFloor=loadedFloor;
playerRoom=loadedRoom;
energy=loadedEnergy;
time=loadedTime;
score=loadedScore;
emergencyTripsLeft=loadedTrips;
inventoryCount=loadedInventoryCount;

for(int i=0;i<MAX_INVENTORY_CAPACITY;i++)
    inventory[i]=loadedInventory[i];
for(int i=0;i<NUM_OBJECTIVES;i++)
    objectives[i] = loadedObjectives[i];
for(int floor=0;floor<NUM_FLOORS;floor++){
    for(int room=0;room<ROOMS_PER_FLOOR;room++){
        entityCounts[floor][room]=loadedCounts[floor][room];
        for(int slot=0;slot<MAX_ENTITIES_PER_ROOM;slot++)
            roomEntities[floor][room][slot]=loadedEntities[floor][room][slot];
    }
}
return true;
}

void writeGameSummaryReport(const char* filename,int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory){

ofstream file(filename);
if(!file.is_open()){
    cout<<"Could not write the summary file: "<<filename<<endl;
    return;}

file<<"====================================="<<endl;
file<<" THE LAST TRAIN - GAME SUMMARY REPORT"<<endl;
file<<"====================================="<<endl;
if(victory==true){
    file<<"Result: VICTORY"<<endl;}
else if(objectives[OBJ_MISSION_FAILED]==true){
    file<<"Result: DEFEAT (Energy or Time reached 0)"<<endl;}
else{
    file<<"Result: SESSION ENDED (mission not completed)"<<endl;}

file<<"Final Score: "<<score<<" / 520"<<endl;
file<<"Remaining Energy: "<<remainingEnergy<<endl;
file<<"Remaining Time: "<<remainingTime<<endl;
file<<endl;

file<<"Objective Checklist:"<<endl;
int completedCount=0;
for(int i=0;i<OBJ_MISSION_WON;i++){
    if(objectives[i]==true){
        file<<"  [X] "<<getObjectiveName(i)<<endl;
        completedCount++;}
    else{
        file<<"  [ ] "<<getObjectiveName(i)<<endl;}
}
file<<"Objectives completed: "<<completedCount<<" / "<<OBJ_MISSION_WON<<endl;
file<<endl;

file<<"Session Audit ("<<auditCount<<" actions):"<<endl;
if(auditCount==0){
    file<<"  (no actions recorded)"<<endl;}
for(int i=0;i<auditCount;i++){
    file<<"  "<<auditLines[i]<<endl;}

file.close();
}
