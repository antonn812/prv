#include <iostream>
#include <thread>
#include <queue>
#include <random>
#include <chrono>
#include <vector>
#include <mutex>
#include <atomic>
#include <condition_variable>

/**
 * Лабораторная работа №2 - Вариант 4
 * ЗАДАЧА 2: Адаптивная система мониторинга энергосети (Серверная часть)
 */

extern std::mutex output_mutex; // Использование мьютекса из основного файла

struct GridData {
    int station_id;
    int priority; // 1 (Высокий) - 5 (Низкий)
    int value;
    bool is_emergency;
};

struct CompareGridData {
    bool operator()(const GridData& d1, const GridData& d2) {
        if (d1.is_emergency != d2.is_emergency) return !d1.is_emergency;
        return d1.priority > d2.priority;
    }
};

std::priority_queue<GridData, std::vector<GridData>, CompareGridData> grid_queue;
std::mutex grid_mutex;
std::condition_variable grid_cv;
std::atomic<bool> grid_running{true};
std::atomic<int> current_load{0};

void monitoring_station(int id) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> prio_dis(1, 5);
    std::uniform_int_distribution<> val_dis(100, 999);
    std::uniform_int_distribution<> emergency_dis(1, 10);

    for (int i = 0; i < 5; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200 + (id * 30)));
        GridData data = {id, prio_dis(gen), val_dis(gen), emergency_dis(gen) > 8};
        
        {
            std::lock_guard<std::mutex> lock(grid_mutex);
            if (current_load > 8 && data.priority > 3 && !data.is_emergency) {
                std::lock_guard<std::mutex> out_lock(output_mutex);
                std::cout << "[Станция " << id << "] СБРОС данных (Нагрузка сервера: " << current_load << ")\n";
                continue;
            }
            grid_queue.push(data);
            current_load++;
        }
        grid_cv.notify_one();
    }
}

void server_handler(int handler_id) {
    while (grid_running || !grid_queue.empty()) {
        GridData data;
        {
            std::unique_lock<std::mutex> lock(grid_mutex);
            grid_cv.wait_for(lock, std::chrono::milliseconds(500), [] { return !grid_queue.empty() || !grid_running; });
            
            if (grid_queue.empty()) {
                if (!grid_running) break;
                continue;
            }
            
            data = grid_queue.top();
            grid_queue.pop();
        }

        {
            std::lock_guard<std::mutex> lock(output_mutex);
            std::cout << "[СЕРВЕР: Обработчик " << handler_id << "] Данные от станции " << data.station_id 
                      << " (Приор: " << data.priority << (data.is_emergency ? ", ЭКСТРЕННО!" : "") << ")\n";
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(400));
        current_load--;
    }
}

void run_task2_grid() {
    std::cout << "=== ЗАДАЧА 2: Сервер мониторинга энергосети ===\n";
    grid_running = true;
    current_load = 0;

    std::vector<std::thread> stations;
    for (int i = 1; i <= 10; ++i) stations.emplace_back(monitoring_station, i);

    std::vector<std::thread> handlers;
    handlers.emplace_back(server_handler, 1); 

    std::atomic<bool> adapter_active{true};
    std::thread adapter([&]() {
        bool extra_active = false;
        while (adapter_active) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (current_load > 8 && !extra_active) {
                {
                    std::lock_guard<std::mutex> lock(output_mutex);
                    std::cout << "\n[Адаптер] Высокая нагрузка (" << current_load << "). Активация доп. сервера...\n\n";
                }
                handlers.emplace_back(server_handler, 2);
                extra_active = true;
            }
        }
    });

    for (auto& s : stations) s.join();
    
    while (!grid_queue.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    grid_running = false;
    adapter_active = false;
    grid_cv.notify_all();

    for (auto& h : handlers) h.join();
    adapter.join();
    std::cout << "Задача 2 завершена.\n";
}
