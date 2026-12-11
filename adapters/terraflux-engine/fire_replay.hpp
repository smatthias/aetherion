#pragma once
#include "plugins/environment/coupling.hpp"
#include <iterator>
#include <set>
namespace aetherion::environment {
// Normalized external batch-runner frames. Coordinates are converted by the
// caller to row-major indices. This is a replay adapter, not a spread solver.
struct BurnFrame {std::vector<size_t> active,burned;};
class FireReplay {
    unsigned nx_{},ny_{};
    size_t ignition_{};
    std::vector<BurnFrame> frames_;
    static bool ordered(const std::vector<size_t>& indices,size_t count){
        return std::all_of(indices.begin(),indices.end(),[count](auto i){return i<count;})&&std::adjacent_find(indices.begin(),indices.end(),std::greater_equal<size_t>{})==indices.end();
    }
public:
    static Result<FireReplay> create(unsigned nx,unsigned ny,size_t ignition,std::vector<BurnFrame> frames){
        if(!nx||!ny||nx>512||ny>512||frames.empty()||frames.size()>720)return Error::invalid_argument;
        const auto count=static_cast<size_t>(nx)*ny;
        if(ignition>=count)return Error::invalid_argument;
        std::vector<size_t> prior;size_t entries=0;
        for(size_t i=0;i<frames.size();++i){
            const auto& f=frames[i];
            if(f.active.size()>count||f.burned.size()>count||!ordered(f.active,count)||!ordered(f.burned,count))return Error::invalid_argument;
            entries+=f.active.size()+f.burned.size();if(entries>2000000)return Error::exhausted;
            if(i==0){if(!std::binary_search(f.burned.begin(),f.burned.end(),ignition))return Error::invalid_argument;prior={ignition};}
            if(!std::includes(f.burned.begin(),f.burned.end(),prior.begin(),prior.end()))return Error::invalid_argument;
            std::vector<size_t> added;std::set_difference(f.burned.begin(),f.burned.end(),prior.begin(),prior.end(),std::back_inserter(added));
            if(added!=f.active||(f.active.empty()&&i+1<frames.size()))return Error::invalid_argument;
            prior=f.burned;
        }
        FireReplay replay;replay.nx_=nx;replay.ny_=ny;replay.ignition_=ignition;replay.frames_=std::move(frames);return replay;
    }
    size_t size()const{return frames_.size();}
    unsigned nx()const{return nx_;}
    unsigned ny()const{return ny_;}
    // Coarse fuel bookkeeping: a newly burned cell consumes its remaining
    // fuel completely. This is explicitly NOT upstream kg/m² prediction.
    // The explicit cursor advances only after successful publication. Field
    // contents must also agree with the previously committed frame.
    Status apply(Field& field,size_t& cursor)const{
        const auto frame=cursor;
        if(!valid(field)||field.nx!=nx_||field.ny!=ny_||frame>=frames_.size())return Error::invalid_argument;
        const auto& f=frames_[frame];const std::vector<size_t> empty;const auto& prior=frame?frames_[frame-1].burned:empty;
        auto next=field;
        for(size_t i=0;i<field.cells.size();++i){
            const auto& old=field.cells[i];const bool was=std::binary_search(prior.begin(),prior.end(),i);const bool now=std::binary_search(f.burned.begin(),f.burned.end(),i);
            if(was?(old.burned_kg_m2<=0||old.fuel_kg_m2!=0):old.burned_kg_m2!=0)return Error::invalid_state;
            if(now&&!was){if(old.fuel_kg_m2<=0)return Error::invalid_argument;next.cells[i].burned_kg_m2=old.fuel_kg_m2;next.cells[i].fuel_kg_m2=0;}
        }
        if(!valid(next))return Error::invalid_argument;
        field=std::move(next);++cursor;return ok();
    }
    size_t ignition()const{return ignition_;}
};
}
