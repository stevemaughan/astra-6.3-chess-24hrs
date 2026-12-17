#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <immintrin.h>
#include <limits>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
using U = uint64_t;
using Move = uint16_t;
using Byte = uint8_t;
enum { Empty, P, N, B, R, Q, K };
constexpr int val[]={0,100,320,335,510,960,20000};
constexpr U A=0x0101010101010101ULL, H=A<<7, dark=0xaa55aa55aa55aa55ULL;
constexpr U bit(int s){return 1ULL<<s;}
constexpr int file(int s){return s&7;}
constexpr int rankOf(int s){return s>>3;}
constexpr int rel(int c,int s){return s^(56*c);}
constexpr int pc(int c,int t){return c*8+t;}
constexpr int type(int p){return p&7;}
constexpr int color(int p){return p>>3;}
constexpr int lsb(U b){return __builtin_ctzll(b);}
constexpr int count(U b){return __builtin_popcountll(b);}
inline int pop(U &b){int s=lsb(b);b&=b-1;return s;}
inline bool more(U b){return b&(b-1);}
inline U forward(int c,U b){return c?b>>8:b<<8;}
inline U sides(U b){return ((b&~H)<<1)|((b&~A)>>1);}
inline U pawnHits(int c,U b){return forward(c,sides(b));}
inline U fill(int c,U b){
    if(c){b|=b>>8;b|=b>>16;return b|(b>>32);}
    b|=b<<8;b|=b<<16;return b|(b<<32);
}
constexpr int from(Move m){return m&63;}
constexpr int to(Move m){return (m>>6)&63;}
constexpr int promo(Move m){return m>>12;}
constexpr Move moveOf(int f,int t,int pr=0){return f+64*t+4096*pr;}
string square(int s){return string(1,'a'+file(s))+char('1'+rankOf(s));}
string notation(Move m){
    if(!m)return "0000";
    string r=square(from(m))+square(to(m));
    if(promo(m))r+="  nbrq"[promo(m)];
    return r;
}
const string initial="rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
U knight[64],king[64],pawn[2][64],z[16][64],castleKey[16],epKey[65],turnKey;
Byte rightsMask[64];
struct Slider {
    U mask,*data;
    U operator()(U b)const{return data[_pext_u64(b,mask)];}
} rook[64],bishop[64];
U pool[110000];
inline U attacks(int t,int s,U occ){
    if(t==N)return knight[s];
    if(t==K)return king[s];
    if(t==B)return bishop[s](occ);
    if(t==R)return rook[s](occ);
    return rook[s](occ)|bishop[s](occ);
}
int dist(int s,int t){return max(abs(file(s)-file(t)),abs(rankOf(s)-rankOf(t)));}
U random64(U& x){
    x^=x>>12; x^=x<<25; x^=x>>27;
    return x*2685821657736338717ULL;
}
void initBoard(){
    U seed=0x87f01a31c5b947e3ULL;
    for(auto &row:z)for(U &v:row)v=random64(seed);
    for(U &v:castleKey)v=random64(seed);
    turnKey=random64(seed);
    U *next=pool;
    for(int s=0;s<64;s++){
        epKey[s]=random64(seed);
        rightsMask[s]=15;
        for(int t=0;t<64;t++){
            if(dist(s,t)==1)king[s]|=bit(t);
            if(abs((file(s)-file(t))*(rankOf(s)-rankOf(t)))==2)knight[s]|=bit(t);
        }
        for(int c:{0,1})pawn[c][s]=pawnHits(c,bit(s));
        for(int diag:{0,1}){
            Slider &a=diag?bishop[s]:rook[s];
            auto ray=[&](U blockers){
                U m=0;
                for(int d:{1,-1,8,-8,7,-7,9,-9}){
                    if((abs(d)==7||abs(d)==9)!=diag)continue;
                    for(int j=s+d;j>=0&&j<64&&dist(j,j-d)==1;j+=d){
                        m|=bit(j);
                        if(bit(j)&blockers)break;
                    }
                }
                return m;
            };
            U edges=((A|H)&~(A<<file(s)))|((255ULL|(255ULL<<56))&~(255ULL<<(s&56)));
            a.mask=ray(0)&~edges;
            a.data=next;
            for(int i=0;i<(1<<count(a.mask));i++)*next++=ray(_pdep_u64(i,a.mask));
        }
    }
    assert(next<=end(pool));
    for(int c:{0,1}){
        rightsMask[rel(c,4)]&=~(3<<(2*c));
        rightsMask[rel(c,7)]&=~(1<<(2*c));
        rightsMask[rel(c,0)]&=~(2<<(2*c));
    }
}
struct List {
    Move a[256];
    int n=0;
    void add(Move m){a[n++]=m;}
    Move* begin(){return a;}
    Move* end(){return a+n;}
};
struct Board {
    U pieces[7],side[2],key,pkey;
    Byte at[64],us,castle,ep;
    int half;
    U occ()const{return side[0]|side[1];}
    U bb(int c,int t)const{return side[c]&pieces[t];}
    int ks(int c)const{return lsb(bb(c,K));}
    U nonPawn(int c)const{return side[c]&~(pieces[K]|pieces[P]);}
    void flip(int p,int s){
        pieces[type(p)]^=bit(s); side[color(p)]^=bit(s);
        key^=z[p][s];
        if(type(p)==P)pkey^=z[p][s];
    }
    void put(int p,int s){flip(p,s);at[s]=p;}
    void remove(int s){flip(at[s],s);at[s]=0;}
    U sliders(int s,U o)const{
        return (bishop[s](o)&(pieces[B]|pieces[Q]))|(rook[s](o)&(pieces[R]|pieces[Q]));
    }
    U attackers(int s,U o)const{
        return sliders(s,o)|(knight[s]&pieces[N])|(king[s]&pieces[K])|
            (pawn[0][s]&bb(1,P))|(pawn[1][s]&bb(0,P));
    }
    bool hit(int s,int c,U o)const{
        U b=side[c];
        if(b&((knight[s]&pieces[N])|(king[s]&pieces[K])|(pawn[c^1][s]&pieces[P])))return true;
        return b&sliders(s,o);
    }
    bool check()const{return hit(ks(us),us^1,occ());}
    int victim(Move m)const{return to(m)==ep&&type(at[from(m)])==P?P:type(at[to(m)]);}
    bool noisy(Move m)const{return promo(m)||at[to(m)]||(to(m)==ep&&type(at[from(m)])==P);}
    // A non-capturable en passant square does not affect repetition.
    int legalEP(int target,int c)const{
        if(target>=64||target<0||rel(c,target)/8!=5||at[target]||at[target^8]!=pc(c^1,P))return 64;
        U src=pawn[c^1][target]&bb(c,P);
        while(src){
            U o=(occ()^bit(pop(src))^bit(target^8))|bit(target);
            if(!(attackers(ks(c),o)&side[c^1]&o))return target;
        }
        return 64;
    }
    bool fen(const string& str){
        *this={};
        string layout,turn,r,e; istringstream in(str);
        if(!(in>>layout>>turn>>r>>e))return false;
        int i=0;
        for(char ch:layout){
            if(ch=='/')continue;
            if(ch>='1'&&ch<='8'){i+=ch-'0';continue;}
            auto pos=string(".PNBRQK..pnbrqk").find(ch);
            if(i>=64||pos==string::npos||!type(pos))return false;
            put(pos,(i++)^56);
        }
        if(i!=64||count(bb(0,K))!=1||count(bb(1,K))!=1||count(side[0])>16||count(side[1])>16||
           (pieces[P]&0xff000000000000ffULL))return false;
        us=turn=="b";
        for(int j=0;j<4;j++)if(r.find("KQkq"[j])!=string::npos)castle|=1<<j;
        ep=e.size()==2?legalEP(e[0]-'a'+8*(e[1]-'1'),us):64;
        in>>half;
        half=clamp(half,0,10000);
        key^=castleKey[castle]^epKey[ep]^(us?turnKey:0);
        return !hit(ks(us^1),us,occ());
    }
    void pass(){
        key^=turnKey^epKey[ep]; ep=64; us^=1;half=0;
    }
    bool play(Move m){
        int f=from(m),t=to(m),p=at[f],c=us;
        key^=turnKey^castleKey[castle]^epKey[ep];
        half=(at[t]||type(p)==P)?0:half+1;
        if(at[t])remove(t);
        else if(t==ep&&type(p)==P)remove(t^8);
        remove(f);put(promo(m)?pc(c,promo(m)):p,t);
        if(type(p)==K&&abs(t-f)==2){
            int r=t>f?f+3:f-4;
            remove(r);put(pc(c,R),(f+t)/2);
        }
        us^=1;
        if(hit(ks(c),us,occ()))return false;
        castle&=rightsMask[f]&rightsMask[t];
        ep=type(p)==P&&abs(t-f)==16?legalEP((t+f)/2,us):64;
        key^=castleKey[castle]^epKey[ep];
        return true;
    }
    void gen(List& l,bool caps=false)const{
        int c=us,d=c?-8:8;
        U o=occ(),enemy=side[c^1],targets=caps?enemy:~side[c];
        U pp=bb(c,P);
        while(pp){
            int f=pop(pp),a=f+d,r=rel(c,f)>>3;
            U dest=pawn[c][f]&(enemy|(ep!=64?bit(ep):0));
            if(!at[a]&&(!caps||r==6)){
                dest|=bit(a);
                if(r==1&&!at[a+d])dest|=bit(a+d);
            }
            while(dest){
                int t=pop(dest);
                if(r==6){
                    for(int pr=Q;pr>=N;pr--)l.add(moveOf(f,t,pr));
                }else l.add(moveOf(f,t));
            }
        }
        for(int t=N;t<=K;t++){
            U men=bb(c,t);
            while(men){
                int f=pop(men); U dest=attacks(t,f,o)&targets;
                while(dest)l.add(moveOf(f,pop(dest)));
            }
        }
        if(caps)return;
        int f=rel(c,4),rights=(castle>>(c*2))&3;
        if(rights&&at[f]==pc(c,K)&&!hit(f,c^1,o)){
            if((rights&1)&&at[f+3]==pc(c,R)&&!at[f+1]&&!at[f+2]&&!hit(f+1,c^1,o))l.add(moveOf(f,f+2));
            if((rights&2)&&at[f-4]==pc(c,R)&&!at[f-1]&&!at[f-2]&&!at[f-3]&&!hit(f-1,c^1,o))l.add(moveOf(f,f-2));
        }
    }
    bool hasMove()const{
        List l;gen(l);
        for(auto m:l){Board b=*this;if(b.play(m))return true;}
        return false;
    }
    Move parse(const string& s)const{
        List l;gen(l);
        for(Move m:l)if(notation(m)==s){Board b=*this;if(b.play(m))return m;}
        return 0;
    }
    bool insufficient()const{
        if(pieces[P]|pieces[Q]|pieces[R])return false;
        if(!more(pieces[B]|pieces[N]))return true;
        return !pieces[N]&&(!(pieces[B]&dark)||!(pieces[B]&~dark));
    }
};
