#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <vector>
#include <chrono>
#include <random>
#include <string>
#include <semaphore>

using namespace std;

// Мьютекс для синхронизации вывода в консоль
mutex console_mtx;

void log_msg(string text) {
    lock_guard<mutex> lock(console_mtx);
    cout << text << endl;
}

// --- Задача 1: Станки и рабочие (Мьютексы, CV, Атомарность) ---

const int MAX_STANKI = 3;
const int WORKERS_COUNT = 5;

mutex mtx_stanki;
condition_variable cv_stanki;
atomic<int> busy_stanki_count{ 0 };

void worker_job(int id) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(1, 3); // 1-3 сек

    {
        unique_lock<mutex> lock(mtx_stanki);
        // Ждем, пока освободится хотя бы один из 3 станков
        cv_stanki.wait(lock, [] { return busy_stanki_count < MAX_STANKI; });

        busy_stanki_count++;
        log_msg("Рабочий [" + to_string(id) + "] ЗАНЯЛ станок. Занято станков: " + to_string(busy_stanki_count.load()));
    }

    // Работа на станке
    int work_duration = dis(gen);
    this_thread::sleep_for(chrono::seconds(work_duration));

    {
        lock_guard<mutex> lock(mtx_stanki);
        busy_stanki_count--;
        log_msg("Рабочий [" + to_string(id) + "] ЗАКОНЧИЛ работу (" + to_string(work_duration) + " сек). Свободно станков: " + to_string(MAX_STANKI - busy_stanki_count.load()));
    }

    cv_stanki.notify_one();
    }

    void start_task1() {
    cout << "=== ЗАДАЧА 1: УПРАВЛЕНИЕ СТАНКАМИ ===" << endl;
    vector<thread> threads;
    for (int i = 1; i <= WORKERS_COUNT; ++i) {
        threads.push_back(thread(worker_job, i));
    }
    for (auto& t : threads) t.join();
    cout << "=== ЗАДАЧА 1 ЗАВЕРШЕНА ===\n" << endl;
    }


    // --- Задача 2: Заготовки и машины (Семафоры) ---

    const int TOTAL_ZAGOTOVOK = 10;
    const int MACHINES_LIMIT = 3;

    // Семафор на 3 машины (требует C++20)
    counting_semaphore<MACHINES_LIMIT> sem_machines(MACHINES_LIMIT);
    atomic<int> zagotovka_idx{ 0 };

    void machine_job(int worker_id) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(1, 2); // 1-2 сек

    while (true) {
        int current = ++zagotovka_idx;
        if (current > TOTAL_ZAGOTOVOK) break;

        log_msg("Рабочий #" + to_string(worker_id) + " взял заготовку " + to_string(current));

        sem_machines.acquire(); // Занимаем машину

        int p_time = dis(gen);
        log_msg("Машина обрабатывает заготовку " + to_string(current) + " (" + to_string(p_time) + " сек)...");
        this_thread::sleep_for(chrono::seconds(p_time));
        
        log_msg("Заготовка " + to_string(current) + " ГОТОВА и возвращена на склад.");

        sem_machines.release(); // Освобождаем машину
    }
}

void start_task2() {
    cout << "=== ЗАДАЧА 2: ОБРАБОТКА ЗАГОТОВОК ===" << endl;
    zagotovka_idx = 0;
    vector<thread> workers;
    for (int i = 1; i <= 3; ++i) { 
        workers.push_back(thread(machine_job, i));
    }
    for (auto& w : workers) w.join();
    cout << "=== ЗАДАЧА 2 ЗАВЕРШЕНА ===" << endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    start_task1();
    cout << "---------------------------------------" << endl;
    start_task2();

    cout << "\nНажмите Enter, чтобы выйти...";
    cin.get();
    return 0;
}
