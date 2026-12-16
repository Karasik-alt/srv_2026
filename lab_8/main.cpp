#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <array>
#include <chrono>
#include <cmath>
#include <random>
#include <deque>
#include <iomanip>
#include <windows.h>
#include <psapi.h>

#pragma comment(lib, "psapi.lib")

using namespace std;

struct Position {
    double x;
    double y;
};

constexpr double DX = 1e-3;
constexpr double EPS = 1e-9;
constexpr int NUM_READERS = 4;
constexpr int EXPERIMENT_SECONDS = 30;

struct Node {
    Position pos;
    Node* next;
    Node(const Position& p, Node* n) : pos(p), next(n) {}
};

// Lock-free стек
atomic<Node*> head{ nullptr };
atomic<uint64_t> global_epoch{ 1 };
array<atomic<uint64_t>, NUM_READERS> reader_epoch;

atomic<bool> stop_flag{ false };
atomic<uint64_t> writer_versions_created{ 0 };
array<atomic<uint64_t>, NUM_READERS> reader_versions_read;
array<atomic<uint64_t>, NUM_READERS> reader_errors;
array<atomic<uint64_t>, NUM_READERS> reader_nodes_total;

double make_y(double x) {
    return -x * x + 4.0 * x;
}

bool validate_snapshot(Node* snapshot, size_t& out_count) {
    out_count = 0;
    if (!snapshot) return true;

    const Node* prev = nullptr;
    for (const Node* cur = snapshot; cur != nullptr; cur = cur->next) {
        out_count++;
        double x = cur->pos.x;
        double y = cur->pos.y;

        if (!std::isfinite(x) || !std::isfinite(y)) return false;
        if (x < -EPS || x > 4.0 + EPS) return false;
        if (y < -EPS || y > 4.0 + EPS) return false;

        double expected_y = make_y(x);
        if (std::fabs(y - expected_y) > EPS) return false;

        if (prev) {
            double dx = std::fabs(x - prev->pos.x);
            if (std::fabs(dx - DX) > EPS) return false;
        }
        prev = cur;
    }
    return true;
}

void reader_thread(int id) {
    while (!stop_flag.load(memory_order_acquire)) {
        uint64_t e = global_epoch.load(memory_order_acquire);
        reader_epoch[id].store(e, memory_order_release);

        Node* snapshot = head.load(memory_order_acquire);
        size_t count = 0;
        bool ok = validate_snapshot(snapshot, count);

        reader_epoch[id].store(0, memory_order_release);

        reader_versions_read[id].fetch_add(1, memory_order_relaxed);
        reader_nodes_total[id].fetch_add(count, memory_order_relaxed);
        if (!ok) {
            reader_errors[id].fetch_add(1, memory_order_relaxed);
        }
    }
}

uint64_t min_active_reader_epoch() {
    uint64_t min_e = UINT64_MAX;
    for (int i = 0; i < NUM_READERS; ++i) {
        uint64_t e = reader_epoch[i].load(memory_order_acquire);
        if (e != 0 && e < min_e) min_e = e;
    }
    return min_e;
}

void writer_thread() {
    mt19937 rng(12345); // фиксированный seed
    uniform_real_distribution<double> dist(0.0, 1.0);

    deque<pair<uint64_t, Node*>> trash;
    size_t cur_size = 0;
    int dir = 1;

    auto reclaim = [&]() {
        uint64_t min_e = min_active_reader_epoch();
        while (!trash.empty()) {
            if (min_e == UINT64_MAX || trash.front().first < min_e) {
                delete trash.front().second;
                trash.pop_front();
            }
            else {
                break;
            }
        }
        };

    while (!stop_flag.load(memory_order_acquire)) {
        bool do_push;
        if (cur_size < 500) do_push = true;
        else if (cur_size > 1000) do_push = false;
        else do_push = dist(rng) < 0.5;

        if (do_push) {
            Node* old_head = head.load(memory_order_relaxed);
            double x0;
            if (!old_head) {
                x0 = (dir == 1 ? -DX : 4.0 + DX);
            }
            else {
                x0 = old_head->pos.x;
            }

            double next_x = x0 + dir * DX;
            if (next_x > 4.0 + EPS) {
                dir = -1;
                next_x = x0 + dir * DX;
            }
            else if (next_x < -EPS) {
                dir = 1;
                next_x = x0 + dir * DX;
            }

            Position p{ next_x, make_y(next_x) };
            Node* node = new Node(p, old_head);
            head.store(node, memory_order_release);
            cur_size++;
            writer_versions_created.fetch_add(1, memory_order_relaxed);
        }
        else {
            Node* old_head = head.load(memory_order_relaxed);
            if (old_head) {
                Node* new_head = old_head->next;
                uint64_t ep = global_epoch.fetch_add(1, memory_order_acq_rel);
                trash.emplace_back(ep, old_head);
                head.store(new_head, memory_order_release);
                cur_size--;
                writer_versions_created.fetch_add(1, memory_order_relaxed);
            }
        }

        reclaim();
    }

    // Финальная очистка
    while (!trash.empty()) {
        delete trash.front().second;
        trash.pop_front();
    }
}

SIZE_T get_working_set_bytes() {
    PROCESS_MEMORY_COUNTERS pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return pmc.WorkingSetSize;
    }
    return 0;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    for (int i = 0; i < NUM_READERS; ++i) {
        reader_epoch[i].store(0);
        reader_versions_read[i].store(0);
        reader_errors[i].store(0);
        reader_nodes_total[i].store(0);
    }

    cout << "Запуск стресс-теста: " << EXPERIMENT_SECONDS << " сек, 1 писатель, "
        << NUM_READERS << " читателя" << endl;
    cout << "Шаг DX = " << DX << ", EPS = " << EPS << ", seed = 12345" << endl;

    vector<thread> readers;
    for (int i = 0; i < NUM_READERS; ++i) {
        readers.emplace_back(reader_thread, i);
    }

    thread writer(writer_thread);

    SIZE_T sum_ws = 0;
    SIZE_T peak_ws = 0;
    int samples = 0;

    auto start = chrono::steady_clock::now();
    while (chrono::steady_clock::now() - start < chrono::seconds(EXPERIMENT_SECONDS)) {
        this_thread::sleep_for(chrono::milliseconds(100));
        SIZE_T ws = get_working_set_bytes();
        sum_ws += ws;
        if (ws > peak_ws) peak_ws = ws;
        samples++;
    }

    stop_flag.store(true, memory_order_release);

    writer.join();
    for (auto& t : readers) t.join();

    double avg_mb = (samples > 0) ? (double(sum_ws) / samples / (1024.0 * 1024.0)) : 0.0;
    double peak_mb = double(peak_ws) / (1024.0 * 1024.0);

    cout << "\nРезультаты эксперимента " << endl;
    cout << "Создано версий писателем: " << writer_versions_created.load() << endl;
    cout << "Среднее потребление RAM: " << fixed << setprecision(2) << avg_mb << " MB" << endl;
    cout << "Пиковое потребление RAM: " << peak_mb << " MB" << endl;

    for (int i = 0; i < NUM_READERS; ++i) {
        cout << "Читатель " << i + 1
            << ": прочитано версий = " << reader_versions_read[i].load()
            << ", ошибок = " << reader_errors[i].load()
            << ", суммарно узлов = " << reader_nodes_total[i].load()
            << endl;
    }

    system("pause");
    return 0;
}