#pragma once
#include "plugins/speech/conversation.hpp"
namespace aetherion::speech {
// Owner-thread publication gate. External workers may complete after interruption;
// stale turn IDs are rejected, and queued audio is cleared immediately.
class TurnAudio {
    uint64_t latest_{};bool active_{};std::optional<Audio> audio_;
public:
    Status begin(uint64_t turn){if(!turn||turn<=latest_||active_)return Error::invalid_state;latest_=turn;active_=true;return ok();}
    Status publish(uint64_t turn,Audio audio){if(!active_||turn!=latest_||audio_||!valid(audio))return Error::invalid_argument;audio_=std::move(audio);return ok();}
    Result<Audio> take(uint64_t turn){if(!active_||turn!=latest_||!audio_)return Error::not_found;auto result=std::move(*audio_);audio_.reset();active_=false;return result;}
    Status interrupt(uint64_t turn){if(!active_||turn!=latest_)return Error::invalid_state;active_=false;audio_.reset();return ok();}
};
}
