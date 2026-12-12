#pragma once
#include "engine/core/core.hpp"
#include <algorithm>
#include <array>
#include <limits>
namespace aetherion::runtime {
enum class Lane:unsigned {render,physics,cognition};
struct LaneUsage {uint64_t used{},deferred{},mandatory_overflow{};};
struct BudgetLimits {uint64_t render{24000},physics{64},cognition{8};};
inline bool valid_limits(BudgetLimits b){return b.render>=24&&b.render<=1000000&&b.physics>=1&&b.physics<=100000&&b.cognition>=1&&b.cognition<=10000;}
class WorkBudget {
    BudgetLimits limits_;
    std::array<LaneUsage,3> usage_{};
public:
    explicit WorkBudget(BudgetLimits limits):limits_(limits){}
    uint64_t limit(Lane lane)const{return lane==Lane::render?limits_.render:lane==Lane::physics?limits_.physics:limits_.cognition;}
    LaneUsage usage(Lane lane)const{return usage_.at(static_cast<size_t>(lane));}
    bool reserve(Lane lane,uint64_t units,bool mandatory=false){
        if(!valid_limits(limits_)||!units||static_cast<unsigned>(lane)>2)return false;
        auto& u=usage_[static_cast<size_t>(lane)];auto cap=limit(lane);
        if(units>std::numeric_limits<uint64_t>::max()-u.used)return false;
        auto available=u.used<cap?cap-u.used:0;
        if(units>available&&!mandatory){if(u.deferred<=std::numeric_limits<uint64_t>::max()-units)u.deferred+=units;return false;}
        if(units>available)u.mandatory_overflow+=units-available;
        u.used+=units;return true;
    }
};
// Adjust lanes independently, using deterministic workload telemetry, not wall-clock time.
// Callers choose a cadence; hard safety work is never dropped to meet a soft budget.
inline uint64_t adapt_limit(uint64_t current,LaneUsage pressure,uint64_t low,uint64_t high){
    if(!low||low>high)return current;
    current=std::clamp(current,low,high);
    if(pressure.deferred||pressure.mandatory_overflow)return std::min(high,current+std::max(uint64_t{1},current/8));
    if(pressure.used<current/2)return std::max(low,current-std::max(uint64_t{1},current/16));
    return current;
}
}
