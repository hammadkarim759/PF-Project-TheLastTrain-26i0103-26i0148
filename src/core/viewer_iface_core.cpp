#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <fstream>
#include <string>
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

// map of the building
void renderAsciiBuilding(int playerFloor, int playerRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]){
(void)horizontalConn;
ifstream file("./data/building.txt");
if(!file.is_open()){
    cout<<"Map file not found."<<endl;
    return;}

string label="F"+to_string(playerFloor)+"-R"+to_string(playerRoom);
string line;
int lineNumber=0;

while(getline(file,line)){
    lineNumber++;
    if(!line.empty() && line[line.size()-1]=='\r'){
        line.erase(line.size()-1);}

    // line 1 is the title and the drawing ends at line 17
    if(lineNumber>=2 && lineNumber<=17){
        size_t position=line.find(label);
        if(position!=string::npos && line.size()>=position+10){
            line.replace(position+5,5," [P] ");}
        cout<<line<<endl;}
}
file.close();

cout<<"D door  W window  L locked  # wall  L1 Lift 1  L2 Lift 2  S stairs  [P] you"<<endl;
cout<<"-------------------------------------------"<<endl;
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
