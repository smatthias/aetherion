#pragma once
#include "engine/core/core.hpp"
#include <string>
#include <vector>
namespace aetherion::terratec {
// Explicit neutral geometry exchange contract, not Terratec's native file format.
struct Geometry {std::string source,revision;std::vector<Vec3d> vertices;std::vector<uint32_t> indices;};
inline bool valid(const Geometry& g){if(g.source.empty()||g.revision.empty()||g.vertices.empty()||g.vertices.size()>1000000||g.indices.empty()||g.indices.size()>3000000||g.indices.size()%3)return false;for(const auto& p:g.vertices)if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return false;for(size_t i=0;i<g.indices.size();i+=3){auto a=g.indices[i],b=g.indices[i+1],c=g.indices[i+2];if(a>=g.vertices.size()||b>=g.vertices.size()||c>=g.vertices.size()||a==b||b==c||a==c)return false;auto area=(g.vertices[b]-g.vertices[a]).cross(g.vertices[c]-g.vertices[a]).length();if(!std::isfinite(area)||area<=0)return false;}return true;}
class IGeometryExchange {public:virtual ~IGeometryExchange()=default;virtual Result<Geometry> fetch(std::string_view)=0;};
inline Result<Geometry> import(IGeometryExchange& provider,std::string_view id){if(id.empty()||id.size()>256)return Error::invalid_argument;auto g=provider.fetch(id);if(!g)return g.error();if(!valid(g.value()))return Error::invalid_argument;return g.value();}
}
