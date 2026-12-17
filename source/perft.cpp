#include "board.h"
U perft(const Board &b,int d){
    List l;b.gen(l);U n=0;
    for(Move m:l){
        Board child=b;
        if(child.play(m))n+=d==1?1:perft(child,d-1);
    }
    return n;
}
int main(int argc,char** argv){
    initBoard();
    int depth=argc>=2?atoi(argv[1]):6, threads=argc>=3?atoi(argv[2]):4;
    ifstream file("resources/perft/perft.epd");
    vector<string> tests;
    string line;
    while(getline(file,line))tests.push_back(line);
    if(tests.size()!=126)return 2;
    atomic<int> pos=0,ok=0; atomic<U> total=0;
    mutex out;
    vector<thread> runners;
    auto start=chrono::steady_clock::now();
    for(int i=0;i<threads;i++)runners.emplace_back([&]{
        for(;;){
            int id=pos++;if(id>=int(tests.size()))break;
            string s=tests[id]; replace(s.begin(),s.end(),';',' ');
            Board b;
            if(!b.fen(s)){lock_guard guard(out);cout<<"BAD FEN "<<id+1<<endl;continue;}
            istringstream in(s);
            string token;int d=0;
            while(in>>token)if(token.size()==2&&token[0]=='D'){
                int k=token[1]-'0'; if(k>depth)break;
                U target;in>>target;
                U n=perft(b,k);total+=n;
                if(n!=target){
                    lock_guard guard(out);cout<<"FAIL "<<id+1<<" at "<<k<<": "<<n<<" expected "<<target<<endl;
                }else d++;
            }
            if(d==depth)ok++;
            lock_guard guard(out);cout<<"Test "<<id+1<<" passed "<<d<<endl;
        }
    });
    for(auto& t:runners)t.join();
    cout<<ok<<"/126 to D"<<depth<<" nodes "<<total<<" seconds "<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
    return ok==126?0:1;
}
