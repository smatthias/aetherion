#pragma once
#include <atomic>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <memory_resource>
#include <string_view>
#include <utility>
#include <variant>

namespace aetherion {
enum class Error { invalid_argument, unsupported, invalid_state, exhausted, not_found };
template<class T> class Result {
    std::variant<T, Error> data_;
public:
    Result(T value) : data_(std::move(value)) {}
    Result(Error error) : data_(error) {}
    [[nodiscard]] explicit operator bool() const noexcept { return std::holds_alternative<T>(data_); }
    [[nodiscard]] const T& value() const { return std::get<T>(data_); }
    [[nodiscard]] Error error() const { return std::get<Error>(data_); }
};
using Status = Result<std::monostate>;
inline Status ok() { return std::monostate{}; }
struct Version { std::uint32_t major{}, minor{}, patch{}; auto operator<=>(const Version&) const = default; };
struct EntityId { std::uint64_t value{}; [[nodiscard]] bool valid() const noexcept { return value != 0; } auto operator<=>(const EntityId&) const = default; };
// SI metres; right-handed Z-up; world precision is double.
struct Vec3d {
    double x{}, y{}, z{};
    constexpr Vec3d operator+(Vec3d b) const noexcept { return {x+b.x,y+b.y,z+b.z}; }
    constexpr Vec3d operator-(Vec3d b) const noexcept { return {x-b.x,y-b.y,z-b.z}; }
    constexpr Vec3d operator*(double s) const noexcept { return {x*s,y*s,z*s}; }
    constexpr double dot(Vec3d b) const noexcept { return x*b.x+y*b.y+z*b.z; }
    constexpr Vec3d cross(Vec3d b) const noexcept { return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x}; }
    double length() const noexcept { return std::hypot(x,y,z); }
    Result<Vec3d> normalized() const noexcept {
        const double n = length();
        if (!(n > 0) || !std::isfinite(n)) return Error::invalid_argument;
        return Vec3d{x/n,y/n,z/n};
    }
};
enum class LogLevel { debug, info, warning, error };
class LogSink { public: virtual ~LogSink() = default; virtual void write(LogLevel, std::string_view) = 0; };
class Logger {
    LogSink& sink_;
public:
    explicit Logger(LogSink& sink) : sink_(sink) {}
    void log(LogLevel level, std::string_view message) { sink_.write(level,message); }
};
// Caller must honor PMR allocation/deallocation contracts and upstream lifetime.
class BudgetResource final : public std::pmr::memory_resource {
    std::size_t limit_;
    std::atomic<std::size_t> used_{0};
    std::pmr::memory_resource& upstream_;
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        auto old = used_.load();
        do { if (bytes > limit_-old) throw std::bad_alloc{}; }
        while (!used_.compare_exchange_weak(old,old+bytes));
        try { return upstream_.allocate(bytes,alignment); }
        catch (...) { used_.fetch_sub(bytes); throw; }
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t alignment) override {
        upstream_.deallocate(p,bytes,alignment); used_.fetch_sub(bytes);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override { return this == &other; }
public:
    explicit BudgetResource(std::size_t limit, std::pmr::memory_resource& upstream = *std::pmr::new_delete_resource()) : limit_(limit), upstream_(upstream) {}
    [[nodiscard]] std::size_t used() const noexcept { return used_.load(); }
    [[nodiscard]] std::size_t limit() const noexcept { return limit_; }
};
}
