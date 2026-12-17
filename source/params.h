#pragma once
#include "board.h"
namespace param {
// Base search parameters and single-step perturbations for self-play.
enum Key {
    Rfp,Improve,ProbCut,QuietLimit,FutMargin,FutDepth,SeeCapture,SeeQuiet,
    ReductionBase,ReductionSlope,CutReduction,PVReduction,HistoryWeight,NoisyReduction,
    QMargin,Window,EvalScale,CorrectionWeight,Size
};
constexpr array<int,Size> baseline={72,64,190,100,110,105,18,62,750,481,1150,900,91,1500,130,23,1000,1000};
constexpr array<int,Size> steps={10,20,34,21,32,20,5,14,190,63,245,230,19,305,32,5,110,275};
#ifdef TUNING
inline array<int,Size> v=baseline;
bool configure(const string& value){
    auto trial=baseline;
    istringstream in(value);
    for(int i=0;i<Size;i++){
        if(i&&in.get()!=',')return false;
        if(!(in>>trial[i])||trial[i]<1||trial[i]>5000)return false;
    }
    v=trial;
    return true;
}
#else
inline constexpr array<int,Size> v={71,50,183,125,101,73,19,72,807,449,1115,794,92,1623,169,17,788,1216};
#endif
}
