#include "params.h"
#include <cstdlib>
#include <iomanip>
using namespace param;
using State=array<double,Size>;
string parameters(const State& s){
    ostringstream line;
    for(int i=0;i<Size;i++){
        if(i)line<<',';
        line<<max(1,int(lround(baseline[i]+s[i]*steps[i])));
    }
    return line.str();
}
int main(int argc,char** argv){
    if(argc!=3)return 1;
    int iterations=atoi(argv[1]),number=atoi(argv[2]);
    if(iterations<1||number<1)return 1;
    U seed=0x34708ca3b3125d8ULL+number;
    State theta{},avg{};
    int n=0;
    string trial="source/build/tune"+to_string(number);
    if(ifstream(trial+".csv"))return 2;
    ofstream log(trial+".csv");
    ofstream errors(trial+".err");
    auto start=chrono::steady_clock::now();
    for(int t=0;t<iterations;t++){
        State dir,left,right;
        double rad=pow(1+t/100.,-.101);
        double rate=.64*pow(1+t/115.,-.602);
        for(int i=0;i<Size;i++){
            dir[i]=random64(seed)&1?1:-1;
            left[i]=theta[i]+rad*dir[i];
            right[i]=theta[i]-rad*dir[i];
        }
        int numberSeed=(random64(seed)%1000000000)+1;
        string cmd="resources\\fastchess\\fastchess.exe -engine cmd=source/build/probe.exe name=A option.Tune="+parameters(left)
                 +" -engine cmd=source/build/probe.exe name=B option.Tune="+parameters(right)
                 +" -each tc=0.75+0.015 option.Hash=16 -openings file=resources/fastchess/UHO.pgn format=pgn order=random plies=16"
                  " -rounds 5 -repeat -concurrency 5 -recover -config outname=source/build/tune.json -srand "+to_string(numberSeed)
                 +" > "+trial+".log 2> "+trial+".stderr";
        if(system(cmd.c_str())!=0){cerr<<"match failed"<<endl;return 3;}
        ifstream file(trial+".log");
        bool finished=false,reliable=true;
        string s;int games=0,w=0,l=0,d=0;
        while(getline(file,s)){
            if(s.find("Games: ")==0){
                if(sscanf(s.c_str(),"Games: %d, Wins: %d, Losses: %d, Draws: %d",&games,&w,&l,&d)!=4)return 4;
            }
            if(s.find("Finished match")!=string::npos)finished=true;
            if(s.find("overrun")!=string::npos||s.find("disconnect")!=string::npos||s.find("illegal")!=string::npos){
                reliable=false;errors<<t<<' '<<s<<endl;
            }
        }
        if(!finished||games!=10||w+l+d!=10)return 5;
        double signal=reliable?(w-l)*.1:0;
        for(int i=0;i<Size;i++){
            theta[i]=clamp(theta[i]*.998+rate*signal*dir[i]/rad,-2.1,2.1);
            if(t>=iterations/3)avg[i]+=theta[i];
        }
        n+=t>=iterations/3;
        log<<t<<','<<numberSeed<<','<<w<<','<<l<<','<<d<<','<<reliable<<','<<parameters(left)<<','<<parameters(right)<<','<<parameters(theta)<<endl;
        if((t+1)%20==0||t==iterations-1||!t){
            auto now=chrono::steady_clock::now();
            cout<<"iterations "<<t+1<<" seconds "<<int(chrono::duration<double>(now-start).count())<<" current "<<parameters(theta);
            if(n){
                State mean{};
                for(int i=0;i<Size;i++)mean[i]=avg[i]/n;
                cout<<" mean "<<parameters(mean);
            }
            cout<<endl;
        }
    }
}
