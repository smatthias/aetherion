#pragma once
#include "rendering/opengl/dialogue_overlay.hpp"
#include "engine/world/source.hpp"
#include "engine/spatial/frames.hpp"
namespace aetherion::gl {
enum class ReviewInk {background,map,grid,terrain,player,worker,cohort,sleeping,active,text};
struct ReviewRect {PixelRect rect;ReviewInk ink;};
struct ReviewPoint {Vec3d position;ReviewInk ink;};
struct ReviewStats {uint64_t tick,population,projected,sleeping,bodies,debt,triangles,leaves;};
struct ReviewOverlay {PixelRect panel{};std::vector<ReviewRect> shapes;std::vector<PixelRect> ink;size_t points{};};
inline ReviewOverlay world_review_overlay(int width,int height,worldsource::Rect extent,const std::vector<worldsource::Rect>& tiles,const std::vector<ReviewPoint>& points,ReviewStats stats){
    ReviewOverlay o;if(width<560||height<300||width>16384||height>16384||!extent.valid()||tiles.size()>256||points.size()>2048)return o;
    int x=width-224,y=height-216;o.panel={x,y,212,204};o.shapes.push_back({o.panel,ReviewInk::background});
    constexpr int mw=192,mh=100;int mx=x+10,my=y+10;o.shapes.push_back({{mx,my,mw,mh},ReviewInk::map});
    auto map_x=[&](double v){return mx+static_cast<int>(std::clamp((v-extent.x0)/(extent.x1-extent.x0),0.,1.)*(mw-1));};
    auto map_y=[&](double v){return my+static_cast<int>(std::clamp((v-extent.y0)/(extent.y1-extent.y0),0.,1.)*(mh-1));};
    for(int i=1;i<4;++i){o.shapes.push_back({{mx+i*mw/4,my,1,mh},ReviewInk::grid});o.shapes.push_back({{mx,my+i*mh/4,mw,1},ReviewInk::grid});}
    for(const auto& t:tiles){if(!t.valid())continue;int a=map_x(t.x0),b=map_x(t.x1),c=map_y(t.y0),d=map_y(t.y1);o.shapes.push_back({{a,c,b-a+1,1},ReviewInk::terrain});o.shapes.push_back({{a,d,b-a+1,1},ReviewInk::terrain});o.shapes.push_back({{a,c,1,d-c+1},ReviewInk::terrain});o.shapes.push_back({{b,c,1,d-c+1},ReviewInk::terrain});}
    for(const auto& p:points){if(!spatial::finite(p.position)||!extent.contains(p.position.x,p.position.y))continue;int size=p.ink==ReviewInk::player?5:3;int a=std::clamp(map_x(p.position.x)-size/2,mx,mx+mw-size),b=std::clamp(map_y(p.position.y)-size/2,my,my+mh-size);o.shapes.push_back({{a,b,size,size},p.ink});++o.points;}
    auto text=[&](std::string label,int top,int scale){int col=0;for(char ch:label){if(col*6*scale+5*scale>192)break;auto bits=glyph(ch);for(int row=0;row<7;++row)for(int c=0;c<5;++c)if(bits[static_cast<size_t>(row)]&(1u<<(4-c)))o.ink.push_back({mx+col*6*scale+c*scale,top-row*scale,scale,scale});++col;}};
    text("WORLD REVIEW",y+190,2);
    text("TICK "+std::to_string(stats.tick)+"  TILES "+std::to_string(stats.leaves),y+168,1);
    text("POP "+std::to_string(stats.population)+"  ACTIVE "+std::to_string(stats.projected),y+154,1);
    text("SLEEP "+std::to_string(stats.sleeping)+" OF "+std::to_string(stats.bodies)+"  DEBT "+std::to_string(stats.debt),y+140,1);
    text("FRAME TRIANGLES "+std::to_string(stats.triangles),y+126,1);
    return o;
}
}
