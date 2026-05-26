#include <iostream>
#include <queue>
#include <ctime>
#include <windows.h>
#include <boost/thread.hpp>
#include <boost/atomic.hpp>

using namespace std;

queue<int> q;
int n_tasks = 100000;

// Мьютекс и атомарный флаг
boost::mutex m;
boost::atomic<bool> is_busy(false);

// 1. Без синхронизации
void push_none() {
    for (int i = 0; i < n_tasks; i++) q.push(i);
}
void pop_none() {
    for (int i = 0; i < n_tasks; i++) {
        if (!q.empty()) q.pop();
    }
}

// 2. Атомарный флаг (простая защита)
void push_atomic() {
    for (int i = 0; i < n_tasks; i++) {
        while (is_busy.exchange(true)) {} // Ждем пока освободится
        q.push(i);
        is_busy = false;
    }
}
void pop_atomic() {
    for (int i = 0; i < n_tasks; i++) {
        while (is_busy.exchange(true)) {}
        if (!q.empty()) q.pop();
        is_busy = false;
    }
}

// 3. Мьютекс
void push_mtx() {
    for (int i = 0; i < n_tasks; i++) {
        boost::lock_guard<boost::mutex> lock(m);
        q.push(i);
    }
}
void pop_mtx() {
    for (int i = 0; i < n_tasks; i++) {
        boost::lock_guard<boost::mutex> lock(m);
        if (!q.empty()) q.pop();
    }
}

void run_test(int p_ths, int c_ths, void(*f_push)(), void(*f_pop)(), string label) {
    while (!q.empty()) q.pop();

    vector<boost::thread*> ths;
    clock_t start = clock();

    for (int i = 0; i < p_ths; i++) ths.push_back(new boost::thread(f_push));
    for (int i = 0; i < c_ths; i++) ths.push_back(new boost::thread(f_pop));

    for (int i = 0; i < (int)ths.size(); i++) {
        ths[i]->join();
        delete ths[i];
    }

    clock_t end = clock();
    double t = (double)(end - start) / CLOCKS_PER_SEC;
    cout << "  [" << label << "] время: " << t << " сек. В очереди осталось: " << q.size() << endl;
}

int main1() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    int counts[] = { 2, 4, 8 };

    cout << "--- Задание 2: Потокобезопасная очередь ---" << endl << endl;

    for (int n : counts) {
        cout << "Потоков: " << n << " на запись и " << n << " на чтение" << endl;
        
        cout << "1. Без защиты (может упасть):" << endl;
        try {
            // run_test(n, n, push_none, pop_none, "None"); // Раскомментируй, чтобы показать ошибку
            cout << "  [Пропущено] Вызывает сбой из-за гонки данных" << endl;
        } catch (...) {
            cout << "  [Ошибка] Программа упала!" << endl;
        }

        run_test(n, n, push_atomic, pop_atomic, "Atomic Flag");
        run_test(n, n, push_mtx, pop_mtx, "Mutex");
        cout << endl;
    }

    return 0;
}