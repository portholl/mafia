#pragma once
#include <coroutine>

// Корутина для автоматических действий игрока
struct ActionCoroutine {
    struct promise_type {
        ActionCoroutine get_return_object() {
            return ActionCoroutine{std::coroutine_handle<promise_type>::from_promise(*this)};
        }
        std::suspend_always initial_suspend() { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void return_void() {}
        void unhandled_exception() {}
    };
    
    std::coroutine_handle<promise_type> handle;
    
    ~ActionCoroutine() { handle.destroy(); }
    
    // void resume() { if (handle && !handle.done()) handle.resume(); }
    // bool done() const { return !handle || handle.done(); }
};
