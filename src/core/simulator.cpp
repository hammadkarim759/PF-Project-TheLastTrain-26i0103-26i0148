#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <string>
using namespace std;

// Modular simulation loop using primitive variables
static bool inputEnded = false;

static int readNumber(){
int number;
string restOfLine;

cin>>number;
if(cin.fail()){
    if(cin.eof()){
        inputEnded=true;}
    else{
        cin.clear();
        getline(cin,restOfLine);}
return -999;
}
getline(cin,restOfLine);
return number;
}

static char readSymbol(){
char symbol;
string restOfLine;

cin>>symbol;
if(cin.fail()){
    inputEnded=true;
    return ' ';}
getline(cin,restOfLine);
return symbol;
}

static string readCodeText(){
string codeText;
string restOfLine;

cin>>codeText;
if(cin.fail()){
    inputEnded=true;
    return "";}
getline(cin,restOfLine);
return codeText;
}
// stops the screen so the player can read the message before it is cleared
static void waitForEnter(){
string restOfLine;

cout<<endl;
cout<<"Press Enter to continue..."<<endl;
getline(cin,restOfLine);
if(cin.fail()){
    inputEnded=true;}
}

// gives the position of the item in the room, or -1 if it is not there
static int findEntityInRoom(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int floor, int room, int entityCount, char symbol){
for(int i=0;i<entityCount;i++){
    if(roomEntities[floor-1][room-1][i]==symbol){
        return i;}
}
return -1;
}

static int actionNumber=0;

static void recordAction(const string& description, bool success, int energy, int time){
actionNumber++;
string line="Action "+to_string(actionNumber)+": "+description;
if(success==false){
    line=line+" (rejected)";}
line=line+" | Energy "+to_string(energy)+", Time "+to_string(time);

addAuditEntry(line.c_str());
}

static void removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                 int floor, int room, int& entityCount, int position){
for(int i=position;i<entityCount - 1;i++){
    roomEntities[floor - 1][room - 1][i]=roomEntities[floor - 1][room - 1][i+1];}
entityCount--;
roomEntities[floor - 1][room - 1][entityCount]=ENT_NONE;
}

