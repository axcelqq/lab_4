#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>
#include <semaphore>
#include <barrier>
#include <condition_variable>
#include <chrono>
#include <random>
#include <algorithm>
#include <numeric>
#include <iomanip>
#include <string>

using namespace std;
using namespace chrono;

class SpinLock {
    atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock() {
        while (flag.test_and_set()) {}
    }
    void unlock() { flag.clear(); }
};

class SpinWait {
    atomic_flag flag = ATOMIC_FLAG_INIT;

public:
    void lock() {
        int count = 0;
        while (flag.test_and_set()) {
            if (++count >= 20) this_thread::yield();
        }
    }
    void unlock() { flag.clear(); }
};

class Semaphore {
    counting_semaphore<1> sem{1};

public:
    void lock() { sem.acquire(); }
    void unlock() { sem.release(); }
};

class Monitor {
    mutex m;
    condition_variable cv;
    bool busy = false;

public:
    void lock() {
        unique_lock<mutex> guard(m);
        cv.wait(guard, [&] { return !busy; });
        busy = true;
    }

    void unlock() {
        lock_guard<mutex> guard(m);
        busy = false;
        cv.notify_one();
    }
};

// Результат одного запуска.
struct Result {
    double time;
    vector<double> times;
    vector<char> symbols;
    int total;
};

class Race {
    int n;
    const int steps = 2000;
    unsigned seed = random_device{}();

    // Выполнение одной гонки.
    template <class Lock>
    Result run(bool useBarrier, int attempt) {
        Lock lock;
        barrier start(n + 1);
        barrier phase(n);
        vector<thread> threads;
        vector<double> times(n);
        vector<char> symbols(n);
        vector<int> counts(n);
        int total = 0;

        for (int i = 0; i < n; i++) {
            threads.emplace_back([&, i] {
                mt19937 gen(seed + attempt * n + i);
                uniform_int_distribution<int> ascii(33, 126);

                start.arrive_and_wait();
                auto begin = steady_clock::now();

                for (int j = 0; j < steps; j++) {
                    symbols[i] = char(ascii(gen));

                    if (useBarrier) {
                        phase.arrive_and_wait();
                        counts[i]++;
                    } else {
                        lock_guard<Lock> guard(lock);
                        total++;
                    }
                }

                times[i] = duration<double, micro>(
                    steady_clock::now() - begin).count();
            });
        }

        auto begin = steady_clock::now();
        start.arrive_and_wait();

        for (auto& t : threads)
            t.join();

        double time = duration<double, micro>(
            steady_clock::now() - begin).count();

        if (useBarrier)
            total = accumulate(counts.begin(), counts.end(), 0);

        return {time, times, symbols, total};
    }

    // Вывод статистики выбранного запуска.
    void print(string name, const Result& r) {
        double minTime = *min_element(r.times.begin(), r.times.end());
        double maxTime = *max_element(r.times.begin(), r.times.end());
        double avg = accumulate(r.times.begin(), r.times.end(), 0.0) / n;

        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        sort(order.begin(), order.end(), [&](int a, int b) {
            return r.times[a] < r.times[b];
        });

        cout << "\n" << name << "\n";
        cout << "Время выполнения: " << r.time << " мкс\n";
        cout << "Время потоков: min = " << minTime
             << ", max = " << maxTime << ", avg = " << avg << " мкс\n";
        cout << "Производительность: "
             << r.total * 1000000.0 / r.time << " операций/сек\n";

        cout << "Последние ASCII-символы: ";
        for (int i = 0; i < n; i++)
            cout << "П" << i + 1 << "=[" << r.symbols[i] << "] ";

        cout << "\nПотоки по возрастанию времени: ";
        for (int i : order)
            cout << "П" << i + 1 << " ";

        cout << "\nВсего операций: " << r.total << "/" << n * steps << "\n";
    }

    // Пять замеров, средний по порядку результат — медиана.
    template <class Lock>
    void benchmark(string name, bool useBarrier = false) {
        vector<Result> results;

        for (int i = 0; i < 5; i++)
            results.push_back(run<Lock>(useBarrier, i));

        sort(results.begin(), results.end(), [](const Result& a, const Result& b) {
            return a.time < b.time;
        });

        print(name, results[2]);
    }

public:
    Race(int count) {
        n = count;
    }

    void start() {
        cout << fixed << setprecision(2);
        cout << "\nГОНКА ASCII-СИМВОЛОВ\n";
        cout << "Количество потоков: " << n << "\n";
        cout << "Итераций на поток: " << steps << "\n";
        cout << "Диапазон ASCII: 33-126\n";
        cout << "Результат: медиана из 5 замеров\n";

        benchmark<mutex>("1. MUTEX");
        benchmark<SpinLock>("2. SPINLOCK");
        benchmark<SpinWait>("3. SPINWAIT");
        benchmark<Semaphore>("4. SEMAPHORE");
        benchmark<Monitor>("5. MONITOR");
        benchmark<mutex>("6. BARRIER (фазовая синхронизация)", true);
    }
};

int main() {
    int n;
    cout << "Введите число потоков (1-16): ";
    if (!(cin >> n) || n < 1 || n > 16)
        return 1;

    Race race(n);
    race.start();
}
