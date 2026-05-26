#include <iostream>
#include <thread>
#include <queue>
#include <random>
#include <semaphore>
#include <chrono>
#include <vector>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <functional>
#include <Windows.h>

std::mutex outMutex;

struct Task {
    int id;
    int priority; 
    int delay;  
    bool is_critical;

    bool operator<(const Task& other) const {
        if (priority == other.priority) return !is_critical && other.is_critical;
        return priority > other.priority; 
    }
};

class QuantumProcessor {
public:
    void run() {
        while (true) {
            std::function<void()> task_func;
            {
                std::unique_lock<std::mutex> lock(m);
                cv.wait(lock, [this] { return !tasks.empty(); });
                task_func = tasks.front();
                tasks.pop();
            }
            task_func();
        }
    }

    void addTask(Task t, std::function<void()> callback) {
        std::lock_guard<std::mutex> lock(m);
        tasks.push([t, callback]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(t.delay));
            callback();
        });
        cv.notify_one();
    }

private:
    std::queue<std::function<void()>> tasks;
    std::mutex m;
    std::condition_variable cv;
};

class QuantumClaster {
public:
    QuantumClaster(int n) : cs(n), initial_n(n) {
        serverNumbers = n;
        for (int i = 0; i < n; i++) {
            auto proc = std::make_shared<QuantumProcessor>();
            std::thread t(&QuantumProcessor::run, proc);
            t.detach();
            processors.push(proc);
        }
        std::thread st(&QuantumClaster::countStat, this);
        st.detach();
    }

    void run() {
        while (true) {
            Task t;
            {
                std::unique_lock<std::mutex> lock(qMutex);
                qcv.wait(lock, [this] { return !q.empty(); });
                t = q.top();
                q.pop();
            }

            if (t.delay > 1200 && !t.is_critical) {
                {
                    std::lock_guard<std::mutex> lock(outMutex);
                    std::cout << "[Квант] Задача " << t.id << " слишком длинная. Разделение..." << std::endl;
                }
                addTask({ t.id * 100 + 1, t.priority, t.delay / 2, false });
                addTask({ t.id * 100 + 2, t.priority, t.delay / 2, false });
                continue;
            }

            {
                std::lock_guard<std::mutex> lock(outMutex);
                std::cout << "[Квант] Запущена задача " << t.id << " приор: " << t.priority << " задержка: " << t.delay << std::endl;
            }

            cs.acquire();
            used.fetch_add(1);

            std::shared_ptr<QuantumProcessor> proc;
            {
                std::lock_guard<std::mutex> lock(procMutex);
                proc = processors.front();
                processors.pop();
            }

            proc->addTask(t, [proc, this, t] {
                {
                    std::lock_guard<std::mutex> lock(procMutex);
                    processors.push(proc);
                }
                cs.release();
                used.fetch_sub(1);
                std::lock_guard<std::mutex> lock(outMutex);
                std::cout << "[Квант] Завершена задача " << t.id << std::endl;
            });
        }
    }

    void addTask(const Task& task) {
        std::lock_guard<std::mutex> lock(qMutex);
        q.push(task);
        qcv.notify_one();
    }

    void countStat() {
        while (true) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000))
            if (rand() % 10 > 8 && serverNumbers > 1) {
                std::lock_guard<std::mutex> lock(outMutex);
                std::cout << "!!! СБОЙ ПРОЦЕССОРА !!!" << std::endl;
                cs.acquire(); 
                serverNumbers.fetch_sub(1);
            }
        }
    }

private:
    std::priority_queue<Task> q;
    std::queue<std::shared_ptr<QuantumProcessor>> processors;
    std::counting_semaphore<100> cs; 
    std::mutex qMutex;
    std::mutex procMutex;
    std::condition_variable qcv;
    std::atomic<size_t> used{ 0 };
    std::atomic<size_t> serverNumbers;
    int initial_n;
};

void run_task2_grid();

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    setlocale(LC_ALL, ".UTF8");

    std::cout << "=== ЗАДАЧА 1: Квантовый кластер ===\n";
    QuantumClaster claster(4); 

    std::thread runThread(&QuantumClaster::run, &claster);
    runThread.detach();

    for (int i = 1; i <= 10; i++) {
        claster.addTask({ i, rand() % 5 + 1, (rand() % 10 + 5) * 100, i % 5 == 0 });
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    std::this_thread::sleep_for(std::chrono::seconds(5));
    
    std::cout << "\n=== ЗАДАЧА 2: Мониторинг энергосети ===\n";
    run_task2_grid();

    std::cout << "\nНажмите Enter для выхода...";
    std::cin.get();
    return 0;
}
