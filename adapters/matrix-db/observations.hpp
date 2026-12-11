#pragma once
#include "engine/core/core.hpp"
#include <string>
#include <vector>
namespace aetherion::matrixdb {
// Transport-neutral observation boundary; no Matrix DB server or protocol assumed.
struct Observation {uint64_t world{},tick{};Vec3d point;std::string quantity,unit,source;double value{};};
inline bool valid(const Observation& o){return o.world&&std::isfinite(o.point.x)&&std::isfinite(o.point.y)&&std::isfinite(o.point.z)&&std::isfinite(o.value)&&!o.quantity.empty()&&!o.unit.empty()&&!o.source.empty()&&o.quantity.size()<=128&&o.unit.size()<=128&&o.source.size()<=256;}
class IObservationSink {public:virtual ~IObservationSink()=default;virtual Status append(const std::vector<Observation>&)=0;};
inline Status publish(IObservationSink& sink,const std::vector<Observation>& batch){if(batch.empty()||batch.size()>4096)return Error::invalid_argument;for(const auto& o:batch)if(!valid(o)||o.world!=batch.front().world)return Error::invalid_argument;return sink.append(batch);}
}