void runSimulation(int& playerFloor, int& playerRoom,int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
bool keepPlaying=true;
bool victory=false;
int menuChoice;

cout<<"Do you want to continue your saved game? (1 = Yes, 0 = No): "<<endl;
int resumeChoice=readNumber();
if(resumeChoice==1){
    bool loaded=loadGameStateFromFile(SAVE_FILE_PATH, playerFloor,playerRoom,energy,time,score,
                                      inventory,inventoryCount, objectives, emergencyTripsLeft,roomEntities, entityCounts);
    if(loaded==true){
        cout<<"Saved game loaded."<<endl;}
    else{
        cout<<"No valid saved game found. Starting a new game."<<endl;}
}

bool startRoomReady=validateStartingRoom(playerFloor, playerRoom, horizontalConn);

while(startRoomReady==false && inputEnded==false){
    cout<<"Choose your starting room."<<endl;
    cout<<"Enter starting floor (1 - 5): "<<endl;
    playerFloor=readNumber();
    cout<<"Enter starting room (1 - 4): "<<endl;
    playerRoom=readNumber();

    startRoomReady=validateStartingRoom(playerFloor, playerRoom, horizontalConn);
    if(startRoomReady==false && inputEnded==false){
        cout<<"That is not a valid starting room. Try again."<<endl;
        playerFloor=0;
        playerRoom=0;
    }
}

if(startRoomReady==false){
    cout<<"No input received. Closing the game."<<endl;
    return;
}

recordAction("Started the session in F"+to_string(playerFloor)+"-R"+to_string(playerRoom), true, energy, time);

while(keepPlaying==true && inputEnded==false){
    clearScreen();
    renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
    renderAsciiBuilding(playerFloor, playerRoom, horizontalConn);
    renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);

    cout<<"1. Move to another room"<<endl;
    cout<<"2. Inspect this room"<<endl;
    cout<<"3. Collect an item"<<endl;
    cout<<"4. Use an item"<<endl;
    cout<<"5. Unlock the cabinet (enter code)"<<endl;
    cout<<"6. Save game"<<endl;
    cout<<"7. Load saved game"<<endl;
    cout<<"8. Show objectives"<<endl;
    cout<<"9. Quit"<<endl;
    cout<<"Enter your choice: "<<endl;
    menuChoice=readNumber();

    if(inputEnded==true){
        cout<<"Input ended. Closing the game."<<endl;}
    else if(menuChoice==1){
        cout<<"Enter target floor (1 - 5): "<<endl;
        int targetFloor=readNumber();
        cout<<"Enter target room (1 - 4): "<<endl;
        int targetRoom=readNumber();

        bool lift2Operational=objectives[OBJ_LIFT2_ACTIVE];
        bool moved=handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom, energy, time,
                                       horizontalConn, inventory, inventoryCount, emergencyTripsLeft, lift2Operational);
        recordAction("Move to F"+to_string(targetFloor)+"-R"+to_string(targetRoom), moved, energy, time);
        waitForEnter();
    }
    else if(menuChoice==2){
        bool inspected=handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,entityCounts[playerFloor - 1][playerRoom - 1], objectives, score);
        recordAction("Inspect room F"+to_string(playerFloor)+"-R"+to_string(playerRoom), inspected, energy, time);
        waitForEnter();
    }
    else if(menuChoice==3){
        cout<<"Enter the symbol of the item (example <): "<<endl;
        char itemSymbol=readSymbol();

        bool hadCard=hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD);
        bool collected=handleCollectCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                                              inventory, inventoryCount, objectives);

        if(collected==true&&hadCard==false&&hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD)==true){
            emergencyTripsLeft=EMERGENCY_TRIPS_GRANTED;
            cout<<"The card allows "<<EMERGENCY_TRIPS_GRANTED<<" emergency trips on Lift 2."<<endl;
        }
        recordAction(string("Collect ")+getEntityName(itemSymbol), collected, energy, time);
        waitForEnter();
    }
    else if(menuChoice==4){
        cout<<"Enter the symbol of the item to use (example *): "<<endl;
        char itemSymbol=readSymbol();

        bool used=handleUseCommand(itemSymbol, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives);
        recordAction(string("Use ")+getEntityName(itemSymbol), used, energy, time);

        if(used==true && (itemSymbol==ENT_MEDICAL_KIT || itemSymbol==ENT_CAT_CARRIER)){
            char rescuedSymbol=ENT_PASSENGER;
            if(itemSymbol==ENT_CAT_CARRIER){
                rescuedSymbol=ENT_CAT;}

            int rescuedPosition=findEntityInRoom(roomEntities, playerFloor, playerRoom,entityCounts[playerFloor - 1][playerRoom - 1], rescuedSymbol);
            if(rescuedPosition!=-1){
                removeEntityFromRoom(roomEntities, playerFloor, playerRoom,entityCounts[playerFloor - 1][playerRoom - 1], rescuedPosition);
            }
        }
        waitForEnter();
    }
    else if(menuChoice==5){
        cout<<"Enter the 3 digit code: "<<endl;
        string codeText=readCodeText();

        bool unlocked=handleUnlockCabinetCommand(codeText.c_str(), playerFloor, playerRoom, objectives, score,roomEntities, entityCounts[playerFloor - 1][playerRoom - 1]);
        if(unlocked==true){
            applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);}
        recordAction("Unlock the cabinet",unlocked,energy,time);
        waitForEnter();
    }
    else if(menuChoice==6){
        bool saved=saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,
                                         roomEntities, entityCounts);
        if(saved==true){
            cout<<"Game saved to "<<SAVE_FILE_PATH<<endl;}
        else{
            cout<<"Could not save the game. Does the out folder exist?"<<endl;}
        recordAction("Save game", saved, energy, time);
        waitForEnter();
    }
    else if(menuChoice==7){
        bool loaded=loadGameStateFromFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,
                                            roomEntities, entityCounts);
        if(loaded==true){
            cout<<"Saved game loaded."<<endl;}
        else{
            cout<<"No valid saved game found."<<endl;}
        recordAction("Load saved game", loaded, energy, time);
        waitForEnter();
    }
    else if(menuChoice==8){
        renderObjectivesChecklist(objectives);
        waitForEnter();
    }
    else if(menuChoice==9){
        cout<<"Save the game before quitting? (1 = Yes, 0 = No): "<<endl;
        int saveChoice=readNumber();
        if(saveChoice==1){
            bool saved=saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,
                                             roomEntities, entityCounts);
            if(saved==true){
                cout<<"Game saved."<<endl;}
            else{
                cout<<"Could not save the game."<<endl;}
        }
        recordAction("Quit the game", true, energy, time);
        keepPlaying=false;
    }
    else{
        cout<<"Invalid choice. Please enter a number from 1 to 9."<<endl;
        waitForEnter();
    }

    if(keepPlaying==true &&checkEndConditions(energy, time, objectives)==true){
        keepPlaying=false;}
}

