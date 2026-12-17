#pragma once
#include "board.h"
struct Score {
    int mg,eg;
    Score& operator+=(Score b){mg+=b.mg;eg+=b.eg;return *this;}
    Score& operator-=(Score b){mg-=b.mg;eg-=b.eg;return *this;}
    Score operator*(int k)const{return {mg*k,eg*k};}
};
Score pst[7][64];
U adjacent[64],ahead[2][64],pathMask[2][64],area[2][64];
void initEval(){
    for(int s=0;s<64;s++){
        int f=file(s),r=rankOf(s);
        int x=min(f,7-f),y=min(r,7-r);
        int central=x+y-3;
        pst[P][s]={93+6*x+r*3+(x==3&&r>=3?16:0),119+3*r-3*x};
        pst[N][s]={323+11*central+4*y-(r==0?14:0)+(r>=3&&r<6?9:0),316+8*central};
        pst[B][s]={338+5*central+2*r-(r==0?12:0),334+4*central};
        pst[R][s]={500+3*x+2*r,562+3*y};
        pst[Q][s]={991+2*central-(r>2?6:0),1036+5*central};
        pst[K][s]={12-13*x-13*r+(f==6||f==2?14:0),13*central+3*r};
        adjacent[s]=sides(A<<f);
        for(int c:{0,1}){
            ahead[c][s]=fill(c,forward(c,bit(s)));
            pathMask[c][s]=ahead[c][s]|sides(ahead[c][s]);
            area[c][s]=king[s]|bit(s)|forward(c,king[s]);
        }
    }
}
struct PawnEntry {
    U key,passed;
    Score score[2];
    void build(const Board& b){
        key=b.pkey; passed=0;
        for(int c:{0,1}){
            Score v{};
            U pawns=b.bb(c,P),enemy=b.bb(c^1,P),p=pawns;
            U defended=pawnHits(c,pawns);
            while(p){
                int s=pop(p),r=rankOf(rel(c,s)),f=file(s);
                v+=pst[P][rel(c,s)];
                bool isolated=!(adjacent[s]&pawns);
                bool doubled=ahead[c][s]&pawns;
                bool opposed=ahead[c][s]&enemy;
                if(isolated)v-=Score{11+6*!opposed,14};
                if(doubled)v-=Score{11,20};
                if(bit(s)&defended)v+=Score{8+3*r,7+2*r};
                if(sides(bit(s))&pawns)v+=Score{2*r+1,2*r};
                if(!isolated&&!(pawns&adjacent[s]&~ahead[c][s] & ~sides(ahead[c][s]))&&
                   (forward(c,bit(s))&pawnHits(c^1,enemy)))v-=Score{10,11};
                if(!doubled&&!(pathMask[c][s]&enemy)){
                    passed|=bit(s);
                    static constexpr int mg[]={0,1,6,14,29,56,104};
                    static constexpr int eg[]={0,9,17,29,52,92,162};
                    v+=Score{mg[r],eg[r]+3*abs(3-f)};
                }
            }
            score[c]=v;
        }
    }
};
PawnEntry pawnTable[16384];
int evaluate(const Board& b){
    U o=b.occ(),allP=b.pieces[P];
    int phase=min(24,count(b.pieces[N]|b.pieces[B])+2*count(b.pieces[R])+4*count(b.pieces[Q]));
    PawnEntry& data=pawnTable[b.pkey&16383];
    if(data.key!=b.pkey)data.build(b);
    U patt[2]={pawnHits(0,b.bb(0,P)),pawnHits(1,b.bb(1,P))};
    U attacked[2],twice[2],minor[2]{},rookAtt[2]{},by[2][7]{};
    int danger[2]{},attackers[2]{};
    Score score[2];
    for(int c:{0,1}){
        int e=c^1,k=b.ks(c),ek=b.ks(e);
        Score v=data.score[c];v+=pst[K][rel(c,k)];
        U own=b.side[c],p=b.bb(c,P);
        U outpost=patt[c]&~fill(e,patt[e]);
        U zone=area[e][ek];
        U safe=~(patt[e]|p|bit(k));
        attacked[c]=patt[c]|king[k];
        twice[c]=patt[c]&king[k];
        if(more(b.bb(c,B)))v+=Score{31,52};
        U pass=data.passed&own;
        while(pass){
            int s=pop(pass),r=rankOf(rel(c,s)),dest=s+(c?-8:8);
            v.eg+=(dist(ek,dest)*5-dist(k,dest)*3-3)*max(0,r-2);
            if(o&bit(dest))v-=Score{r*r/2,r*r};
            else if(!(ahead[c][s]&o))v+=Score{r*r/3,r*r/2};
        }
        int shield=0;
        for(int f=max(file(k)-1,0);f<=min(file(k)+1,7);f++){
            U line=A<<f;
            U shelter=line&p&fill(c,bit(k&56)<<f);
            if(!shelter)shield+=22;
            else {
                int near=c?63-__builtin_clzll(shelter):lsb(shelter);
                shield+=min(18,6*max(0,abs(rankOf(near)-rankOf(k))-1));
            }
            if(!(line&allP))shield+=12;
        }
        danger[e]+=shield/2;
        v.mg-=shield/3;
        for(int t=N;t<=Q;t++){
            U men=b.bb(c,t);
            while(men){
                int s=pop(men),r=rankOf(rel(c,s));
                v+=pst[t][rel(c,s)];
                U a=attacks(t,s,o);
                by[c][t]|=a;
                twice[c]|=attacked[c]&a;attacked[c]|=a;
                U press=a&zone;
                if(press){
                    static constexpr int power[]={0,0,16,15,23,34};
                    danger[c]+=power[t]+6*count(press);attackers[c]++;
                }
                int m=count(a&safe);
                if(t<=B){
                    minor[c]|=a;
                    v+=t==N?Score{5,4}*(m-4):Score{5,5}*(m-6);
                    if(r>=3&&r<=5&&(bit(s)&outpost))v+=t==N?Score{29,14}:Score{15,9};
                    if(forward(c,bit(s))&allP)v+=Score{8,3};
                    if(t==B)v-=Score{3,4}*count((bit(s)&dark?dark:~dark)&p);
                    v.mg-=2*dist(s,ek);
                }else if(t==R){
                    rookAtt[c]|=a;
                    v+=Score{3,5}*(m-6);
                    U line=A<<file(s);
                    if(!(line&p))v+=line&allP?Score{13,5}:Score{27,12};
                    if(r==6&&rankOf(rel(c,ek))>=6)v+=Score{14,28};
                }else v+=Score{1,2}*(m-11);
            }
        }
        score[c]=v;
    }
    for(int c:{0,1}){
        int e=c^1,k=b.ks(e);
        U weak=attacked[c]&~twice[e]&(~attacked[e]|king[k]|by[e][Q]);
        U safe=~b.side[c]&(~attacked[e]|(weak&twice[c]));
        int d=danger[c]+10*count(weak&area[e][k]);
        if(safe&by[c][N]&knight[k])d+=21;
        if(safe&by[c][R]&rook[k](o))d+=28;
        if(safe&by[c][B]&bishop[k](o))d+=18;
        if(safe&by[c][Q]&(rook[k](o)|bishop[k](o)))d+=19;
        d=max(0,d-32-48*!b.bb(c,Q)-14*(attackers[c]<2));
        score[c].mg+=min(650,d*d/68);
        score[c].eg+=d/7;
        U targets=b.nonPawn(e);
        score[c]+=Score{45,36}*count(targets&patt[c]);
        score[c]+=Score{28,20}*count((b.pieces[R]|b.pieces[Q])&b.side[e]&minor[c]);
        score[c]+=Score{26,19}*count(b.bb(e,Q)&rookAtt[c]);
        score[c]+=Score{27,22}*count(targets&attacked[c]&~attacked[e]);
        score[c]+=Score{10,15}*count(b.bb(e,P)&attacked[c]&~attacked[e]);
        score[c]+=Score{6,7}*count(targets&attacked[c]&~patt[e]);
    }
    Score v=score[b.us];v-=score[b.us^1];
    int strong=v.eg>0?b.us:b.us^1;
    if(!b.bb(strong,P)&&count(b.nonPawn(strong))==1&&!(b.side[strong]&(b.pieces[R]|b.pieces[Q])))v.eg/=8;
    if(phase==2&&count(b.pieces[B])==2&&count(b.pieces[B]&dark)==1&&b.bb(0,B)&&b.bb(1,B))v.eg=v.eg*5/8;
    if(!allP&&(!b.nonPawn(0)||!b.nonPawn(1))){
        int k=b.ks(strong^1);
        v.eg+=(strong==b.us?1:-1)*(160-20*min(file(k),7-file(k))-20*min(rankOf(k),7-rankOf(k))-14*dist(k,b.ks(strong)));
    }
    int result=(v.mg*phase+v.eg*(24-phase))/24+15;
    return clamp(result,-20000,20000);
}
