#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <random>
#include <algorithm>
#include <iomanip>
using namespace std;
using namespace chrono;

struct Student {
    string fio;
    string faculty;
    string group;
    char gender;
    string exercise;
    int repetitions;
};

struct Top {
    vector<int> women;
    vector<int> men;
    int womenCount = 0;
    int menCount = 0;
};

class Fitness {
    int n, k;
    string faculty, exercise;
    vector<Student> data;

    const vector<string> faculties = {"АВТФ", "ФПМИ", "ФЭН"};
    const vector<string> exercises = {"Отжимания", "Приседания"};
    const vector<vector<string>> groups = {
        {"АБс-527", "АБс-524"},
        {"ПМ-51", "ПМ-52"},
        {"ЭН-51", "ЭН-52"}
    };

    // генерация тестовых данных.
    void generate() {
        mt19937 gen(42);
        vector<string> surnames = {
            "Иванов", "Петров", "Сидоров", "Волков", "Смирнов",
            "Кузнецов", "Соколов", "Попов", "Морозов", "Орлов"
        };
        vector<string> maleNames = {
            "Иван", "Александр", "Дмитрий", "Максим", "Артём", "Никита"
        };
        vector<string> femaleNames = {
            "Анна", "Мария", "Елена", "Дарья", "Ольга", "Алина"
        };
        vector<string> maleMiddle = {
            "Иванович", "Александрович", "Дмитриевич", "Сергеевич", "Андреевич"
        };
        vector<string> femaleMiddle = {
            "Ивановна", "Александровна", "Дмитриевна", "Сергеевна", "Андреевна"
        };

        data.resize(n);
        for (int i = 0; i < n; i++) {
            bool woman = gen() % 2 == 0;
            int f = gen() % faculties.size();
            int s = gen() % surnames.size();
            int name = gen() % maleNames.size();
            int middle = gen() % maleMiddle.size();

            data[i].fio = surnames[s] + (woman ? "а " : " ")
                + (woman ? femaleNames[name] : maleNames[name]) + " "
                + (woman ? femaleMiddle[middle] : maleMiddle[middle]);
            data[i].faculty = faculties[f];
            data[i].group = groups[f][gen() % 2];
            data[i].gender = woman ? 'F' : 'M';
            data[i].exercise = exercises[gen() % exercises.size()];
            data[i].repetitions = int(gen() % 61);
        }
    }

    // сравнение по результату; при равенстве — по номеру записи.
    bool better(int a, int b) {
        if (data[a].repetitions != data[b].repetitions)
            return data[a].repetitions > data[b].repetitions;
        return a < b;
    }

    // добавляем студента, если он входит в пятёрку лучших.
    void add(vector<int>& top, int index) {
        if (top.size() == 5 && !better(index, top.back()))
            return;

        top.push_back(index);
        sort(top.begin(), top.end(), [this](int a, int b) {
            return better(a,b);
        });

        if (top.size() > 5)
            top.pop_back();
    }

    // поиск лучших студентов на участке массива.
    Top findTop(int first, int last) {
        Top result;

        for (int i = first; i < last; i++) {
            if (data[i].faculty != faculty || data[i].exercise != exercise)
                continue;

            if (data[i].gender == 'F') {
                result.womenCount++;
                add(result.women,i);
            } else {
                result.menCount++;
                add(result.men,i);
            }
        }
        return result;
    }

    // объединение результатов отдельных потоков.
    Top parallelSearch() {
        vector<Top> parts(k);
        vector<thread> threads;

        for (int i = 0; i < k; i++) {
            int first = n / k * i;
            int last = (i == k - 1) ? n : n / k * (i + 1);

            threads.emplace_back([&,i,first,last] {
                parts[i] = findTop(first,last);
            });
        }

        for (auto& t : threads)
            t.join();

        Top result;
        for (const Top& part : parts) {
            result.womenCount += part.womenCount;
            result.menCount += part.menCount;

            for (int index : part.women)
                add(result.women,index);
            for (int index : part.men)
                add(result.men,index);
        }
        return result;
    }

    void printTop(const vector<int>& top, string title, int count) {
        cout << "\n" << title << " (найдено записей: " << count << ")\n";

        if (top.empty()) {
            cout << "Подходящих студентов нет.\n";
            return;
        }

        for (size_t i = 0; i < top.size(); i++) {
            const Student& s = data[top[i]];
            cout << i+1 << ". " << s.fio
                 << " | " << s.group
                 << " | Повторений: " << s.repetitions
                 << " | Запись №" << top[i]+1 << "\n";
        }
    }

public:
    bool input() {
        int f,u;
        cout << "Количество потоков (1-16): ";
        if (!(cin >> k) || k < 1 || k > 16) return false;

        cout << "Количество записей (10-1000000): ";
        if (!(cin >> n) || n < 10 || n > 1000000) return false;

        cout << "\nВыберите факультет:\n";
        for (size_t i = 0; i < faculties.size(); i++)
            cout << i+1 << " - " << faculties[i] << "\n";
        if (!(cin >> f) || f < 1 || f > int(faculties.size())) return false;
        faculty = faculties[f-1];

        cout << "\nВыберите упражнение:\n";
        for (size_t i = 0; i < exercises.size(); i++)
            cout << i+1 << " - " << exercises[i] << "\n";
        if (!(cin >> u) || u < 1 || u > int(exercises.size())) return false;
        exercise = exercises[u-1];

        return true;
    }

    bool run() {
        generate();

        cout << "\nПАРАМЕТРЫ ЗАПУСКА (вариант 11)\n";
        cout << "Количество записей: " << n << "\n";
        cout << "Количество потоков: " << k << "\n";
        cout << "Факультет: " << faculty << "\n";
        cout << "Упражнение: " << exercise << "\n";

        auto start = steady_clock::now();
        Top single = findTop(0,n);
        double time1 = duration<double,micro>(steady_clock::now()-start).count();

        start = steady_clock::now();
        Top parallel = parallelSearch();
        double time2 = duration<double,micro>(steady_clock::now()-start).count();

        bool equal = single.women == parallel.women && single.men == parallel.men && single.womenCount == parallel.womenCount && single.menCount == parallel.menCount;

        cout << fixed << setprecision(2);
        cout << "\nРЕЗУЛЬТАТЫ ОБРАБОТКИ\n";
        cout << "Однопоточная обработка: " << time1 << " мкс\n";
        cout << "Многопоточная обработка: " << time2 << " мкс\n";
        cout << setprecision(4);
        cout << "Ускорение: " << time1 / time2 << " раза\n";
        cout << "Эффективность: " << time1 / time2 / k * 100 << "%\n";
        cout << "Результаты совпадают: " << (equal ? "ДА" : "НЕТ") << "\n";

        printTop(parallel.women,"ТОП-5 ЖЕНЩИН",parallel.womenCount);
        printTop(parallel.men,"ТОП-5 МУЖЧИН",parallel.menCount);
        return equal;
    }
};

int main() {
    Fitness fitness;
    if (!fitness.input())
        return 1;
    return fitness.run() ? 0 : 1;
}
