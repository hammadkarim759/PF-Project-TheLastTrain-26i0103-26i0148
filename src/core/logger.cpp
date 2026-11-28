#include "logger.h"
#include "util.h"
#include <fstream>
#include <cstring>

// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char* filename,int playerFloor,int playerRoom,int energy, int time, int score,
                        const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                        const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
if(filename==nullptr)
return false;
                        
std::ofstream file(filename);
if(!file.is_open()) return false;
file<<"PLAYER FLOOR: "<<playerFloor<<"\n";
file<<"PLAYER ROOM: "<<playerRoom<<"\n";
file<<"ENERGY: "<<energy<<"\n";
file<<"TIME: "<<time<<"\n";
file<<"SCORE: "<<score<<"\n";
file<<"INVENTORY COUNT: "<<inventoryCount<<"\n";
for(int i=0;i<inventoryCount && i<MAX_INVENTORY_CAPACITY;i++){
    file<<" "<<inventory[i];}
file<<"\n";

file<<"OBJECTIVES: ";
for(int i=0;i<NUM_OBJECTIVES;i++){
    file<< " "<< (objectives[i] ? 1 : 0);}
file<<"\n";
for(int f=0;f<NUM_FLOORS;f++){
    for(int r=0;r<ROOMS_PER_FLOOR;r++){
        file<<"ROOM "<<(f+1)<<" "<<(r+1)<<" "<<entityCounts[f][r];
        for(int e=0;e<entityCounts[f][r];e++){
            file<<" "<<roomEntities[f][r][e];}
        file<<"\n";}}
file.close();
return true;
}

static bool readWord(std::ifstream& file,char word[MAX_LINE_LEN]){
file.width(MAX_LINE_LEN);
return bool(file>>word);
}
static bool readIntField(std::ifstream& file,const char* key,int& value){
char word[MAX_LINE_LEN];
if(!readWord(file,word)) return false;
if(!stringEquals(word,key)) return false;
if(!(file>>value)) return false;
return true;}

bool loadGameStateFromFile(const char* filename,int& playerFloor,int& playerRoom,
                           int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
if(filename==nullptr) 
return false;

std::ifstream file(filename);
if(!file.is_open()) 
return false;

int f=0,r=0,e=0,t=0,s=0,trips=0,invCount=0;
char inv[MAX_INVENTORY_CAPACITY];
bool obj[NUM_OBJECTIVES];
char ents[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int counts[NUM_FLOORS][ROOMS_PER_FLOOR];

if(!readIntField(file,"PLAYER_FLOOR:",f)) return false;
if(!readIntField(file,"PLAYER_ROOM:",r)) return false;
if(!readIntField(file,"ENERGY:",e)) return false;
if(!readIntField(file,"TIME:",t)) return false;
if(!readIntField(file,"SCORE:",s)) return false;
if(!readIntField(file,"EMERGENCY_TRIPS:",trips)) return false;
if(!readIntField(file,"INVENTORY_COUNT:",invCount)) return false;
if(f<1 || f>NUM_FLOORS || r<1 || r>ROOMS_PER_FLOOR) return false;
if(e<0 || e>MAX_ENERGY || t<0 || t>MAX_TIME || s<0) return false;
if(trips<0 || trips>EMERGENCY_TRIPS_GRANTED) return false;
if(invCount<0 || invCount>MAX_INVENTORY_CAPACITY) return false;

char word[MAX_LINE_LEN];
if(!readWord(file,word) || !stringEquals(word,"INVENTORY:")) return false;
for(int i=0; i<invCount;i++){
    if(!(file>>inv[i])) return false;}
if(!readWord(file,word) || !stringEquals(word,"OBJECTIVES:")) return false;
for(int i=0;i<NUM_OBJECTIVES;i++) {
    int flag = 0;
    if(!(file>>flag)) return false;
    obj[i] = (flag != 0);}
for(int fl=0;fl<NUM_FLOORS;fl++){
    for(int rm=0;rm<ROOMS_PER_FLOOR;rm++){
        int fileFloor=0,fileRoom=0,cnt=0;
        if(!readWord(file,word) || !stringEquals(word,"ROOM")) return false;
        if(!(file>>fileFloor>>fileRoom>>cnt)) return false;
        if(fileFloor !=fl+1 || fileRoom !=rm+1) return false;
        if(cnt<0 || cnt>MAX_ENTITIES_PER_ROOM) return false;
        counts[fl][rm]=cnt;
        for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++){
            ents[fl][rm][k]=ENT_NONE;}
        for(int k=0;k<cnt;k++){
            if(!(file>>ents[fl][rm][k])) return false;}
    }
}
file.close();

playerFloor=f;
playerRoom=r;
energy=e;
time=t;
score=s;
emergencyTripsLeft=trips;
inventoryCount=invCount;
for(int i=0;i<invCount;i++)
    inventory[i]=inv[i];
for(int i=0;i<NUM_OBJECTIVES;i++)
    objectives[i]=obj[i];
for(int fl=0;fl<NUM_FLOORS;fl++){
    for(int rm=0;rm<ROOMS_PER_FLOOR;rm++){
        entityCounts[fl][rm]=counts[fl][rm];
        for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++)
            roomEntities[fl][rm][k]=ents[fl][rm][k];
    }
}
return true;
}
