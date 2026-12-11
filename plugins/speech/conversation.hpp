#pragma once
#include "plugins/cognition/model.hpp"
#include <optional>
namespace aetherion::speech {
struct Audio {uint32_t sample_rate{};std::vector<int16_t> mono;};
inline bool valid(const Audio& a){return a.sample_rate>=8000&&a.sample_rate<=48000&&!a.mono.empty()&&a.mono.size()<=static_cast<size_t>(a.sample_rate)*30;}
class IRecognizer {public:virtual ~IRecognizer()=default;virtual Result<std::string> transcribe(const Audio&)=0;};
class ISynthesizer {public:virtual ~ISynthesizer()=default;virtual Result<Audio> synthesize(std::string_view)=0;};
struct Cue {uint64_t turn{};uint32_t sequence{};std::string text;bool final{};};
// One engine-owned conversation; adapters may supply text chunks only for its active turn.
class Conversation {
    cognition::Identity identity_;uint64_t last_{};std::optional<uint64_t> active_;uint32_t sequence_{};size_t bytes_{};
    std::vector<Cue> cues_;size_t max_cues_;bool final_{};
public:
    explicit Conversation(cognition::Identity identity,size_t capacity=64):identity_(identity),max_cues_(capacity){}
    Status begin(const cognition::Request& r){if(!cognition::valid_request(r)||r.identity!=identity_||r.id<=last_||active_)return Error::invalid_state;last_=r.id;active_=r.id;sequence_=0;bytes_=0;final_=false;return ok();}
    Status push(Cue c){if(!active_||c.turn!=*active_||c.sequence!=sequence_||final_||c.text.size()>4096||(!c.final&&c.text.empty()))return Error::invalid_argument;if(cues_.size()>=max_cues_||bytes_+c.text.size()>65536||sequence_==UINT32_MAX)return Error::exhausted;bytes_+=c.text.size();++sequence_;final_=c.final;cues_.push_back(std::move(c));return ok();}
    std::vector<Cue> drain(){auto out=std::move(cues_);cues_.clear();return out;}
    Status finish(uint64_t turn){if(!active_||*active_!=turn||!final_||!cues_.empty())return Error::invalid_state;active_.reset();return ok();}
    Status interrupt(uint64_t turn,cognition::Queue& queue){if(!active_||*active_!=turn)return Error::invalid_state;auto cancelled=queue.cancel(turn);if(!cancelled&&cancelled.error()!=Error::not_found)return cancelled.error();cues_.clear();active_.reset();return ok();}
};
struct AnimationCue {uint64_t turn{};uint32_t offset_ms{};float jaw_open{};};
// Reference presentation mapping only, not a phoneme/viseme or animation engine.
inline Result<AnimationCue> jaw_cue(uint64_t turn,uint32_t offset,float amplitude){if(!turn||!std::isfinite(amplitude)||amplitude<0||amplitude>1)return Error::invalid_argument;return AnimationCue{turn,offset,amplitude};}
}