if(objectives[OBJ_MISSION_WON]==true){
    victory=true;}
else if(energy<=0 || time<=0){
    objectives[OBJ_MISSION_FAILED]=true;}

cout<<endl;
renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);

if(victory==true){
    cout<<"MISSION COMPLETE! The train leaves the station with everyone safe."<<endl;}
else if(objectives[OBJ_MISSION_FAILED]==true){
    if(energy<=0){
        cout<<"MISSION FAILED. You ran out of Energy."<<endl;}
    else{
        cout<<"MISSION FAILED. You ran out of Time."<<endl;}
}
else{
    cout<<"Session ended. The mission was not completed."<<endl;}
cout<<"Final Score: "<<score<<endl;

writeGameSummaryReport(SUMMARY_FILE_PATH, score, energy, time, objectives, victory);
cout<<"Summary written to "<<SUMMARY_FILE_PATH<<endl;

clearAuditLog();
}

bool handleMoveCommand(int targetFloor, int targetRoom,int& currentFloor, int& currentRoom,int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational){
if(targetFloor<1 || targetFloor>NUM_FLOORS || targetRoom<1 || targetRoom>ROOMS_PER_FLOOR){
    cout<<"That room does not exist. Floors are 1 - 5 and rooms are 1 - 4."<<endl;
    return false;
}

if(targetFloor==currentFloor && targetRoom==currentRoom){
    cout<<"You are already in that room."<<endl;
    return false;
}

char connType;
bool connected=isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType);

if(connected==false){
    if(connType==CONN_SOLID_WALL){
        cout<<"A solid wall blocks the way. There is no passage."<<endl;}
    else{
        cout<<"That room is not directly connected to this room."<<endl;}
    return false;
}

if(connType==CONN_LOCKED_DOOR&&canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)==false){
    cout<<"The door is locked. You need the Master Key."<<endl;
    return false;}
if(connType==CONN_LIFT1&&canUseLift1(currentFloor, targetFloor)==false){
    cout<<"Lift 1 does not go there."<<endl;
    return false;}
if(connType==CONN_LIFT2){
    if(canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)==false){
        cout<<"Lift 2 is not working. Install the Fuse at the Control Panel or use the Emergency Access Card."<<endl;
        return false;}
    if(canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)==false){
        cout<<"You need the Lift Pass to use Lift 2."<<endl;
        return false;}
}

if(connType==CONN_WINDOW){
    cout<<"You climb through the window."<<endl;
    applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
}
else if(connType==CONN_LIFT1||connType==CONN_LIFT2){
    cout<<"You ride the lift."<<endl;
    applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);

    if(connType==CONN_LIFT2&&lift2Operational==false){
        emergencyTripsLeft--;
        cout<<"Emergency trip used. Trips left: "<<emergencyTripsLeft<<endl;}
}
else{
    cout<<"You walk to the next room."<<endl;
    applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
}

