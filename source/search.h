#pragma once
#include "eval.h"
#include "params.h"
#ifdef NEURAL
#include "neural.h"
#endif
inline int staticScore(const Board& b,[[maybe_unused]] int ply){
#ifdef NEURAL
    return net::eval(b,ply);
#else
    return evaluate(b);
#endif
}
using Clock=chrono::steady_clock;
mutex ioLock;
void sendLine(string s){lock_guard lk(ioLock);cout<<s<<endl;}
constexpr int MaxPly=128, INF=32000, Mate=31000, Win=30000, None=32001;
enum Bound{NoBound,Upper,Lower,Exact};
struct Entry{
    uint16_t lock;
    Move move;
    int16_t value,eval;
    Byte depth,flags;
    int age()const{return flags&248;}
    int bound()const{return flags&3;}
    bool pv()const{return flags&4;}
    int score(int ply)const{return value>Win?value-ply:value<-Win?value+ply:value;}
};
struct Bucket{Entry slots[3];short padding;};
static_assert(sizeof(Bucket)==32);
struct Table{
    vector<Bucket> data;
    int epoch=0;
    void resize(int mb){
        vector<Bucket>().swap(data);
        try{data.resize(size_t(mb)*1024*1024/sizeof(Bucket));}
        catch(...){data.resize(32768);}
    }
    void reset(){memset(data.data(),0,data.size()*sizeof(Bucket));epoch=0;}
    Bucket* bucket(U h){return &data[(size_t(uint32_t(h))*data.size())>>32];}
    void prefetch(U h){__builtin_prefetch(bucket(h));}
    Entry* find(U h){
        Entry* best=nullptr;
        int merit=100000;
        for(Entry &x:bucket(h)->slots){
            if(!x.bound()||x.lock==uint16_t(h>>48))return &x;
            int m=x.depth+2*x.pv()-((epoch-x.age())&248);
            if(m<merit)merit=m,best=&x;
        }
        return best;
    }
    void store(Entry *x,U h,int depth,int ply,int v,int ev,Move move,int bound,bool pv){
        bool same=x->bound()&&x->lock==uint16_t(h>>48);
        if(same&&!move)move=x->move;
        if(same&&bound!=Exact&&x->age()==epoch&&depth+4+2*pv<x->depth)return;
        int packed=v>Win?v+ply:v<-Win?v-ply:v;
        *x={uint16_t(h>>48),move,int16_t(packed),int16_t(ev),Byte(depth),Byte(epoch|bound|(pv?4:0))};
    }
} tt;
inline bool see(const Board& b,Move m,int threshold){
    int t=to(m),f=from(m),p=type(b.at[f]),v=b.victim(m);
    if(p==K&&abs(t-f)==2)return threshold<=0;
    int gain=val[v]-threshold;
    if(promo(m))gain+=val[promo(m)]-val[P],p=promo(m);
    if(gain<0)return false;
    gain-=val[p];
    if(gain>=0)return true;
    U o=b.occ()^bit(f);
    if(v&&!b.at[t])o^=bit(t^8);
    U att=b.attackers(t,o);
    int c=b.us^1;
    for(;;){
        U us=att&o&b.side[c];if(!us)break;
        int k=P;while(!(us&b.pieces[k]))++k;
        c^=1;
        gain=-gain-1-val[k];
        if(gain>=0){
            if(k==K&&(att&o&b.side[c]))c^=1;
            break;
        }
        o^=bit(lsb(us&b.pieces[k]));
        att|=b.sliders(t,o);
    }
    return c!=b.us;
}
int reduction[128][256];
void initSearch(){
    for(int i=1;i<128;i++)for(int j=1;j<256;j++)
        reduction[i][j]=int(1.024*(param::v[param::ReductionBase]+log(i)*log(j)*param::v[param::ReductionSlope]));
}
using Hist=int16_t;
void update(Hist& h,int bonus,int maxH=16384){
    bonus=clamp(bonus,-maxH,maxH);h+=bonus-int(h)*abs(bonus)/maxH;
}
struct History {
    Hist main[2][4][4096];
    Hist captures[1024][7];
    Hist continuation[1024][1024];
    Hist correction[2][3][16384];
    Hist follow[1024][1024];
    Move reply[1024];
    void reset(){memset(this,0,sizeof(*this));}
} history;
struct Limits{
    Clock::time_point start=Clock::now();
    int depth=110;
    int64_t hard=INT64_MAX,soft=INT64_MAX;
    U nodes=UINT64_MAX;
    bool infinite=false,game=false;
};
struct Frame {
    int prev,ev;
    U threats;
    int previousIndex;
    bool quiet;
    Move killer;
    Move pv[MaxPly];
    int len;
};
struct Item{Move m;int score;};
struct Search{
    atomic<bool> stop=false;
    U nodes=0;
    int sel=0,iteration=0;
    Limits limit;
    Frame frames[MaxPly+8]{};
    Frame* ss=frames+4;
    U path[MaxPly+256];
    int root=0;
    U spent[4096]{};
    int64_t elapsed()const{return chrono::duration_cast<chrono::milliseconds>(Clock::now()-limit.start).count();}
    bool halt(){
        if(stop.load(memory_order_relaxed))return true;
        if(nodes>=limit.nodes||(!(nodes&511)&&elapsed()>=limit.hard)){stop=true;return true;}
        return false;
    }
    bool drawn(const Board& b,int ply,bool check){
        if(b.half>=100)return !check||b.hasMove();
        if(b.insufficient())return true;
        int n=root+ply,seen=0;
        for(int i=4;i<=min(b.half,n);i+=2)
            if(path[n-i]==b.key&&(i<=ply||++seen>=2))return true;
        return false;
    }
    U attackedByEnemy(const Board& b)const{
        const int e=b.us^1;
        U map=pawnHits(e,b.bb(e,P))|king[b.ks(e)];
        U n=b.bb(e,N);
        while(n)map|=knight[pop(n)];
        U d=b.side[e]&(b.pieces[B]|b.pieces[Q]);
        U r=b.side[e]&(b.pieces[R]|b.pieces[Q]);
        while(d)map|=bishop[pop(d)](b.occ());
        while(r)map|=rook[pop(r)](b.occ());
        return map;
    }
    static int index(U danger,Move m){
        return (bool(danger&bit(from(m)))<<1)+bool(danger&bit(to(m)));
    }
    int hist(const Board& b,Frame *s,Move m,int id)const{
        return history.main[b.us][index(s->threats,m)][m&4095]+history.continuation[s->prev][id]+
            history.continuation[s[-1].prev][id]+history.continuation[s[-3].prev][id]/2;
    }
    void reward(const Board& b,Frame *s,Move m,int bonus){
        int id=b.at[from(m)]*64+to(m);
        if(b.noisy(m))update(history.captures[id][b.victim(m)],bonus);
        else{
            update(history.main[b.us][index(s->threats,m)][m&4095],bonus);
            for(int i:{0,1,3})if(s[-i].prev)update(history.continuation[s[-i].prev][id],i==3?bonus/2:bonus);
        }
    }
    int order(const Board& b,Frame *s,Item *items,Move hash,bool caps){
        List l;b.gen(l,caps);
        int n=0;
        Move counter=history.reply[s->prev];
        for(Move m:l){
            int id=b.at[from(m)]*64+to(m),score;
            if(m==hash)score=2000000;
            else if(b.noisy(m)){
                int v=b.victim(m);
                score=val[v]*24+val[promo(m)]*20+history.captures[id][v]-type(b.at[from(m)])*24;
                score+=caps||see(b,m,-score/64)?1000000:-100000;
            }else if(m==s->killer)score=900000;
            else if(m==counter)score=800000;
            else score=hist(b,s,m,id);
            items[n++]={m,score};
        }
        return n;
    }
    Move pick(Item* a,int i,int n){
        int best=i;
        for(int j=i+1;j<n;j++)if(a[j].score>a[best].score)best=j;
        swap(a[best],a[i]);return a[i].m;
    }
    void line(Frame *s,Move m){
        s->pv[0]=m;s->len=1+s[1].len;
        memcpy(s->pv+1,s[1].pv,sizeof(Move)*s[1].len);
    }
    static int nonPawnKey(const Board& b){return (b.key^b.pkey)&16383;}
    static int minorKey(const Board& b){
        U x=(b.pieces[N]|b.pieces[B]|b.pieces[K]);
        return (x*0x8d329fc1b21dcbf5ULL)>>50;
    }
    int corrected(const Board& b,Frame *s,int raw){
        auto& corr=history.correction[b.us];
        int adjustment=4*corr[0][b.pkey&16383]+3*corr[1][nonPawnKey(b)]+2*corr[2][minorKey(b)];
        if(s->prev&&s[-1].prev)adjustment+=3*history.follow[s[-1].prev][s->prev];
        return clamp(raw*param::v[param::EvalScale]/1000+
            int(int64_t(adjustment)*param::v[param::CorrectionWeight]/1024000),-25000,25000);
    }
    int qsearch(const Board& b,int ply,int alpha,int beta){
        Frame *s=ss+ply;s->len=0;
        if(halt())return 0;
        nodes++;sel=max(sel,ply);
#ifdef NEURAL
        net::stack[ply].valid=false;
#endif
        bool check=b.check();
        if(drawn(b,ply,check))return 0;
        if(ply>=MaxPly-2)return staticScore(b,ply);
        path[root+ply]=b.key;
        bool pv=beta>alpha+1;
        Entry *entry=tt.find(b.key);
        bool hit=entry->bound()&&entry->lock==uint16_t(b.key>>48)&&check==(entry->eval==None);
        int tv=hit?entry->score(ply):None;
        if(hit&&!pv&&(entry->bound()&(tv>=beta?Lower:Upper)))return tv;
        int raw=check?None:hit?entry->eval:staticScore(b,ply);
        int best=check?-INF:corrected(b,s,raw);
        if(!check){
            if(hit&&abs(tv)<Win&&(entry->bound()&(tv>best?Lower:Upper)))best=tv;
            if(best>=beta)return best;
            alpha=max(alpha,best);
        }
        int fut=best+param::v[param::QMargin];
        Move bm=0;
        if(check)s->threats=attackedByEnemy(b);
        Item a[256];int n=order(b,s,a,hit?entry->move:0,!check);
        for(int i=0;i<n;i++){
            Move m=pick(a,i,n);
            if(!check&&!promo(m)){
                if(fut+val[b.victim(m)]<alpha){best=max(best,fut+val[b.victim(m)]);continue;}
                if(!see(b,m,0))continue;
            }
            Board child=b;
            if(!child.play(m))continue;
            tt.prefetch(child.key);
            s[1].prev=b.at[from(m)]*64+to(m);
            int v=-qsearch(child,ply+1,-beta,-alpha);
            if(stop.load(memory_order_relaxed))return 0;
            if(v>best){
                best=v;
                if(v>alpha){
                    bm=m;alpha=v;
                    if(pv)line(s,m);
                    if(v>=beta)break;
                }
            }
        }
        if(best==-INF)return ply-Mate;
        tt.store(entry,b.key,0,ply,best,raw,bm,best>=beta?Lower:Upper,hit&&entry->pv());
        return best;
    }
    int search(const Board& b,int depth,int ply,int alpha,int beta,bool cut,Move excluded=0){
        if(depth<=0)return qsearch(b,ply,alpha,beta);
        Frame *s=ss+ply;s->len=0;
        if(halt())return 0;
        nodes++;sel=max(sel,ply);
#ifdef NEURAL
        net::stack[ply].valid=false;
#endif
        bool pv=beta-alpha>1,check=b.check();
        if(ply){
            if(drawn(b,ply,check))return 0;
            alpha=max(alpha,ply-Mate);beta=min(beta,Mate-ply-1);
            if(alpha>=beta)return alpha;
        }
        if(ply>=MaxPly-2)return staticScore(b,ply);
        path[root+ply]=b.key;
        Entry *entry=tt.find(b.key);
        bool hit=entry->bound()&&entry->lock==uint16_t(b.key>>48)&&check==(entry->eval==None);
        Move hash=hit?entry->move:0;
        int tv=hit?entry->score(ply):None,td=hit?entry->depth:-1,tb=hit?entry->bound():0;
        bool wasPV=pv||(hit&&entry->pv());
        if(!excluded&&!pv&&td>=depth&&(tb&(tv>=beta?Lower:Upper))&&b.half<90){
            if(tv>=beta&&hash&&!b.noisy(hash))update(history.main[b.us][index(attackedByEnemy(b),hash)][hash&4095],min(1100,depth*depth*22));
            return tv;
        }
        int raw=check?None:hit?entry->eval:staticScore(b,ply);
        int ev=s->ev=check?None:corrected(b,s,raw);
        if(!excluded&&ply&&s->quiet&&!check&&s[-1].ev!=None){
            int diff=clamp(-12*(ev+s[-1].ev-22),-650,650);
            update(history.main[b.us^1][s->previousIndex/4096][s->previousIndex&4095],diff);
        }
        bool improving=!check&&ev>(s[-2].ev!=None?s[-2].ev:s[-4].ev);
        s[1].killer=0;
        int estimate=ev;
        if(!check&&hit&&abs(tv)<Win&&(tb&(tv>ev?Lower:Upper)))estimate=tv;
        if(!check&&!excluded&&!pv&&abs(beta)<Win){
            if(!wasPV&&depth<=9&&estimate-param::v[param::Rfp]*depth+param::v[param::Improve]*improving>=beta)return (estimate+beta)/2;
            if(depth<=4&&estimate+220+46*depth*depth<alpha){
                int q=qsearch(b,ply,alpha,beta);
                if(q<=alpha)return q;
            }
            if(depth>=3&&s->prev&&estimate>=beta&&ev>=beta-18*depth+48&&b.nonPawn(b.us)){
                Board child=b;child.pass();s[1].prev=0;s[1].quiet=false;
                int r=4+depth/3+min(3,(estimate-beta)/200);
                int v=-search(child,depth-r,ply+1,-beta,1-beta,!cut);
                if(v>=beta)return v>Win?beta:v;
            }
            int prob=beta+param::v[param::ProbCut]-45*improving;
            if(depth>=5&&prob<Win&&!(td>=depth-3&&tv<prob)){
                Item captures[256];
                int n=order(b,s,captures,hash,true);
                for(int i=0;i<n;i++){
                    Move m=pick(captures,i,n);
                    if(!see(b,m,prob-ev))continue;
                    Board child=b;
                    if(!child.play(m))continue;
                    tt.prefetch(child.key);
                    s[1].prev=b.at[from(m)]*64+to(m);
                    s[1].quiet=false;
                    int v=-qsearch(child,ply+1,-prob,1-prob);
                    if(v>=prob)v=-search(child,depth-4,ply+1,-prob,1-prob,!cut);
                    if(stop.load(memory_order_relaxed))return 0;
                    if(v>=prob){
                        tt.store(entry,b.key,depth-3,ply,v,raw,m,Lower,wasPV);
                        return v>=Win?v:v-(prob-beta);
                    }
                }
            }
        }
        if(!hash&&depth>=4&&(pv||cut)&&!excluded)depth--;
        s->threats=attackedByEnemy(b);
        int best=-INF,played=0,quiets=0,orig=alpha;
        Move bm=0,tried[64];int triedN=0;
        Item a[256];int n=order(b,s,a,hash,false);
        bool skipQuiet=false;
        for(int i=0;i<n;i++){
            Move m=pick(a,i,n);
            if(m==excluded)continue;
            bool noisy=b.noisy(m);
            int id=b.at[from(m)]*64+to(m);
            int h=noisy?history.captures[id][b.victim(m)]:hist(b,s,m,id);
            if(played&&best>-Win&&ply&&!check){
                if(!noisy){
                    if(skipQuiet)continue;
                    if(!pv&&depth<=8&&quiets>=(3+depth*depth*param::v[param::QuietLimit]/100)/(2-improving)){skipQuiet=true;continue;}
                    int rd=depth-reduction[min(depth,127)][played]/1024;
                    if(!pv&&rd<=4&&ev+param::v[param::FutMargin]+param::v[param::FutDepth]*rd+h/100<=alpha){skipQuiet=true;continue;}
                    if(rd<=3&&h < -4300*max(1,rd))continue;
                }
                if(depth<=8&&a[i].score<800000&&!see(b,m,noisy?-param::v[param::SeeCapture]*depth*depth:-param::v[param::SeeQuiet]*depth))continue;
            }
            Board child=b;if(!child.play(m))continue;
            tt.prefetch(child.key);
            bool gives=child.check();
            int extension=0;
            if(ply<iteration*2){
                if(ply&&!excluded&&m==hash&&depth>=6&&td>=depth-3&&(tb&Lower)&&abs(tv)<Win){
                    int bound=tv-depth*2;
                    int v=search(b,(depth-1)/2,ply,bound-1,bound,cut,m);
                    s->len=0;
                    if(v<bound)extension=1+(!pv&&v<bound-22);
                    else if(bound>=beta)return bound;
                    else if(tv>=beta)extension=-2;
                    else if(cut)extension=-1;
                }else if(gives&&depth<=10&&see(b,m,0))extension=1;
            }
            int next=depth-1+extension;
            s[1].prev=id;
            s[1].quiet=!noisy;
            s[1].previousIndex=index(s->threats,m)*4096+(m&4095);
            played++;quiets+=!noisy;
            U before=nodes;
            int v;
            if(played==1)v=-search(child,next,ply+1,-beta,-alpha,pv?false:!cut);
            else{
                int r=0;
                if(depth>=3&&played>=2+pv+2*!ply&&(!noisy||!wasPV)){
                    int scaled=reduction[min(depth,127)][played]+530*!improving+param::v[param::CutReduction]*cut-param::v[param::PVReduction]*pv-590*wasPV
                        -930*gives-830*(m==s->killer)-param::v[param::NoisyReduction]*noisy-h*param::v[param::HistoryWeight]/1000;
                    r=clamp(scaled/1024,0,max(0,next-1));
                }
                v=-search(child,next-r,ply+1,-alpha-1,-alpha,true);
                if(r&&v>alpha){
                    if(v>best+42+3*next&&ply<2*iteration)next++;
                    else if(v<best+9&&r>=2)next--;
                    if(next>0)v=-search(child,next,ply+1,-alpha-1,-alpha,!cut);
                    if(!noisy&&(v<=alpha||v>=beta)){
                        int bonus=min(1300,depth*depth*22)*(v<=alpha?-1:1);
                        if(s->prev)update(history.continuation[s->prev][id],bonus);
                        if(s[-1].prev)update(history.continuation[s[-1].prev][id],bonus/2);
                    }
                }
                if(pv&&v>alpha&&v<beta)v=-search(child,next,ply+1,-beta,-alpha,false);
            }
            if(!ply)spent[m&4095]+=nodes-before;
            if(stop.load(memory_order_relaxed))return 0;
            if(v>best){
                best=v;
                if(v>alpha){
                    alpha=v;bm=m;
                    if(pv)line(s,m);
                    if(v>=beta){
                        int bonus=min(2100,32*depth*depth+150*depth-80);
                        if(!noisy){s->killer=m;history.reply[s->prev]=m;}
                        reward(b,s,m,bonus);
                        for(int j=0;j<triedN;j++)if(!noisy||b.noisy(tried[j]))reward(b,s,tried[j],-bonus*3/4);
                        break;
                    }
                }
            }
            if(triedN<64)tried[triedN++]=m;
        }
        if(!played)return excluded?alpha:check?ply-Mate:0;
        if(!excluded){
            int bound=best>=beta?Lower:best>orig?Exact:Upper;
            tt.store(entry,b.key,depth,ply,best,raw,bm,bound,wasPV);
            if(!check&&abs(best)<Win&&(!bm||!b.noisy(bm))&&
               (bound==Exact||(bound==Upper?best<ev:best>ev))){
                int adj=clamp((best-ev)*depth*2,-1550,1550);
                auto& corr=history.correction[b.us];
                update(corr[0][b.pkey&16383],adj);
                update(corr[1][nonPawnKey(b)],adj);
                update(corr[2][minorKey(b)],adj);
                if(s->prev&&s[-1].prev)update(history.follow[s[-1].prev][s->prev],adj);
            }
        }
        return best;
    }
    void run(const Board& b,const vector<U>& past,const Limits& limits){
        limit=limits;sel=0;nodes=0;
        root=min(200,(int)past.size());
        copy(past.end()-root,past.end(),path);
        tt.epoch=(tt.epoch+8)&248;
        memset(spent,0,sizeof(spent));memset(frames,0,sizeof(frames));
        for(auto& f:frames)f.ev=None;
        List l;b.gen(l);
        Move best=0;int cnt=0;
        Entry *rootEntry=tt.find(b.key);
        Move hint=rootEntry->bound()&&rootEntry->lock==uint16_t(b.key>>48)?rootEntry->move:0;
        for(Move m:l){
            Board temp=b;
            if(temp.play(m)){
                if(!best||m==hint)best=m;
                cnt++;
            }
        }
        int prev=0,stable=0;
        bool reported=false;
        for(iteration=1;cnt&&iteration<=limit.depth;iteration++){
            int window=iteration>=5?param::v[param::Window]:INF;
            int a=max(-INF,prev-window),z=min(INF,prev+window);
            int v;
            sel=0;
            for(;;){
                v=search(b,iteration,0,a,z,false);
                if(stop)break;
                if(v<=a){z=(a+z)/2;a=max(-INF,v-window);}
                else if(v>=z){z=min(INF,v+window);}
                else break;
                window+=window/2+5;
            }
            if(stop||!ss->len)break;
            stable=ss->pv[0]==best?stable+1:0;
            best=ss->pv[0];
            auto ms=elapsed();
            ostringstream out;
            out<<"info depth "<<iteration<<" seldepth "<<sel<<" score ";
            if(abs(v)>Win)out<<"mate "<<(v>0?1:-1)*((Mate-abs(v)+1)/2);
            else out<<"cp "<<v;
            out<<" nodes "<<nodes<<" nps "<<nodes*1000/max<int64_t>(ms,1)<<" time "<<ms<<" pv";
            for(int j=0;j<ss->len;j++)out<<" "<<notation(ss->pv[j]);
            sendLine(out.str());
            reported=true;
            if(limit.game){
                double effort=double(spent[best&4095])/max<U>(1,nodes);
                double factor=clamp(1.35-0.12*min(stable,5)+clamp((prev-v)*0.008,-0.18,0.7),0.6,2.0);
                factor*=clamp(1.55-1.35*effort,0.5,1.4);
                if(cnt==1||ms>=limit.soft*factor||(abs(v)>Win&&iteration>=Mate-abs(v)))break;
            }
            if(ms>=limit.hard)break;
            prev=v;
        }
        if(!reported&&best){
            auto ms=elapsed();
            int ev=b.check()?0:staticScore(b,0);
            ostringstream out;
            out<<"info depth 0 seldepth "<<sel<<" score cp "<<ev<<" nodes "<<nodes
               <<" nps "<<nodes*1000/max<int64_t>(ms,1)<<" time "<<ms<<" pv "<<notation(best);
            sendLine(out.str());
        }
        while(limit.infinite&&!stop)this_thread::sleep_for(chrono::milliseconds(1));
        sendLine("bestmove "+notation(best));
    }
} engine;





