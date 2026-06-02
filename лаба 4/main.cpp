#include <sycl/sycl.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <chrono>

using namespace std;

void run_task1() {
    cout << "--- Задача 1: Возведение в степень ---" << endl;

    int sz = 500000;
    vector<float> masA(sz);
    vector<float> cpu_res(sz);
    vector<float> gpu_res(sz);
    float p = 0.5f; // степень (корень)

    // заполняем начальный массив
    for (int i = 0; i < sz; i++) {
        masA[i] = (float)(i + 1) * 1.5f;
    }

    // --- CPU версия ---
    auto start_cpu = chrono::high_resolution_clock::now();
    for (int i = 0; i < sz; i++) {
        cpu_res[i] = pow(masA[i], p);
    }
    auto end_cpu = chrono::high_resolution_clock::now();
    chrono::duration<double> time_cpu = end_cpu - start_cpu;

    // --- GPU (SYCL) версия ---
    auto start_gpu = chrono::high_resolution_clock::now();
    try {
        // очередь, выбираем дефолтное устройство
        sycl::queue q(sycl::default_selector_v);

        // создаем одномерные буферы
        sycl::buffer<float, 1> bufA(masA.data(), sycl::range<1>(sz));
        sycl::buffer<float, 1> bufRes(gpu_res.data(), sycl::range<1>(sz));

        q.submit([&](sycl::handler& h) {
            auto accA = bufA.get_access<sycl::access::mode::read>(h);
            auto accRes = bufRes.get_access<sycl::access::mode::write>(h);

            h.parallel_for(sycl::range<1>(sz), [=](sycl::id<1> i) {
                accRes[i] = sycl::pow(accA[i], p);
                });
            });
        q.wait(); // ждем завершения
    }
    catch (sycl::exception const& e) {
        cout << "Ошибка SYCL: " << e.what() << endl;
    }
    auto end_gpu = chrono::high_resolution_clock::now();
    chrono::duration<double> time_gpu = end_gpu - start_gpu;

    // Проверка результатов (с учетом погрешности float)
    bool ok = true;
    for (int i = 0; i < sz; i++) {
        // Допускаем небольшую разницу в вычислениях между CPU и GPU
        if (std::fabs(cpu_res[i] - gpu_res[i]) > 1e-2) {
            ok = false;
            break;
        }
    }

    if (ok) cout << "Результаты совпали!" << endl;
    else cout << "ОШИБКА: результаты разные!" << endl;

    cout << "Время CPU: " << time_cpu.count() << " сек" << endl;
    cout << "Время GPU: " << time_gpu.count() << " сек\n" << endl;
}

void run_task2() {
    cout << "--- Задача 2: Поворот изображения ---" << endl;

    int w = 512;
    int h = 512;
    // используем одномерные массивы для хранения 2D картинки
    vector<unsigned char> img(w * h);
    vector<unsigned char> cpu_rot(w * h);
    vector<unsigned char> gpu_rot(w * h);

    // заполняем случайными "пикселями"
    for (int i = 0; i < w * h; i++) {
        img[i] = rand() % 256;
    }

    // --- CPU версия ---
    auto start_cpu = chrono::high_resolution_clock::now();
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            cpu_rot[y * w + x] = img[(h - 1 - x) * w + y];
        }
    }
    auto end_cpu = chrono::high_resolution_clock::now();
    chrono::duration<double> time_cpu = end_cpu - start_cpu;

    // --- GPU (SYCL) версия ---
    auto start_gpu = chrono::high_resolution_clock::now();
    try {
        sycl::queue q(sycl::default_selector_v);

        // буферы сразу делаем двумерными для удобства индексации
        sycl::buffer<unsigned char, 2> bufImg(img.data(), sycl::range<2>(h, w));
        sycl::buffer<unsigned char, 2> bufRot(gpu_rot.data(), sycl::range<2>(h, w));

        q.submit([&](sycl::handler& hd) {
            auto accImg = bufImg.get_access<sycl::access::mode::read>(hd);
            auto accRot = bufRot.get_access<sycl::access::mode::write>(hd);

            // запускаем 2D сетку
            hd.parallel_for(sycl::range<2>(h, w), [=](sycl::id<2> idx) {
                int y = idx[0];
                int x = idx[1];
                accRot[y][x] = accImg[h - 1 - x][y];
                });
            });
        q.wait();
    }
    catch (sycl::exception const& e) {
        cout << "Ошибка SYCL: " << e.what() << endl;
    }
    auto end_gpu = chrono::high_resolution_clock::now();
    chrono::duration<double> time_gpu = end_gpu - start_gpu;

    // Проверка совпадения картинок
    bool ok = true;
    for (int i = 0; i < w * h; i++) {
        if (cpu_rot[i] != gpu_rot[i]) {
            ok = false;
            break;
        }
    }

    if (ok) cout << "Картинка повернута верно (совпало)!" << endl;
    else cout << "ОШИБКА: расхождение!" << endl;

    cout << "Время CPU: " << time_cpu.count() << " сек" << endl;
    cout << "Время GPU: " << time_gpu.count() << " сек" << endl;
}

int main() {

    run_task1();
    run_task2();

    return 0;
}