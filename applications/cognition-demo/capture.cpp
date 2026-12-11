#include "adapters/speech/linux_capture.hpp"
#include <dlfcn.h>
#include <iostream>
namespace {
struct Sdl {
    void* lib=dlopen("libSDL2-2.0.so.0",RTLD_NOW|RTLD_LOCAL);
    template<class T>T get(const char* name){auto p=lib?dlsym(lib,name):nullptr;if(!p)throw std::runtime_error("SDL capture symbol missing");return reinterpret_cast<T>(p);}
    ~Sdl(){if(lib)dlclose(lib);}
};
}
int main(int argc,char** argv){using namespace aetherion;using namespace speech;try{
    if(argc==3&&(std::string_view(argv[1])=="capture"||std::string_view(argv[1])=="capture-partial")){
        const bool partial=std::string_view(argv[1])=="capture-partial";
        Sdl s;CaptureApi api{s.get<decltype(CaptureApi::init)>("SDL_InitSubSystem"),s.get<decltype(CaptureApi::quit)>("SDL_QuitSubSystem"),s.get<decltype(CaptureApi::open)>("SDL_OpenAudioDevice"),s.get<decltype(CaptureApi::close)>("SDL_CloseAudioDevice"),s.get<decltype(CaptureApi::pause)>("SDL_PauseAudioDevice"),s.get<decltype(CaptureApi::clear)>("SDL_ClearQueuedAudio"),s.get<decltype(CaptureApi::queued)>("SDL_GetQueuedAudioSize"),s.get<decltype(CaptureApi::dequeue)>("SDL_DequeueAudio")};
        Microphone mic(api);if(!mic.begin(1))return 1;auto started=std::chrono::steady_clock::now();auto deadline=started+std::chrono::seconds(3);bool complete=false;
        while(std::chrono::steady_clock::now()<deadline){auto p=mic.pump();if(!p)return 1;if(p.value()||(partial&&std::chrono::steady_clock::now()-started>=std::chrono::milliseconds(400))){complete=true;break;}std::this_thread::sleep_for(std::chrono::milliseconds(5));}
        if(!complete)return 1;
        auto audio=partial?mic.finish_partial():mic.finish();if(!audio||(partial?(audio.value().mono.size()<1600||audio.value().mono.size()>=16000):audio.value().mono.size()!=16000))return 1;auto wav=write_wav(audio.value());if(!wav)return 1;
        std::ofstream out(argv[2],std::ios::binary);out.write(wav.value().data(),static_cast<std::streamsize>(wav.value().size()));std::cout<<"capture_samples="<<audio.value().mono.size()<<'\n';return out?0:1;
    }
    if(argc==5&&std::string_view(argv[1])=="recognize"){
        std::ifstream in(argv[2],std::ios::binary);if(!in)return 1;std::string raw(3*1024*1024+1,'\0');in.read(raw.data(),static_cast<std::streamsize>(raw.size()));raw.resize(static_cast<size_t>(in.gcount()));auto audio=read_wav(raw);if(!audio)return 1;
        RecognitionWorker worker(std::make_shared<LocalRecognizer>(argv[3],argv[4]));if(!worker.submit(1,audio.value(),0,25000))return 1;auto start=std::chrono::steady_clock::now();
        for(;;){auto now=static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count());auto result=worker.poll(1,now);if(!result||now>=25000)return 1;if(result.value()){std::cout<<"transcript="<<*result.value()<<'\n';return 0;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}
    }
    return 2;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
