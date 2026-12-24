#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
using namespace std;

using Matrix = vector<vector<int>>;

class Banker {
private:
    vector<int> available = {6,5,4};
    Matrix maxNeed = {{5,4,3},{3,2,2},{6,3,2},{2,2,2},{4,3,3}};
    Matrix allocated;
    vector<bool> finished;

    int n, m;
    int approved = 0, waiting = 0;
    mutex mx;
    condition_variable cv;

    void print(const vector<int>& v) {
        cout << "[ ";
        for (int x : v) cout << x << " ";
        cout << "]";
    }

    // Проверяем, смогут ли завершиться все потоки.
    bool isSafe() {
        vector<int> free = available;
        vector<bool> done = finished;

        for (int step = 0; step < n; step++) {
            for (int i = 0; i < n; i++) {
                if (done[i]) continue;

                bool enough = true;
                for (int j = 0; j < m; j++)
                    if (maxNeed[i][j] - allocated[i][j] > free[j])
                        enough = false;

                if (enough) {
                    for (int j = 0; j < m; j++)
                        free[j] += allocated[i][j];
                    done[i] = true;
                }
            }
        }

        for (bool x : done)
            if (!x) return false;
        return true;
    }

    // пробное выделение ресурсов.
    bool giveResources(int i, const vector<int>& request) {
        for (int j = 0; j < m; j++)
            if (request[j] > available[j] ||
                request[j] > maxNeed[i][j] - allocated[i][j])
                return false;

        for (int j = 0; j < m; j++) {
            available[j] -= request[j];
            allocated[i][j] += request[j];
        }

        if (isSafe())
            return true;

        // если состояние небезопасно, отменяем выделение.
        for (int j = 0; j < m; j++) {
            available[j] += request[j];
            allocated[i][j] -= request[j];
        }
        return false;
    }

    // работа одного потока.
    void process(int i) {
        for (int part = 0; part < 2; part++) {
            vector<int> request(m);

            for (int j = 0; j < m; j++) {
                if (part == 0)
                    request[j] = (maxNeed[i][j] + 1) / 2;
                else
                    request[j] = maxNeed[i][j] / 2;
            }

            // Не запрашиваем ресурсы, если они не нужны.
            bool empty = true;
            for (int x : request)
                if (x != 0) empty = false;
            if (empty) continue;

            unique_lock<mutex> lock(mx);

            while (!giveResources(i, request)) {
                waiting++;
                cout << "[ОЖИДАНИЕ] P" << i << " запросил ";
                print(request);
                cout << "\n";
                cv.wait(lock);
            }

            approved++;
            cout << "[ОДОБРЕНО] P" << i << " получил ";
            print(request);
            cout << " | осталось ";
            print(available);
            cout << "\n";

            lock.unlock();
            this_thread::sleep_for(chrono::milliseconds(15));
        }

        // завершение потока и возврат всех ресурсов.
        {
            lock_guard<mutex> lock(mx);
            for (int j = 0; j < m; j++) {
                available[j] += allocated[i][j];
                allocated[i][j] = 0;
            }

            finished[i] = true;
            cout << "[ЗАВЕРШЁН] P" << i << " | ресурсы ";
            print(available);
            cout << "\n";
        }
        cv.notify_all();
    }

public:
    bool input() {
        cout << "АЛГОРИТМ БАНКИРА\n";
        cout << "1 - Стандартные данные\n2 - Свои данные\nВаш выбор: ";
        int mode;
        if (!(cin >> mode) || (mode != 1 && mode != 2)) return false;

        if (mode == 2) {
            cout << "Количество потоков (2-10): ";
            if (!(cin >> n) || n < 2 || n > 10) return false;

            cout << "Количество видов ресурсов (1-5): ";
            if (!(cin >> m) || m < 1 || m > 5) return false;

            available.resize(m);
            for (int j = 0; j < m; j++) {
                cout << "Количество ресурса R" << j << ": ";
                if (!(cin >> available[j]) || available[j] < 1 || available[j] > 50)
                    return false;
            }

            maxNeed.assign(n,vector<int>(m));
            for (int i = 0; i < n; i++)
                for (int j = 0; j < m; j++) {
                    cout << "Потребность P" << i << " в R" << j << ": ";
                    if (!(cin >> maxNeed[i][j]) || maxNeed[i][j] < 0 ||
                        maxNeed[i][j] > available[j])
                        return false;
                }
        }

        n = maxNeed.size();
        m = available.size();
        allocated.assign(n,vector<int>(m,0));
        finished.assign(n,false);
        return true;
    }

    bool run() {
        vector<int> initial = available;

        cout << "\nИмеющиеся ресурсы: ";
        print(available);
        cout << "\nМаксимальные потребности:\n";
        for (int i = 0; i < n; i++) {
            cout << "P" << i << ": ";
            print(maxNeed[i]);
            cout << "\n";
        }

        cout << "\nРАСПРЕДЕЛЕНИЕ РЕСУРСОВ\n";
        vector<thread> threads;
        auto start = chrono::steady_clock::now();

        for (int i = 0; i < n; i++)
            threads.emplace_back([this,i] { process(i); });

        for (auto& t : threads)
            t.join();

        cout << "\nСТАТИСТИКА\n";
        cout << "Одобренных запросов: " << approved << "\n";
        cout << "Ожиданий: " << waiting << "\n";
        cout << "Итоговые ресурсы: ";
        print(available);
        cout << "\nВремя работы: "
             << chrono::duration<double,milli>(chrono::steady_clock::now()-start).count()
             << " мс\n";

        if (available == initial) {
            cout << "Все потоки завершены, ресурсы возвращены.\n";
            return true;
        }
        return false;
    }
};

int main() {
    Banker banker;
    if (!banker.input())
        return 1;
    return banker.run() ? 0 : 1;
}
