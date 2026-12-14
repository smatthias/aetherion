#include "engine/assets/mesh_factory.hpp"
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
    static Point screen(Projected p){return {static_cast<float>(466+150*p.x),static_cast<float>(270-150*p.y)};}
    Point point(Vec3d v,PreviewCamera c){auto p=project(v,c);if(!p)throw std::runtime_error("preview camera");return screen(p.value());}
    void draw(const assets::Mesh& mesh,PreviewCamera c,size_t selected,bool wire){
        ink({22,29,39,255});if(s.clear(r))throw std::runtime_error("SDL clear");
        for(int i=-5;i<=5;++i){double v=static_cast<double>(i)*.25;Color color=i==0?Color{105,133,145,255}:Color{45,62,75,255};
            edge(point({v,-1.25,-.55},c),point({v,1.25,-.55},c),color);
            edge(point({-1.25,v,-.55},c),point({1.25,v,-.55},c),color);
        }
        struct Tri {std::array<Vertex,3> verts;double depth;};
        std::vector<Tri> faces;faces.reserve(mesh.indices.size()/3);
        for(size_t i=0;i<mesh.indices.size();i+=3){
            Tri t{};const auto& a=mesh.vertices[mesh.indices[i]];
            const auto shade=std::clamp(.55+.35*a.normal.dot(Vec3d{.36,-.48,.8}),.2,1.);
            Color color{static_cast<B>(75*shade),static_cast<B>(184*shade),static_cast<B>(215*shade),255};
            for(size_t j=0;j<3;++j){auto p=project(mesh.vertices[mesh.indices[i+j]].position,c);if(!p)throw std::runtime_error("preview projection");t.depth+=p.value().depth;t.verts[j]={screen(p.value()),wire?Color{24,44,55,255}:color,{0,0}};}
            faces.push_back(t);
        }
        std::stable_sort(faces.begin(),faces.end(),[](const auto& a,const auto& b){return a.depth<b.depth;});
        for(const auto& t:faces){
            if(s.geometry(r,nullptr,t.verts.data(),3,nullptr,0))throw std::runtime_error("SDL geometry");
            if(wire)for(size_t j=0;j<3;++j)edge(t.verts[j].position,t.verts[(j+1)%3].position,{93,193,215,255});
        }
        const Color fg{219,233,241,255},muted{140,169,186,255};
        fill({0,0,800,40},{32,44,56,255});text("AETHERION / MESH FACTORY",14,12,fg,2);
        fill({0,40,148,460},{29,40,52,255});text("PRIMITIVES",12,58,muted);
        for(size_t i=0;i<names.size();++i){int y=84+static_cast<int>(i)*36;fill({8,y,132,30},i==selected?Color{34,92,102,255}:Color{38,53,67,255});text(names[i],18,y+11,fg);}
        fill({148,40,652,28},{32,44,56,255});text(wire?"ORTHOGRAPHIC / WIREFRAME":"ORTHOGRAPHIC / SOLID",160,50,muted);
        fill({148,462,652,38},{32,44,56,255});text("VERTICES "+std::to_string(mesh.vertices.size())+"  TRIANGLES "+std::to_string(mesh.indices.size()/3),160,478,fg);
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
        bool capture=wire_capture||(argc==4&&std::string_view(argv[1])=="--capture");
        if(!capture&&argc!=1){std::cerr<<"usage: aetherion_mesh_studio [--capture|--capture-wire shape output.ppm]\n";return 2;}
        size_t selected=0;if(capture){auto p=parse(argv[2]);if(!p)return 2;selected=static_cast<size_t>(p.value());}
        auto catalogue_result=catalogue();if(!catalogue_result)return 1;const auto& assets_db=catalogue_result.value();
        auto select=[&](){auto p=assets_db.instantiate({std::string(names[selected]),{},0,1},{});if(!p)throw std::runtime_error("catalogue asset");return p.value().front().mesh;};
        auto mesh=select();View view;view.open(capture);PreviewCamera camera;bool wire=false;
        if(capture){view.draw(mesh,camera,selected,wire_capture);view.capture(argv[3]);return 0;}
        bool running=true,last_tab=false,last_f=false;
        while(running){
            alignas(8) std::array<unsigned char,64> event{};
            while(view.s.poll(event.data())){U type{};std::memcpy(&type,event.data(),sizeof(type));if(type==0x100u)running=false;}
            int count=0;const auto* keys=view.s.keys(&count);if(!keys||count<83)throw std::runtime_error("SDL keyboard");
            if(keys[41])running=false;
            bool tab=keys[43]!=0,f=keys[9]!=0;
            if(tab&&!last_tab){selected=(selected+1)%names.size();mesh=select();camera=PreviewCamera{};}
            if(f&&!last_f)wire=!wire;
            last_tab=tab;last_f=f;
            camera.yaw+=.025*(static_cast<int>(keys[79])-static_cast<int>(keys[80]));
            camera.pitch=std::clamp(camera.pitch+.025*(static_cast<int>(keys[82])-static_cast<int>(keys[81])),-1.45,1.45);
            camera.pan_x+=.015*(static_cast<int>(keys[7])-static_cast<int>(keys[4]));camera.pan_y+=.015*(static_cast<int>(keys[26])-static_cast<int>(keys[22]));
            camera.pan_x=std::clamp(camera.pan_x,-2.,2.);camera.pan_y=std::clamp(camera.pan_y,-2.,2.);
            camera.zoom=std::clamp(camera.zoom+.02*(static_cast<int>(keys[8])-static_cast<int>(keys[20])),.2,5.);
            view.draw(mesh,camera,selected,wire);view.s.present(view.r);view.s.delay(16);
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
