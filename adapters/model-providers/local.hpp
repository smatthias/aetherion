#pragma once
#include "plugins/cognition/model.hpp"
#include <functional>
namespace aetherion::cognition {
// An injected local inference transport keeps network/model dependencies outside the core.
// This adapter is not a bundled llama.cpp runtime or HTTP client.
class LocalProvider final:public IModelRuntime {
    Capabilities caps_;std::function<Result<Response>(const Request&)> transport_;
public:
    LocalProvider(Capabilities caps,std::function<Result<Response>(const Request&)> transport):caps_(std::move(caps)),transport_(std::move(transport)){}
    Capabilities capabilities()const override{return caps_;}
    Result<Response> infer(const Request& r)override{if(!valid_request(r)||!transport_||!caps_.genuine_inference||caps_.model.empty()||caps_.version.empty()||static_cast<uint64_t>(r.max_input)+r.max_output>caps_.context_tokens)return Error::unsupported;auto response=transport_(r);if(!response)return response.error();if(!matches(r,response.value()))return Error::invalid_argument;return response.value();}
};
}
