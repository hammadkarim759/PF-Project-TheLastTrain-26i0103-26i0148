#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

static const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] ={{"Entrance Lobby", "Reception", "Waiting Area", "Utility Room" },
{"Lounge", "Archive", "Lab", "Meeting Room" },{"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room" },
{"First Aid Station", "Medical Room", "Maintenance Corridor", "Office" },{"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck" }
};

static void printBar(int value,int maxValue){
int filled=(value*10)/maxValue;

cout<<"[";
for(int i=0;i<10;i++){
    if (i<filled){
        cout << "#";}
    else{
        cout << "-";}
}
cout<<"]";
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft){
printHeader("THE LAST TRAIN - STATUS");

cout<<"Location : F"<<playerFloor<<"-R"<<playerRoom;
cout<<" ("<<roomNames[playerFloor-1][playerRoom-1]<<")"<<endl;
cout<<"Energy   : "<<energy<<" / "<<MAX_ENERGY<<" ";
printBar(energy,MAX_ENERGY);
cout<<endl;

cout<<"Time     : "<<time<<" / "<<MAX_TIME<<" ";
printBar(time,MAX_TIME);
cout<<endl;

cout<<"Score    : "<<score<<" / 520"<<endl;
cout<<"Emergency lift trips left: "<<emergencyTripsLeft<<endl;

cout<<"Inventory: ";
if(inventoryCount==0){
    cout << "(empty)";}
for(int i=0;i<inventoryCount;i++){
    cout<<"["<<inventory[i]<<"] "<<getEntityName(inventory[i]);
    if(i<inventoryCount-1){
        cout<<", ";}
}
cout<<endl;
cout<<"-------------------------------------------"<<endl;
}

void renderRoomDetails(int floor, int room,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCount){
cout<<"You are in F"<<floor<<"-R"<<room<<" ("<<roomNames[floor-1][room-1]<<")"<<endl;
cout<<"Things in this room:"<<endl;

bool somethingShown=false;
bool clueHere=false;

for(int i=0;i<entityCount;i++){
    char symbol=roomEntities[floor-1][room-1][i];
    if(symbol==ENT_CLUE_4 || symbol==ENT_CLUE_2 || symbol==ENT_CLUE_7){
        clueHere = true;}
    else{
        cout<<"  ["<<symbol<<"] "<<getEntityName(symbol)<<endl;
        somethingShown=true;}
}
if(somethingShown==false){
    cout<<"  (nothing visible)"<<endl;}
if(clueHere==true){
    cout<<"  Something is hidden here, try to inspect the room."<<endl;}
cout<<"-------------------------------------------"<<endl;
}

static void printConnection(char connType){
if(connType==CONN_DOOR){
    cout<<" D ";}
else if(connType==CONN_WINDOW){
    cout<<" W ";}
else if(connType==CONN_LOCKED_DOOR){
    cout<<" L ";}
else if(connType==CONN_SOLID_WALL){
    cout<<" # ";}
else if(connType==CONN_LIFT1){
    cout<<"L1 ";}
else{
    cout << "   ";}
}

void renderAsciiBuilding(int playerFloor, int playerRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){
const char* stairLabels[NUM_FLOORS]={"S1   ","S1,S2","S2   ","S3   ","S3   " };
cout<<"           R1      R2      R3      R4"<<endl;
for(int floor=NUM_FLOORS;floor>=1;floor--){
    cout<<"F"<<floor<<" "<<stairLabels[floor-1]<<" ";

    for(int room=1;room<=ROOMS_PER_FLOOR;room++){
        if(floor==playerFloor && room==playerRoom){
            cout<<"[ P ]";}
        else{
            cout<< "[   ]";}
        if(room<ROOMS_PER_FLOOR){
            printConnection(horizontalConn[floor-1][room-1]);}
    }

if(floor==2 || floor==4 || floor==5){
    cout<<" L2";}
cout<<endl;
}

cout<<"D = Door, W = Window, L = Locked door, # = Wall"<<endl;
cout<<"S = Stairs, L1 = Lift 1, L2 = Lift 2 (in room 4)"<<endl;
cout<<"-------------------------------------------"<< endl;
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){
printHeader("MISSION OBJECTIVES");

for(int i=0;i<OBJ_MISSION_WON;i++){
    if(objectives[i]==true){
        cout<<"  [X] "<<getObjectiveName(i)<<endl;}
    else{
        cout<<"  [ ] "<<getObjectiveName(i)<<endl;}
}
}