currentFloor=targetFloor;
currentRoom=targetRoom;
cout<<"You are now in F"<<currentFloor<<"-R"<<currentRoom<<"."<<endl;
return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,int& energy, int& time,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,bool objectives[NUM_OBJECTIVES], int& score){
cout<<"You search the room carefully..."<<endl;
applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

if(entityCount==0){
    cout<<"There is nothing here."<<endl;
    return true;
}

for(int i=0;i<entityCount;i++){
    char symbol=roomEntities[currentFloor - 1][currentRoom - 1][i];

    int clueIndex=-1;
    if(symbol==ENT_CLUE_4){
        clueIndex=OBJ_CLUE_4;}
    else if(symbol==ENT_CLUE_2){
        clueIndex=OBJ_CLUE_2;}
    else if(symbol==ENT_CLUE_7){
        clueIndex=OBJ_CLUE_7;}

    if(clueIndex!=-1){
        if(objectives[clueIndex]==false){
            objectives[clueIndex]=true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout<<"You found a clue: the digit "<<symbol<<"! (+"<<SCORE_CLUE_FOUND<<" score)"<<endl;
        }
        else{
            cout<<"The clue digit "<<symbol<<" is here (already found)."<<endl;}
    }
    else{
        cout<<"You see: "<<getEntityName(symbol)<<" ["<<symbol<<"]"<<endl;}
}
return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
int position=findEntityInRoom(roomEntities, currentFloor, currentRoom, entityCount, itemSymbol);

if(position==-1){
    cout<<"That item is not in this room."<<endl;
    return false;}
if(itemSymbol==ENT_ENERGY_PACK){
    applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, position);
    cout<<"You used an Energy Pack. +"<<BONUS_ENERGY_PACK<<" Energy."<<endl;
    return true;}
if(itemSymbol==ENT_EMERGENCY_TOOLKIT){
    applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, position);
    cout<<"You used the Emergency Toolkit. +"<<BONUS_EMERGENCY_TOOLKIT<<" Energy."<<endl;
    return true;}
if(itemSymbol==ENT_OBSERVATION_TOKEN){
    applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, position);
    cout<<"You used the Observation Token. +"<<BONUS_OBSERVATION_TOKEN<<" Time."<<endl;
    return true;}

if(itemSymbol==ENT_CLUE_4||itemSymbol==ENT_CLUE_2||itemSymbol==ENT_CLUE_7){
    cout<<"A clue cannot be picked up. Inspect the room to read it."<<endl;
    return false;
}
if(itemSymbol==ENT_PASSENGER||itemSymbol==ENT_CAT||itemSymbol==ENT_CONTROL_PANEL){
    cout<<"You cannot pick that up."<<endl;
    return false;
}
if(itemSymbol==ENT_CABINET_TRAIN_KEY&&objectives[OBJ_CABINET_UNLOCKED]==false){
    cout<<"The cabinet is locked. Enter the code first."<<endl;
    return false;}
if(inventoryCount>=MAX_INVENTORY_CAPACITY){
    cout<<"Your inventory is full."<<endl;
    return false;
}

addItem(inventory, inventoryCount, itemSymbol);
removeEntityFromRoom(roomEntities, currentFloor, currentRoom, entityCount, position);
applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
cout<<"You picked up: "<<getEntityName(itemSymbol)<<"."<<endl;

if(itemSymbol==ENT_MASTER_KEY){
    objectives[OBJ_MASTER_KEY]=true;
    applyScoreDelta(score, SCORE_KEY_COLLECT);}
else if(itemSymbol==ENT_FUSE){
    objectives[OBJ_FUSE_COLLECTED]=true;}
else if(itemSymbol==ENT_LIFT_PASS){
    objectives[OBJ_LIFT_PASS]=true;
    applyScoreDelta(score, SCORE_LIFT_PASS);
}
else if(itemSymbol==ENT_CAT_CARRIER){
    objectives[OBJ_CAT_CARRIER]=true;}
else if(itemSymbol==ENT_CABINET_TRAIN_KEY){
    objectives[OBJ_TRAIN_KEY]=true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);}
return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
if(hasItem(inventory, inventoryCount, itemSymbol)==false){
    cout<<"You do not have that item."<<endl;
    return false;}

