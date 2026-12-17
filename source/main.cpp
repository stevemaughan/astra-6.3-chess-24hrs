#include "search.h"
#include <condition_variable>
int number(const string& s,int fallback){
    char* tail=nullptr;
    auto n=strtoll(s.c_str(),&tail,10);
    return tail==s.c_str()||*tail?fallback:int(clamp(n,-1000000000LL,1000000000LL));
}
Limits parseLimits(istringstream& in,int c){
    Limits l;string s;
    int left=-1,inc=0,mt=-1,mtg=0;
    while(in>>s){
        if(s=="infinite"){l.infinite=true;continue;}
        if(s!="depth"&&s!="nodes"&&s!="movetime"&&s!="movestogo"&&s!="wtime"&&s!="btime"&&s!="winc"&&s!="binc")continue;
        string x;if(!(in>>x))break;
        int v=max(0,number(x,0));
        if(s=="depth")l.depth=clamp(v,1,110);
        if(s=="nodes")l.nodes=v;
        if(s=="movetime")mt=v;
        if(s=="movestogo")mtg=min(v,100);
        if(s==(c?"btime":"wtime"))left=v;
        if(s==(c?"binc":"winc"))inc=v;
    }
    if(!l.infinite){
        if(mt>=0)l.hard=max(0,mt-2);
        else if(left>=0){
            l.game=true;
            int reserve=min(210,90+min(110,inc)+left/64);
            if(!inc||mtg==1)reserve=min(reserve,15+left/6);
            int64_t avail=max(0,left-reserve);
            l.soft=min<int64_t>(avail,avail/(mtg?min(mtg,28):26)+inc*0.78);
            l.hard=min<int64_t>(avail,min<int64_t>(mtg==1?avail:avail*2/5+inc/4,l.soft*4+4));
        }
    }
    return l;
}
int main(){
    ios::sync_with_stdio(false);cin.tie(nullptr);
    initBoard();initEval();initSearch();
    Board b;b.fen(initial);vector<U> past;
    mutex lock;
    condition_variable signal;
    bool busy=false,shutdown=false;
    Limits next;
    thread worker([&]{
        unique_lock guard(lock);
        for(;;){
            signal.wait(guard,[&]{return shutdown||busy;});
            if(shutdown)return;
            guard.unlock();
            engine.run(b,past,next);
            guard.lock();
            busy=false;
            signal.notify_one();
        }
    });
    auto finish=[&](){
        unique_lock guard(lock);
        engine.stop=true;
        signal.wait(guard,[&]{return !busy;});
    };
    string line;
    while(getline(cin,line)){
        istringstream in(line);string cmd;
        if(!(in>>cmd))continue;
        if(cmd=="uci"){
            sendLine("id name Astra 6.3 chess 24hrs\n"
                     "id author Astra 6.3\n"
                     "option name Hash type spin default 32 min 1 max 2048\n"
                     "option name Clear Hash type button\n"
#ifdef TUNING
                     "option name Tune type string default base\n"
#endif
                     "uciok");
        }else if(cmd=="isready"){
            if(tt.data.empty())tt.resize(32);
            sendLine("readyok");
        }else if(cmd=="quit")break;
        else if(cmd=="stop")finish();
        else if(cmd=="ucinewgame"){
            finish();history.reset();tt.reset();
        }else if(cmd=="setoption"){
            string name,tok,value;in>>tok;
            while(in>>tok&&tok!="value"){
                if(name.size())name+=" ";
                name+=tok;
            }
            for(char& ch:name)ch=tolower((unsigned char)ch);
            if(name=="hash"&&(in>>value)){finish();tt.resize(clamp(number(value,32),1,2048));}
            else if(name=="clear hash"){finish();tt.reset();}
#ifdef TUNING
            else if(name=="tune"&&(in>>value)){
                finish();
                if(param::configure(value))initSearch();
                else if(value!="base")sendLine("info string bad parameters");
            }
#endif
        }else if(cmd=="position"){
            finish();string tok;in>>tok;
            Board tmp;
            if(tok=="fen"){
                string fen;
                while(in>>tok&&tok!="moves")fen+=tok+" ";
                if(!tmp.fen(fen))continue;
            }else if(tok=="startpos"){tmp.fen(initial);in>>tok;}
            else continue;
            past.clear();b=tmp;
            if(tok=="moves")while(in>>tok){
                Move m=b.parse(tok);if(!m)break;
                past.push_back(b.key);b.play(m);
            }
        }else if(cmd=="go"){
            finish();Limits l=parseLimits(in,b.us);
            if(tt.data.empty())tt.resize(32);
            unique_lock guard(lock);
            next=l;
            engine.stop=false;busy=true;
            signal.notify_one();
        }else if(cmd=="eval"){finish();sendLine("info string static "+to_string(staticScore(b,0)));}
    }
    finish();
    {
        unique_lock guard(lock);
        shutdown=true;
        signal.notify_one();
    }
    worker.join();
}


