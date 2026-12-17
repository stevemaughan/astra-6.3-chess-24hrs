#pragma once
#include "board.h"
struct Sample {
    U occ;
    Byte codes[16];
    int16_t score;
    int8_t outcome;
    Byte stm;
    int index;
    void pack(const Board& b,int v,int i){
        occ=b.occ();score=v;stm=b.us;index=i;
        U o=occ;
        int n=0;
        while(o){
            int p=b.at[pop(o)];
            if(n&1)codes[n/2]|=p<<4;
            else codes[n/2]=p;
            n++;
        }
    }
    Board unpack()const{
        Board b={};
        b.ep=64;b.us=stm;b.key=castleKey[0]^(stm?turnKey:0);
        U o=occ;
        int n=0;
        while(o){
            int p=(codes[n/2]>>(4*(n&1)))&15;
            b.put(p,pop(o));n++;
        }
        return b;
    }
};
static_assert(sizeof(Sample)==32);
