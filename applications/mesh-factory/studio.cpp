#include "engine/assets/asset_package.hpp"
#include "rendering/opengl/dialogue_overlay.hpp"
#include <dlfcn.h>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace {
using namespace aetherion;
using namespace assets::factory;
using U=uint32_t;using B=uint8_t;
struct Library {
    void* handle=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);
    ~Library(){if(handle)dlclose(handle);}
    template<class T>T get(const char* name){if(!handle)throw std::runtime_error("SDL2 missing");auto p=dlsym(handle,name);if(!p)throw std::runtime_error(name);return reinterpret_cast<T>(p);}
};
struct Point {float x,y;};
struct Color {B r,g,b,a;};
struct Vertex {Point position;Color color;Point tex;};
struct Rect {int x,y,w,h;};
struct Sdl {
    Library lib;
    int(*init)(U)=lib.get<int(*)(U)>("SDL_Init");void(*quit)()=lib.get<void(*)()>("SDL_Quit");
    void*(*window)(const char*,int,int,int,int,U)=lib.get<void*(*)(const char*,int,int,int,int,U)>("SDL_CreateWindow");
    void(*destroy_window)(void*)=lib.get<void(*)(void*)>("SDL_DestroyWindow");
    void*(*renderer)(void*,int,U)=lib.get<void*(*)(void*,int,U)>("SDL_CreateRenderer");
    void(*destroy_renderer)(void*)=lib.get<void(*)(void*)>("SDL_DestroyRenderer");
    int(*color)(void*,B,B,B,B)=lib.get<int(*)(void*,B,B,B,B)>("SDL_SetRenderDrawColor");
    int(*clear)(void*)=lib.get<int(*)(void*)>("SDL_RenderClear");
    int(*line)(void*,int,int,int,int)=lib.get<int(*)(void*,int,int,int,int)>("SDL_RenderDrawLine");
    int(*rect)(void*,const Rect*)=lib.get<int(*)(void*,const Rect*)>("SDL_RenderFillRect");
    int(*clip)(void*,const Rect*)=lib.get<int(*)(void*,const Rect*)>("SDL_RenderSetClipRect");
    int(*geometry)(void*,void*,const Vertex*,int,const int*,int)=lib.get<int(*)(void*,void*,const Vertex*,int,const int*,int)>("SDL_RenderGeometry");
    void(*present)(void*)=lib.get<void(*)(void*)>("SDL_RenderPresent");
    int(*read)(void*,const Rect*,U,void*,int)=lib.get<int(*)(void*,const Rect*,U,void*,int)>("SDL_RenderReadPixels");
    int(*poll)(void*)=lib.get<int(*)(void*)>("SDL_PollEvent");
    const B*(*keys)(int*)=lib.get<const B*(*)(int*)>("SDL_GetKeyboardState");
    void(*delay)(U)=lib.get<void(*)(U)>("SDL_Delay");
};
struct View {
    Sdl s;void* w{};void* r{};bool initialized{};
    ~View(){if(r)s.destroy_renderer(r);if(w)s.destroy_window(w);if(initialized)s.quit();}
    void open(bool hidden){
        if(s.init(0x20))throw std::runtime_error("SDL init failed");
        initialized=true;w=s.window("Aetherion Mesh Factory",100,100,800,540,hidden?8U:4U);
        if(!w)throw std::runtime_error("SDL window failed");
        r=s.renderer(w,-1,1U);if(!r)throw std::runtime_error("SDL software renderer failed");
    }
    void ink(Color c){if(s.color(r,c.r,c.g,c.b,c.a))throw std::runtime_error("SDL color");}
    void fill(Rect a,Color c){ink(c);if(s.rect(r,&a))throw std::runtime_error("SDL rect");}
    void edge(Point a,Point b,Color c){ink(c);if(s.line(r,static_cast<int>(a.x),static_cast<int>(a.y),static_cast<int>(b.x),static_cast<int>(b.y)))throw std::runtime_error("SDL line");}
    void text(std::string_view str,int x,int y,Color c,int scale=1){
        ink(c);for(char ch:str){auto bits=gl::glyph(ch);for(int row=0;row<7;++row)for(int col=0;col<5;++col)if(bits[static_cast<size_t>(row)]&(1u<<(4-col))){Rect a{x+col*scale,y+row*scale,scale,scale};if(s.rect(r,&a))throw std::runtime_error("SDL text");}x+=6*scale;}
    }
    static Point screen(Projected p,Rect area){const double scale=static_cast<double>(std::min(area.w,area.h))*.37;return {static_cast<float>(area.x+area.w*.5+scale*p.x),static_cast<float>(area.y+area.h*.5-scale*p.y)};}
    Point point(Vec3d v,PreviewCamera c,Rect area){auto p=project(v,c);if(!p)throw std::runtime_error("preview camera");return screen(p.value(),area);}
    void viewport(const assets::Mesh& mesh,PreviewCamera c,Rect area,bool wire,const PreviewMaterial& material,double ground){
        if(s.clip(r,&area))throw std::runtime_error("SDL clip");
        for(int i=-5;i<=5;++i){double v=static_cast<double>(i)*.25;Color color=i==0?Color{105,133,145,255}:Color{45,62,75,255};
            edge(point({v,-1.25,ground},c,area),point({v,1.25,ground},c,area),color);
            edge(point({-1.25,v,ground},c,area),point({1.25,v,ground},c,area),color);
        }
        struct Tri {std::array<Vertex,3> verts;double depth;};
        std::vector<Tri> faces;faces.reserve(mesh.indices.size()/3);
        for(size_t i=0;i<mesh.indices.size();i+=3){
            Tri t{};const auto& a=mesh.vertices[mesh.indices[i]];
            const auto shade=std::clamp(.65+.30*a.normal.dot(Vec3d{.36,-.48,.8}),.25,1.);
            Color color{static_cast<B>(material.rgb[0]*shade),static_cast<B>(material.rgb[1]*shade),static_cast<B>(material.rgb[2]*shade),255};
            for(size_t j=0;j<3;++j){auto p=project(mesh.vertices[mesh.indices[i+j]].position,c);if(!p)throw std::runtime_error("preview projection");t.depth+=p.value().depth;t.verts[j]={screen(p.value(),area),wire?Color{24,44,55,255}:color,{0,0}};}
            faces.push_back(t);
        }
        std::stable_sort(faces.begin(),faces.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
        for(const auto& t:faces){
            if(s.geometry(r,nullptr,t.verts.data(),3,nullptr,0))throw std::runtime_error("SDL geometry");
            if(wire)for(size_t j=0;j<3;++j)edge(t.verts[j].position,t.verts[(j+1)%3].position,{93,193,215,255});
        }
        if(s.clip(r,nullptr))throw std::runtime_error("SDL unclip");
    }
    void draw(const EditSession& edit,PreviewCamera c,size_t selected,bool wire,bool compare,size_t level){
        ink({22,29,39,255});if(s.clear(r))throw std::runtime_error("SDL clear");
        const Color fg{219,233,241,255},muted{140,169,186,255};
        const auto& levels=edit.levels();const auto& material=materials[edit.material()];
        if(compare&&levels.size()>1){
            for(size_t i=0;i<levels.size();++i){
                const int width=652/static_cast<int>(levels.size()),x=148+static_cast<int>(i)*width;
                viewport(levels[i].part.mesh,c,{x,92,width-2,348},wire,material,levels.front().info.bounds.min.z-.05);
                text("LOD "+std::to_string(i)+" / "+std::to_string(levels[i].info.triangles)+" TRIS",x+8,78,fg);
            }
        }else{
            viewport(levels.at(level).part.mesh,c,{148,68,652,394},wire,material,levels.front().info.bounds.min.z-.05);
        }
        const auto& info=levels.at(level).info;
        fill({0,0,800,40},{32,44,56,255});text("AETHERION / MESH FACTORY",14,12,fg,2);
        fill({0,40,148,460},{29,40,52,255});text("PRIMITIVES",12,58,muted);
        for(size_t i=0;i<names.size();++i){int y=78+static_cast<int>(i)*27;fill({8,y,132,22},i==selected?Color{34,92,102,255}:Color{38,53,67,255});text(names[i],18,y+7,fg);}
        text("PARAMETERS",12,253,muted);
        text("SIZE "+std::to_string(static_cast<int>(std::round(edit.parameters().size*100)))+" CM",12,273,fg);
        text("SEGMENTS "+std::to_string(edit.parameters().segments),12,290,fg);
        text("MATERIAL",12,315,muted);
        fill({12,334,16,12},{material.rgb[0],material.rgb[1],material.rgb[2],255});text(material.name,34,336,fg);
        text("LOD "+std::to_string(level)+" OF "+std::to_string(levels.size()-1),12,365,fg);
        text("I/K SIZE",12,399,muted);text("U/J SEGMENTS",12,415,muted);
        text("M MATERIAL",12,431,muted);text("L COMPARE / N LOD",12,447,muted);
        text("R RESET",12,463,muted);
        fill({148,40,652,28},{32,44,56,255});text(compare?"LOD COMPARISON":wire?"ORTHOGRAPHIC / WIREFRAME":"ORTHOGRAPHIC / SOLID",160,50,muted);
        fill({148,462,652,38},{32,44,56,255});text("VERTICES "+std::to_string(info.vertices)+"  TRIANGLES "+std::to_string(info.triangles)+"  BYTES "+std::to_string(info.payload_bytes),160,478,fg);
        fill({0,500,800,40},{25,35,47,255});text("TAB SHAPE  ARROWS ORBIT  WASD PAN  Q/E ZOOM  F WIREFRAME  ESC EXIT",12,516,fg);
    }
    void capture(const char* path){
        std::vector<B> pixels(800u*540u*3u);
        if(s.read(r,nullptr,0x17101803u,pixels.data(),800*3))throw std::runtime_error("SDL framebuffer read");
        size_t colored=0;
        // Count only the central viewport and mesh hues, not the catalogue, labels or grid.
        for(size_t y=100;y<440;++y)for(size_t x=280;x<650;++x){const size_t i=(y*800+x)*3;if(pixels[i+1]>pixels[i]+45&&pixels[i+2]>pixels[i]+55)++colored;}
        if(colored<100)throw std::runtime_error("mesh preview contains insufficient colored pixels");
        std::ofstream out(path,std::ios::binary);out<<"P6\n800 540\n255\n";out.write(reinterpret_cast<const char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));out.close();if(!out)throw std::runtime_error("capture write");
        std::cout<<"preview_pixels="<<colored<<" framebuffer=800x540\n";
    }
};
}
int main(int argc,char** argv){
    try{
        bool wire_capture=argc==4&&std::string_view(argv[1])=="--capture-wire";
        bool compare_capture=argc==4&&std::string_view(argv[1])=="--capture-lod";
        bool capture=wire_capture||compare_capture||(argc==4&&std::string_view(argv[1])=="--capture");
        bool open_recipe=argc==3&&std::string_view(argv[1])=="--open";
        if(!capture&&!open_recipe&&argc!=1){std::cerr<<"usage: aetherion_mesh_studio [--open recipe.aeasset | --capture|--capture-wire|--capture-lod shape output.ppm]\n";return 2;}
        size_t selected=0;if(capture){auto p=parse(argv[2]);if(!p)return 2;selected=static_cast<size_t>(p.value());}
        EditSession edit;Parameters parameters;if(compare_capture)parameters.segments=32;
        size_t material=0,level=0;
        if(open_recipe){std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;auto asset=load_asset(in);if(!asset||!asset.value().recipe)return 2;const auto& recipe=*asset.value().recipe;selected=static_cast<size_t>(recipe.shape);parameters=recipe.parameters;material=recipe.material;
            if(parameters.size<.2||parameters.size>2.){std::cerr<<"recipe size outside studio editing range\n";return 2;}}
        auto regenerate=[&](){if(!edit.update(static_cast<Primitive>(selected),parameters,material))throw std::runtime_error("mesh edit");level=std::min(level,edit.levels().size()-1);};
        regenerate();View view;view.open(capture);PreviewCamera camera;bool wire=false,compare=false;
        if(capture){view.draw(edit,camera,selected,wire_capture||compare_capture,compare_capture,0);view.capture(argv[3]);return 0;}
        bool running=true;std::array<bool,83> previous{};
        while(running){
            alignas(8) std::array<unsigned char,64> event{};
            while(view.s.poll(event.data())){U type{};std::memcpy(&type,event.data(),sizeof(type));if(type==0x100u)running=false;}
            int count=0;const auto* keys=view.s.keys(&count);if(!keys||count<83)throw std::runtime_error("SDL keyboard");
            if(keys[41])running=false;
            auto pressed=[&](size_t k){return keys[k]!=0&&!previous[k];};
            bool dirty=false;
            if(pressed(43)){selected=(selected+1)%names.size();camera=PreviewCamera{};level=0;dirty=true;}
            if(pressed(9))wire=!wire;
            if(pressed(12)){parameters.size=std::min(2.,parameters.size+.1);dirty=true;}
            if(pressed(14)){parameters.size=std::max(.2,parameters.size-.1);dirty=true;}
            if(pressed(24)){parameters.segments=std::min(32u,parameters.segments+2);dirty=true;}
            if(pressed(13)){parameters.segments=std::max(6u,parameters.segments-2);dirty=true;}
            if(pressed(16)){material=(material+1)%materials.size();dirty=true;}
            if(pressed(15))compare=!compare;
            if(pressed(21)){parameters=Parameters{};material=0;level=0;camera=PreviewCamera{};dirty=true;}
            if(dirty)regenerate();
            if(pressed(17))level=(level+1)%edit.levels().size();
            for(size_t i=0;i<previous.size();++i)previous[i]=keys[i]!=0;
            camera.yaw+=.025*(static_cast<int>(keys[79])-static_cast<int>(keys[80]));
            camera.pitch=std::clamp(camera.pitch+.025*(static_cast<int>(keys[82])-static_cast<int>(keys[81])),-1.45,1.45);
            camera.pan_x+=.015*(static_cast<int>(keys[7])-static_cast<int>(keys[4]));camera.pan_y+=.015*(static_cast<int>(keys[26])-static_cast<int>(keys[22]));
            camera.pan_x=std::clamp(camera.pan_x,-2.,2.);camera.pan_y=std::clamp(camera.pan_y,-2.,2.);
            camera.zoom=std::clamp(camera.zoom+.02*(static_cast<int>(keys[8])-static_cast<int>(keys[20])),.2,5.);
            view.draw(edit,camera,selected,wire,compare,level);view.s.present(view.r);view.s.delay(16);
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
