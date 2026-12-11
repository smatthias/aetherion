#pragma once
#include "plugins/speech/conversation.hpp"
#include <future>
#include <algorithm>
#include <memory>
#include <chrono>
namespace aetherion::speech {
// Bounded owner-thread microphone buffer; device-specific capture feeds PCM samples.
class CaptureBuffer {
    Audio audio_;size_t limit_{};bool active_{};
public:
    Status begin(uint32_t rate,uint32_t seconds){if(active_||rate<8000||rate>48000||!seconds||seconds>30)return Error::invalid_argument;audio_={rate,{}};limit_=static_cast<size_t>(rate)*seconds;active_=true;return ok();}
    Status append(const std::vector<int16_t>& samples){if(!active_)return Error::invalid_state;if(samples.size()>limit_-audio_.mono.size())return Error::exhausted;audio_.mono.insert(audio_.mono.end(),samples.begin(),samples.end());return ok();}
    Result<Audio> finish(){if(!active_||!valid(audio_))return Error::invalid_state;active_=false;return std::move(audio_);}
    void cancel(){active_=false;audio_={};limit_=0;}
};
// Recognition is only untrusted text input; never executes model actions.
// A provider must have its own finite timeout; destruction joins the one worker.
class RecognitionWorker {
    std::shared_ptr<IRecognizer> recognizer_;std::future<Result<std::string>> work_;uint64_t last_{},active_{},deadline_{};
public:
    explicit RecognitionWorker(std::shared_ptr<IRecognizer> recognizer):recognizer_(std::move(recognizer)){}
    Status submit(uint64_t turn,Audio audio,uint64_t now,uint64_t deadline){
        if(!recognizer_||work_.valid()||!turn||turn<=last_||!valid(audio)||deadline<=now)return Error::invalid_argument;
        try{work_=std::async(std::launch::async,[provider=recognizer_,audio=std::move(audio)]{try{return provider->transcribe(audio);}catch(...){return Result<std::string>{Error::invalid_state};}});}catch(...){return Error::invalid_state;}
        last_=turn;active_=turn;deadline_=deadline;return ok();
    }
    Status cancel(uint64_t turn){if(!active_||turn!=active_)return Error::not_found;active_=0;return ok();}
    Result<std::optional<std::string>> poll(uint64_t turn,uint64_t now){
        if(!work_.valid())return Error::not_found;
        if(active_&&now>=deadline_)active_=0;
        if(active_&&turn!=active_)return Error::invalid_argument;
        if(work_.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return std::optional<std::string>{};
        auto result=work_.get();auto current=active_;active_=0;
        if(!current||current!=turn)return Error::invalid_state;
        if(!result)return result.error();
        const auto& s=result.value();
        if(s.empty()||s.size()>512||std::any_of(s.begin(),s.end(),[](unsigned char c){return c<32||c==127;}))return Error::invalid_argument;
        return std::optional<std::string>{s};
    }
};
}
