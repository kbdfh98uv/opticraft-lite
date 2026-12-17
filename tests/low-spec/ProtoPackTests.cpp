#include "protocol/OcProtoTable.h"
#include <cstdlib>
#include <iostream>
int main(int argc,char** argv){
    if(argc!=2)return 1;
    protocol::OcProtoTable table;
    unsigned count=0;
    for(int id:{393,404,477,573,735,751,755,757,759,761,762,763,764,765,766,767,768,769,770,771,772,773,774,775,776,777}){
        if(!table.loadJava(id,argv[1])||table.protoId()!=static_cast<unsigned>(id)||!table.blockStateCount())return 2;
        ++count;
    }
    if(!table.loadBedrock(argv[1])||!table.blockStateCount())return 3;
    std::cout<<count+1<<" supplied protocol tables loaded successfully\n";
}
