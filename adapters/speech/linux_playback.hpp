#pragma once
// Linux-only optional viewer integration. Trusted local executable, no shell.
#include "adapters/speech/wav.hpp"
#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <spawn.h>
#include <sys/wait.h>
#include <signal.h>
#include <thread>
#include <unistd.h>
#include <cstdlib>
extern char** environ;
namespace aetherion::speech {
inline Result<Audio> local_synthesize(std::string executable,std::string text){
    if(executable.empty()||text.empty()||text.size()>512||text.find('\0')!=std::string::npos)return Error::invalid_argument;
    char path[]="/tmp/aetherion-speech-XXXXXX";if(!mkdtemp(path))return Error::invalid_state;
    struct Temp{std::filesystem::path path;~Temp(){std::error_code ec;std::filesystem::remove_all(path,ec);}} temp{path};
    auto input=(temp.path/"text.txt").string(),output=(temp.path/"speech.wav").string();
    {std::ofstream f(input,std::ios::binary);f.write(text.data(),static_cast<std::streamsize>(text.size()));if(!f)return Error::invalid_state;}
    std::array<std::string,9> args{executable,"-v","en","-s","160","-f",input,"-w",output};std::array<char*,10> argv{};for(size_t i=0;i<args.size();++i)argv[i]=args[i].data();
    pid_t pid{};if(posix_spawnp(&pid,executable.c_str(),nullptr,nullptr,argv.data(),environ)!=0)return Error::not_found;
    auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);int status{};
    while(true){auto result=waitpid(pid,&status,WNOHANG);if(result==pid)break;if(result<0&&errno!=EINTR)return Error::invalid_state;if(std::chrono::steady_clock::now()>=deadline){(void)kill(pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}return Error::invalid_state;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}
    if(!WIFEXITED(status)||WEXITSTATUS(status)!=0)return Error::invalid_state;
    std::ifstream in(output,std::ios::binary);if(!in)return Error::invalid_state;std::string bytes(3*1024*1024+1,'\0');in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));bytes.resize(static_cast<size_t>(in.gcount()));return read_wav(bytes);
}
// SDL2 public SDL_AudioSpec layout. Runtime-loaded, no SDL header dependency.
struct AudioSpec {int freq{};uint16_t format{};uint8_t channels{},silence{};uint16_t samples{},padding{};uint32_t size{};void(*callback)(void*,uint8_t*,int){};void* userdata{};};
struct AudioApi {int(*init)(uint32_t);uint32_t(*open)(const char*,int,const AudioSpec*,AudioSpec*,int);void(*close)(uint32_t);void(*pause)(uint32_t,int);int(*queue)(uint32_t,const void*,uint32_t);void(*clear)(uint32_t);uint32_t(*queued)(uint32_t);};
class Playback {
    AudioApi api_;uint32_t device_{};bool test_{};std::string executable_;std::future<Result<Audio>> job_;bool discard_{};
public:
    Playback(AudioApi api,std::string executable,bool test):api_(api),test_(test),executable_(std::move(executable)){if(api_.init(0x10)!=0)throw std::runtime_error("SDL audio init");}
    Playback(const Playback&)=delete;Playback& operator=(const Playback&)=delete;
    ~Playback(){interrupt();if(device_)api_.close(device_);}
    void interrupt(){discard_=true;if(device_)api_.clear(device_);}
    bool request(std::string text){interrupt();if(job_.valid())return false;discard_=false;job_=std::async(std::launch::async,local_synthesize,executable_,std::move(text));return true;}
    uint32_t queued()const{return device_?api_.queued(device_):0;}
    bool pending()const{return job_.valid();}
    Result<size_t> poll(){if(!job_.valid()||job_.wait_for(std::chrono::milliseconds(0))!=std::future_status::ready)return size_t{0};auto audio=job_.get();if(discard_)return size_t{0};if(!audio)return audio.error();
        if(device_){api_.close(device_);device_=0;}AudioSpec spec;spec.freq=static_cast<int>(audio.value().sample_rate);spec.format=std::endian::native==std::endian::little?0x8010:0x9010;spec.channels=1;spec.samples=1024;
        device_=api_.open(nullptr,0,&spec,nullptr,0);if(!device_)return Error::unsupported;auto bytes=static_cast<uint32_t>(audio.value().mono.size()*sizeof(int16_t));if(api_.queue(device_,audio.value().mono.data(),bytes)!=0||api_.queued(device_)!=bytes)return Error::invalid_state;if(!test_)api_.pause(device_,0);return static_cast<size_t>(bytes);
    }
};
}