if(itemSymbol==ENT_FUSE){
    if(currentFloor!=3 || currentRoom!=4){
        cout<<"The fuse must be installed at the Control Panel in F3-R4."<<endl;
        return false;}
    if(installFuseControlPanel(inventory, inventoryCount, objectives, score)==false){
        cout<<"The fuse cannot be installed right now."<<endl;
        return false;
    }
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    cout<<"The Fuse is installed. Lift 2 is working now! (+"<<SCORE_INSTALL_FUSE<<" score)"<<endl;
    return true;
}

if(itemSymbol==ENT_MEDICAL_KIT){
    if(currentFloor!=4 ||currentRoom!=1){
        cout<<"The injured passenger is in F4-R1. Use the Medical Kit there."<<endl;
        return false;
    }
    if(objectives[OBJ_PASSENGER_RESCUED]==true){
        cout<<"The passenger is already rescued."<<endl;
        return false;
    }
    removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
    objectives[OBJ_PASSENGER_RESCUED]=true;
    applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    cout<<"You treat the passenger. The passenger is rescued! (+"<<SCORE_RESCUE_PASSENGER<<" score)"<<endl;
    return true;
}

if(itemSymbol==ENT_CAT_CARRIER){
    if(currentFloor!=3||currentRoom!=3){
        cout<<"The cat is in F3-R3. Use the Cat Carrier there."<<endl;
        return false;
    }
    if(objectives[OBJ_CAT_SECURED]==true){
        cout<<"The cat is already secured."<<endl;
        return false;
    }
    removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
    objectives[OBJ_CAT_SECURED]=true;
    applyScoreDelta(score, SCORE_SECURE_CAT);
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    cout<<"The cat is safe in the carrier! (+"<<SCORE_SECURE_CAT<<" score)"<<endl;
    return true;
}

if(itemSymbol==ENT_CABINET_TRAIN_KEY){
    if(currentFloor!=5|| currentRoom!=2){
        cout<<"The train is at the Boarding Platform in F5-R2."<<endl;
        return false;
    }
    if(objectives[OBJ_PASSENGER_RESCUED]==false||objectives[OBJ_CAT_SECURED]==false){
        cout<<"You cannot leave yet. Rescue the passenger and secure the cat first."<<endl;
        return false;
    }
    removeItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
    objectives[OBJ_TRAIN_PREPARED]=true;
    objectives[OBJ_MISSION_WON]=true;
    applyScoreDelta(score, SCORE_PREPARE_TRAIN);
    applyScoreDelta(score, SCORE_MISSION_VICTORY);
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    cout<<"The train is prepared and everyone is on board! (+"<<SCORE_PREPARE_TRAIN<<" and +"<<SCORE_MISSION_VICTORY<<" score)"<<endl;
    return true;
}

if(itemSymbol==ENT_MASTER_KEY){
    cout<<"The Master Key opens the locked door by itself when you walk through it."<<endl;
    return false;}

cout<<"You cannot use that item like this."<<endl;
return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount){
int position=findEntityInRoom(roomEntities, currentFloor, currentRoom, entityCount, ENT_CABINET_TRAIN_KEY);

if(currentFloor!=5||currentRoom!=1||position==-1){
    cout<<"There is no cabinet in this room."<<endl;
    return false;}

if(objectives[OBJ_CABINET_UNLOCKED]==true){
    cout<<"The cabinet is already unlocked. Collect the Train Key."<<endl;
    return false;}

if(verifyCabinetCode(code, objectives)==false){
    int cluesFound=0;
    if(objectives[OBJ_CLUE_4]==true){
        cluesFound++;}
    if(objectives[OBJ_CLUE_2]==true){
        cluesFound++;}
    if(objectives[OBJ_CLUE_7]==true){
        cluesFound++;}
    cout<<"The cabinet does not open. Clues found: "<<cluesFound<<" / 3"<<endl;
    return false;}

objectives[OBJ_CABINET_UNLOCKED]=true;
applyScoreDelta(score, SCORE_CABINET_UNLOCK);
cout<<"Click! The cabinet opens. The Train Key is inside. (+"<<SCORE_CABINET_UNLOCK<<" score)"<<endl;
return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]){
if(objectives[OBJ_MISSION_WON]==true){
    return true;}
if(energy<=0||time<=0){
    return true;}
return false;
}