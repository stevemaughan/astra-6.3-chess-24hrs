#pragma once
#include "model.h"
namespace net {
#ifndef NETFILE
#define NETFILE "source/weights.nn"
#endif
asm(".section .rdata, \"dr\"\n"
    ".balign 64\n"
    ".global nn_weights\n"
    "nn_weights:\n"
    ".incbin \"" NETFILE "\"\n"
    ".text\n");
extern "C" const Quantized nn_weights;
struct alignas(64) Acc {
    int16_t data[2][D];
    const Board* board;
    bool valid;
};
Acc stack[140];
inline __m256i load(const int16_t* x){return _mm256_load_si256((const __m256i*)x);}
inline void save(int16_t* x,__m256i v){_mm256_store_si256((__m256i*)x,v);}
inline void apply(int16_t* out,const int16_t* in,int add,int sub,int cap){
    const auto& w=nn_weights.input;
    if(cap<0){
        for(int i=0;i<D;i+=16)
            save(out+i,_mm256_sub_epi16(_mm256_add_epi16(load(in+i),load(w[add]+i)),load(w[sub]+i)));
    }else{
        for(int i=0;i<D;i+=16)
            save(out+i,_mm256_sub_epi16(_mm256_add_epi16(load(in+i),load(w[add]+i)),
                                      _mm256_add_epi16(load(w[sub]+i),load(w[cap]+i))));
    }
}
inline void accumulate(const Board& b,Acc& a,const Acc* prev,int c,U add,U sub){
    int mask=reflect(c,b.ks(c));
    auto& out=a.data[c];
    auto& w=nn_weights.input;
    if(!prev||mask!=reflect(c,prev->board->ks(c))){
        memcpy(out,nn_weights.bias,sizeof(out));
        U o=b.occ();
        while(o){
            int i=pop(o),f=feature(b.at[i],i,c,mask);
            for(int j=0;j<D;j+=16)save(out+j,_mm256_add_epi16(load(out+j),load(w[f]+j)));
        }
        return;
    }
    const Board& p=*prev->board;
    const auto& in=prev->data[c];
    if(add&&!more(add)&&sub&&count(sub)<=2){
        int s=lsb(add),f=pop(sub);
        apply(out,in,feature(b.at[s],s,c,mask),feature(p.at[f],f,c,mask),
            sub?feature(p.at[lsb(sub)],lsb(sub),c,mask):-1);
        return;
    }
    memcpy(out,in,sizeof(out));
    while(add){
        int i=pop(add),f=feature(b.at[i],i,c,mask);
        for(int j=0;j<D;j+=16)save(out+j,_mm256_add_epi16(load(out+j),load(w[f]+j)));
    }
    while(sub){
        int i=pop(sub),f=feature(p.at[i],i,c,mask);
        for(int j=0;j<D;j+=16)save(out+j,_mm256_sub_epi16(load(out+j),load(w[f]+j)));
    }
}
inline int infer(const Board& b,const Acc& a){
    int g=bucket(count(b.occ()));
    __m256i sums[4]={};
    for(int side=0;side<2;side++){
        const int16_t* x=a.data[b.us^side];
        const int16_t* w=nn_weights.out[g]+side*D;
        #pragma GCC unroll 16
        for(int i=0;i<D;i+=16){
            __m256i h=_mm256_min_epi16(_mm256_max_epi16(load(x+i),_mm256_setzero_si256()),_mm256_set1_epi16(Q1));
            __m256i prod=_mm256_mullo_epi16(h,load(w+i));
            int lane=(i/16)%4;
            sums[lane]=_mm256_add_epi32(sums[lane],_mm256_madd_epi16(prod,h));
        }
    }
    __m256i acc=_mm256_add_epi32(_mm256_add_epi32(sums[0],sums[1]),_mm256_add_epi32(sums[2],sums[3]));
    __m128i lo=_mm_add_epi32(_mm256_castsi256_si128(acc),_mm256_extracti128_si256(acc,1));
    lo=_mm_add_epi32(lo,_mm_srli_si128(lo,8));lo=_mm_add_epi32(lo,_mm_srli_si128(lo,4));
    int sum=nn_weights.intercept[g]+_mm_cvtsi128_si32(lo);
    return clamp(material(b)+int((int64_t(sum)*Scale)/(Q1*Q1*Q2)),-20000,20000);
}
inline int eval(const Board& b,int ply){
    auto& a=stack[ply];
    const Acc *prev=nullptr;
    for(int i=ply-1;i>=0;i--)if(stack[i].valid){prev=&stack[i];break;}
    U add=0,sub=0;
    if(prev){
        const Board& p=*prev->board;
        U diff=(p.side[0]^b.side[0])|(p.side[1]^b.side[1]);
        // Deep descendants can replace a piece by another of the same color.
        for(int t=P;t<=K;t++)diff|=p.pieces[t]^b.pieces[t];
        add=b.occ()&diff;
        sub=p.occ()&diff;
    }
    for(int c=0;c<2;c++)accumulate(b,a,prev,c,add,sub);
    // Caller keeps ancestor boards alive through the full child search.
    a.board=&b;a.valid=true;
    return infer(b,a);
}
}
