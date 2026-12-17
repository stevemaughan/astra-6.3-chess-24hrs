#pragma once
#include "board.h"
#ifndef WIDTH
#define WIDTH 256
#endif
#ifndef KING_GROUPS
#define KING_GROUPS 1
#endif
namespace net {
constexpr int D=WIDTH,F=768*KING_GROUPS,Groups=8,Q1=255,Q2=64,Scale=400;
constexpr int basis[]={0,110,330,345,545,1040,0};
inline int material(const Board& b){
    int v=0;
    for(int p=P;p<Q+1;p++)v+=basis[p]*(2*count(b.bb(b.us,p))-count(b.pieces[p]));
    return v;
}
inline int bucket(int n){return (n-2)*Groups/32;}
inline int reflect(int perspective,int kingSquare){
    int orientation=(perspective*56) ^ (file(kingSquare)>=4?7:0);
    if constexpr(KING_GROUPS==1)return orientation;
    int king=kingSquare^orientation;
    int group=king<2?0:king<8?1:king<16?2:3;
    return orientation+768*group;
}
inline int feature(int p,int square,int c,int mask){
    return (type(p)-1+6*(color(p)^c))*64+(square^mask);
}
struct alignas(64) Quantized {
    int16_t input[F][D],bias[D],out[Groups][2*D];
    int32_t intercept[Groups];
};
}
