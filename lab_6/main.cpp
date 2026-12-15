#include <coroutine>
#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <iomanip>
#include <windows.h>

using namespace std;

// Пункт 1
struct promise;

struct coroutine : std::coroutine_handle<promise>
{
    using promise_type = ::promise;
};

struct promise
{
    coroutine get_return_object() { return { coroutine::from_promise(*this) }; }
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
};

void run_point1()
{
    cout << "Пункт 1" << endl;
    coroutine h = [](int i) -> coroutine
        {
            cout << "Моё число: " << i << endl;
            co_return;
        }(2026);
    h.resume();
    h.destroy();
}

// Пункт 2
struct promise_type
{
    int current_value = 0;

    auto get_return_object()
    {
        return std::coroutine_handle<promise_type>::from_promise(*this);
    }

    std::suspend_always initial_suspend() { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}

    std::suspend_always yield_value(int value)
    {
        current_value = value;
        return {};
    }
};

struct task
{
    std::coroutine_handle<promise_type> handle;

    task(std::coroutine_handle<promise_type> h) : handle(h) {}
    ~task() { if (handle) handle.destroy(); }

    void resume() { handle.resume(); }
    bool done() const { return handle.done(); }
    int get_value() const { return handle.promise().current_value; }
};

namespace std
{
    template<>
    struct coroutine_traits<task, int>
    {
        using promise_type = ::promise_type;
    };
}

task long_computation(int steps)
{
    for (int i = 1; i <= steps; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        co_yield i;
    }
    co_return;
}

void print_progress(int current, int total)
{
    const string MY_NAME = "KARASIK";

    float percent = static_cast<float>(current) / total * 100.f;
    int bar_width = 50;
    string bar(bar_width, ' ');
    size_t pos = static_cast<size_t>(percent / 100.f * bar_width);

    for (size_t i = 0; i < pos; ++i)
        bar[i] = MY_NAME[i % MY_NAME.size()];

    if (pos > 0 && pos < bar.size())
        bar[pos - 1] = '>';

    cout << "\r[" << bar << "] " << fixed << setprecision(1) << percent << "%";
    flush(cout);
}

void run_point2()
{
    cout << "\n Пункт 2" << endl;
    constexpr int TOTAL_STEPS = 100;
    auto coro = long_computation(TOTAL_STEPS);

    while (!coro.done())
    {
        coro.resume();
        int progress = coro.get_value();
        print_progress(progress, TOTAL_STEPS);
        this_thread::yield();
    }
    cout << "\nDONE" << endl;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    run_point1();
    run_point2();

    system("pause");
    return 0;
}