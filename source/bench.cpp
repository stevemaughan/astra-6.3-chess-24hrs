#include "search.h"
#include <iomanip>
const char* positions[]={
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
    "r3r1k1/1pp2ppp/p1n2n2/3q4/3P2b1/2PB1N2/P4PPP/R1BQ1RK1 w - - 1 14",
    "r1bq1rk1/pp2ppbp/2np1np1/2p5/2P1P3/2NP1N2/PP3PPP/R1BQKB1R w KQ - 1 8",
    "r1bqk2r/pp3ppp/2n1pn2/2bp4/2P5/2N2NP1/PP2PPBP/R1BQ1RK1 b kq - 0 8",
    "3r1rk1/1p3pp1/p3b2p/2q1P3/2P1n3/1PN3P1/P2Q1PBP/2R2RK1 w - - 1 19",
    "1r4k1/6p1/2p1pp1p/pp3P2/2P1P3/P2K4/1P4PP/3R4 b - - 1 30",
    "4k3/5p2/3p1p1p/2pPpPpP/2P1P1P1/8/5K2/8 w - - 3 44",
    "8/1p6/p2p2p1/2p1kp2/2P4P/1P1PK1P1/P7/8 w - - 0 36",
    "1r4k1/p1p2ppp/3p1n2/4p3/2P1P3/P2P1N2/1P3PPP/2R3K1 w - - 0 20",
    "2r1r1k1/pp3ppp/2n1b3/3p4/2PP4/P1R1BN2/1P3PPP/4R1K1 b - - 1 23",
    "r2q1rk1/1p1nbppp/p1ppbn2/4p3/4P3/2NP1N2/PPP1BPPP/R1BQ1RK1 w - - 3 9"
};
int main(int argc,char** argv){
    initBoard();initEval();initSearch();tt.resize(64);
    int depth=argc>1?atoi(argv[1]):14,n=0;
    U total=0;
    auto start=Clock::now();
    auto& e=engine;
    for(const auto& fen:positions){
        Board b;if(!b.fen(fen)){cerr<<fen<<endl;return 2;}
        e.nodes=0;e.sel=0;
        tt.epoch=(tt.epoch+8)&248;
        int v=0;
        for(e.iteration=1;e.iteration<=depth;e.iteration++)
            v=e.search(b,e.iteration,0,-INF,INF,false);
        cout<<++n<<" "<<e.nodes<<" "<<v<<" "<<notation(e.ss->pv[0])<<endl;
        total+=e.nodes;
    }
    double time=chrono::duration<double>(Clock::now()-start).count();
    cout<<"nodes "<<total<<" seconds "<<fixed<<setprecision(3)<<time<<" NPS "<<int(total/time)<<endl;
}
