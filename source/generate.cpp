#include "search.h"
#include "sample.h"
U rng;
unsigned randInt(int n){return random64(rng)%n;}
Move selectMove(const Board &b,int budget,int& result, const vector<U>& past){
    auto &e=engine;
    e.limit=Limits{};e.stop=false;
    e.limit.nodes=budget*3;
    e.nodes=0;e.sel=0;
    e.root=min(150,(int)past.size());
    copy(past.end()-e.root,past.end(),e.path);
    tt.epoch=(tt.epoch+8)&248;
    Move bm=0;result=0;
    for(int d=1;d<=18;d++){
        e.iteration=d;
        int v=e.search(b,d,0,-INF,INF,false);
        if(e.stop||!e.ss->len)break;
        result=v;bm=e.ss->pv[0];
        if(e.nodes>=U(budget)||abs(v)>Win)break;
    }
    return bm;
}
bool generate(vector<Sample>& samples,int budget){
    Board b;b.fen(initial);
    int start=8+randInt(8);
    vector<U> past;
    int gameResult=0,streak=0,equal=0;
    for(int ply=0;ply<320;ply++){
        if(b.insufficient()||b.half>=100||count(past.begin(),past.end(),b.key)>=2)break;
        Move m=0;
        if(ply<start){
            List l;b.gen(l);int best=-1;
            for(Move x:l){
                Board child=b;
                if(!child.play(x))continue;
                int p=type(b.at[from(x)]);
                int value=randInt(1000);
                if(p==K||p==R)value-=130;
                if(p==P&&abs(to(x)-from(x))==16)value+=65;
                if(!see(b,x,-90))value-=160;
                if(value>best)best=value,m=x;
            }
            if(!m)return false;
        }else{
            int v=0;
            m=selectMove(b,budget,v,past);
            if(!m){
                if(!b.hasMove()){if(b.check())gameResult=b.us?1:-1;break;}
                return false;
            }
            if(ply==start&&abs(v)>200)return false;
            int white=b.us?-v:v;
            if(abs(v)>Win){gameResult=white>0?1:-1;break;}
            if(!b.noisy(m)&&!b.check()&&abs(v)<1800){
                Sample s{};s.pack(b,v,ply);samples.push_back(s);
            }
            if(white>850)streak=max(streak,0)+1;
            else if(white< -850)streak=min(streak,0)-1;
            else streak=0;
            if(abs(streak)>=8){gameResult=white>0?1:-1;break;}
            equal=(ply>110&&abs(v)<9)?equal+1:0;
            if(equal>=16)break;
        }
        past.push_back(b.key);
        if(!b.play(m))abort();
    }
    for(Sample& s:samples)s.outcome=s.stm?-gameResult:gameResult;
    return samples.size()>8;
}
int main(int argc,char** argv){
    if(argc!=5)return 1;
    initBoard();initEval();initSearch();tt.resize(8);
    rng=strtoull(argv[1],nullptr,10)*0x13e45f4798765321ULL+561087;
    int budget=atoi(argv[2]),target=atoi(argv[3]);
    ofstream file(argv[4],ios::binary);
    if(!file)return 2;
    Clock::time_point start=Clock::now();
    int n=0,games=0,attempts=0;
    vector<Sample> samples;
    for(;n<target;){
        samples.clear();attempts++;
        if(!(attempts%16))history.reset();
        if(!generate(samples,budget))continue;
        n+=samples.size();games++;
        file.write((const char*)samples.data(),samples.size()*sizeof(Sample));
        if(!file)return 3;
        if(games%100==0||n>=target){
            file.flush();
            double t=chrono::duration<double>(Clock::now()-start).count();
            cout<<"games "<<games<<" attempts "<<attempts<<" samples "<<n<<" seconds "<<int(t)<<" samples/s "<<int(n/t)<<endl;
        }
    }
}
