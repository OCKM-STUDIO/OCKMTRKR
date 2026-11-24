#pragma once
#include <algorithm>
#include <cmath>
namespace tracker {
inline bool continuousEffect(int effect){return effect==Pan||effect==LowPass||effect==HighPass||effect==DelaySend||effect==Timbre||effect==Colour;}
inline int rampValue(int from,int to,int position,int count){
    return count<=1?from:int(std::lround(from+(to-from)*double(position)/(count-1)));
}
}
