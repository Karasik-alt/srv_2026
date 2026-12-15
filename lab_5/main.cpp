#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <cstdlib>
#include <windows.h>
#include <atomic>

using namespace std;

class CustomMutex {
private:
    std::atomic<bool> locked{ false };

public:
    void lock() {
        bool expected = false;
        while (true) {
            if (locked.compare_exchange_weak(expected, true,
                std::memory_order_acquire, std::memory_order_relaxed)) {
                break;
            }
            expected = false;
            std::this_thread::yield();
        }
    }

    void unlock() {
        locked.store(false, std::memory_order_release);
    }
};

using namespace std;

CustomMutex m;
int dish[3];
int eaten[3];
bool exploded[3];
int phase;
int fat_done;
bool game_over;
int exploded_count;
string result;
chrono::steady_clock::time_point start_time;
int gluttony;
int efficiency_factor;

void cook_thread() {
    while (true) {
        m.lock();
        if (game_over) {
            m.unlock();
            break;
        }
        if (chrono::steady_clock::now() - start_time >= chrono::seconds(5)) {
            game_over = true;
            result = "3) Кук уволился (прошло 5 дней)";
            m.unlock();
            break;
        }
        if (phase == 0) {
            for (int i = 0; i < 3; ++i) {
                if (!exploded[i]) dish[i] += efficiency_factor;
            }
            phase = 1;
            fat_done = 0;
            m.unlock();
            this_thread::sleep_for(chrono::milliseconds(10));
        }
        else {
            m.unlock();
            this_thread::yield();
        }
    }
}

void fat_man_thread(int id) {
    while (true) {
        m.lock();
        if (game_over) {
            m.unlock();
            break;
        }
        if (chrono::steady_clock::now() - start_time >= chrono::seconds(5)) {
            game_over = true;
            result = "3) Кук уволился (прошло 5 дней)";
            m.unlock();
            break;
        }
        if (phase == 1) {
            if (!exploded[id]) {
                if (dish[id] < gluttony) {
                    game_over = true;
                    result = "1) Кука уволили (закончились наггетсы у толстяка " + to_string(id + 1) + ")";
                    m.unlock();
                    break;
                }
                dish[id] -= gluttony;
                eaten[id] += gluttony;
                if (eaten[id] > 10000) {
                    exploded[id] = true;
                    exploded_count++;
                    cout << "Толстяк " << id + 1 << " самоуничтожился Съел: " << eaten[id] << endl;
                    if (exploded_count == 3) {
                        game_over = true;
                        result = "2) Кук не получил зарплату (лопнули все толстяки)";
                        m.unlock();
                        break;
                    }
                }
            }
            fat_done++;
            if (fat_done == 3) {
                phase = 0;
            }
            m.unlock();
        }
        else {
            m.unlock();
            this_thread::yield();
        }
    }
}

void run_simulation(int eff, int glut, const string& title) {
    cout << "\n" << title << " (производительность =" << eff << ", обжорство =" << glut << ")" << endl;
    efficiency_factor = eff;
    gluttony = glut;
    for (int i = 0; i < 3; ++i) {
        dish[i] = 3000;
        eaten[i] = 0;
        exploded[i] = false;
    }
    phase = 0;
    fat_done = 0;
    game_over = false;
    exploded_count = 0;
    result = "";
    start_time = chrono::steady_clock::now();

    thread tc(cook_thread);
    thread t1(fat_man_thread, 0);
    thread t2(fat_man_thread, 1);
    thread t3(fat_man_thread, 2);

    tc.join();
    t1.join();
    t2.join();
    t3.join();

    cout << "Итог: " << result << endl;
    cout << "Осталось на тарелках: " << dish[0] << ", " << dish[1] << ", " << dish[2] << endl;
    cout << "Съедено толстяками: " << eaten[0] << ", " << eaten[1] << ", " << eaten[2] << endl;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    run_simulation(1, 100, "Случай 1: Кука уволили");
    run_simulation(50, 50, "Случай 2: Кук не получил зарплату");
    run_simulation(1, 1, "Случай 3: Кук уволился сам");
    system("pause");
    return 0;
}