#pragma once
#include "adapters/speech/linux_playback.hpp"
#include "adapters/speech/recognition.hpp"
#include <sstream>
namespace aetherion::speech {
struct CaptureApi {int(*init)(uint32_t);void(*quit)(uint32_t);uint32_t(*open)(const char*,int,const AudioSpec*,AudioSpec*,int);void(*close)(uint32_t);void(*pause)(uint32_t,int);void(*clear)(uint32_t);uint32_t(*queued)(uint32_t);uint32_t(*dequeue)(uint32_t,void*,uint32_t);};
// SDL capture is explicitly started by the caller; no background microphone access.
class Microphone {
    CaptureApi api_;uint32_t device_{};CaptureBuffer buffer_;size_t limit_{},received_{};bool initialized_{};
public:
    explicit Microphone(CaptureApi api):api_(api){}
    Microphone(const Microphone&)=delete;Microphone& operator=(const Microphone&)=delete;
    ~Microphone(){cancel();}
    Status begin(uint32_t seconds){
        if(device_||!seconds||seconds>30)return Error::invalid_argument;
        if(api_.init(0x10)!=0)return Error::unsupported;
        initialized_=true;
        AudioSpec spec;spec.freq=16000;spec.format=std::endian::native==std::endian::little?0x8010:0x9010;spec.channels=1;spec.samples=512;
        device_=api_.open(nullptr,1,&spec,nullptr,0);if(!device_){cancel();return Error::unsupported;}
        if(!buffer_.begin(16000,seconds)){cancel();return Error::invalid_state;}
        limit_=static_cast<size_t>(16000)*seconds;received_=0;api_.clear(device_);api_.pause(device_,0);return ok();
    }
    Result<bool> pump(){
        if(!device_)return Error::invalid_state;
        const auto queued=api_.queued(device_);if(queued>limit_*2+4096||queued%2){cancel();return Error::exhausted;}
        auto count=std::min({static_cast<size_t>(queued/2),limit_-received_,size_t{4096}});
        std::vector<int16_t> samples(count);if(count){auto bytes=api_.dequeue(device_,samples.data(),static_cast<uint32_t>(count*2));if(bytes%2||bytes>count*2){cancel();return Error::invalid_state;}samples.resize(bytes/2);if(!buffer_.append(samples)){cancel();return Error::invalid_state;}received_+=samples.size();}
        if(received_==limit_)api_.pause(device_,1);
        return received_==limit_;
    }
    Result<Audio> finish(){if(!device_||received_!=limit_)return Error::invalid_state;api_.pause(device_,1);api_.clear(device_);api_.close(device_);device_=0;api_.quit(0x10);initialized_=false;return buffer_.finish();}
    Result<Audio> finish_partial(){if(!device_||received_<1600){cancel();return Error::invalid_argument;}api_.pause(device_,1);api_.clear(device_);api_.close(device_);device_=0;api_.quit(0x10);initialized_=false;return buffer_.finish();}
    void cancel(){if(device_){api_.pause(device_,1);api_.clear(device_);api_.close(device_);device_=0;}if(initialized_){api_.quit(0x10);initialized_=false;}buffer_.cancel();}
};
// Optional FFmpeg/PocketSphinx adapter. Paths are explicit trusted local configuration,
// never model-supplied. Its supported path alphabet excludes FFmpeg filter metacharacters.
class LocalRecognizer final:public IRecognizer {
    std::string executable_,root_;
public:
    LocalRecognizer(std::string executable,std::string root):executable_(std::move(executable)),root_(std::move(root)){}
    Result<std::string> transcribe(const Audio& audio)override{
        if(executable_.empty()||executable_.find('\0')!=std::string::npos||root_.empty()||root_.size()>512||root_.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/_.-")!=std::string::npos)return Error::invalid_argument;
        auto wav=write_wav(audio);if(!wav)return wav.error();char path[]="/tmp/aetherion-asr-XXXXXX";if(!mkdtemp(path))return Error::invalid_state;
        struct Temp{std::filesystem::path path;~Temp(){std::error_code ec;std::filesystem::remove_all(path,ec);}} temp{path};
        auto input=(temp.path/"audio.wav").string(),output=(temp.path/"text.txt").string();
        {std::ofstream f(input,std::ios::binary);f.write(wav.value().data(),static_cast<std::streamsize>(wav.value().size()));if(!f)return Error::invalid_state;}
        auto filter="apad=pad_dur=1,aresample=16000,asr=hmm="+root_+"/en-us:dict="+root_+"/cmudict-en-us.dict:lm="+root_+"/en-us.lm.bin,ametadata=mode=print:key=lavfi.asr.text:file="+output;
        std::array<std::string,12> args{executable_,"-nostdin","-hide_banner","-loglevel","error","-i",input,"-af",filter,"-f","null","-"};std::array<char*,13> argv{};for(size_t i=0;i<args.size();++i)argv[i]=args[i].data();
        pid_t pid{};if(posix_spawnp(&pid,executable_.c_str(),nullptr,nullptr,argv.data(),environ)!=0)return Error::not_found;
        auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(20);int status{};
        for(;;){auto result=waitpid(pid,&status,WNOHANG);if(result==pid)break;if(result<0&&errno!=EINTR)return Error::invalid_state;if(std::chrono::steady_clock::now()>=deadline){(void)kill(pid,SIGKILL);while(waitpid(pid,&status,0)<0&&errno==EINTR){}return Error::invalid_state;}std::this_thread::sleep_for(std::chrono::milliseconds(10));}
        if(!WIFEXITED(status)||WEXITSTATUS(status)!=0)return Error::invalid_state;
        std::ifstream in(output,std::ios::binary);if(!in)return Error::not_found;std::string raw(16385,'\0');in.read(raw.data(),static_cast<std::streamsize>(raw.size()));raw.resize(static_cast<size_t>(in.gcount()));if(raw.size()>16384)return Error::exhausted;
        std::istringstream lines(raw);std::string line,text;while(std::getline(lines,line)){constexpr std::string_view prefix="lavfi.asr.text=";if(line.starts_with(prefix)){if(!text.empty())text+=' ';text+=line.substr(prefix.size());if(text.size()>512)return Error::exhausted;}}
        if(text.empty())return Error::not_found;
        return text;
    }
};
}
