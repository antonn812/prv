#include <iostream>
#include <vector>
#include <ctime>
#include <algorithm>
#include <windows.h>
#include <boost/thread.hpp>

using namespace std;

// Простая сортировка (один поток)
void sort_single(vector<int>& a) {
    sort(a.begin(), a.end());
}

// Сортировка куска массива
void sort_part(vector<int>& a, int left, int right) {
    sort(a.begin() + left, a.begin() + right);
}

// Параллельная сортировка через Boost
void sort_parallel(vector<int>& a, int n_threads) {
    vector<boost::thread*> ths;
    int n = a.size();
    int sz = n / n_threads;

    for (int i = 0; i < n_threads; i++) {
        int start = i * sz;
        int end;
        if (i == n_threads - 1) end = n;
        else end = (i + 1) * sz;
        
        // Создаем поток старым добрым способом через указатель
        ths.push_back(new boost::thread(sort_part, boost::ref(a), start, end));
    }

    for (int i = 0; i < (int)ths.size(); i++) {
        ths[i]->join();
        delete ths[i]; // Чистим память
    }

    // Сливаем части массива
    int mid = sz;
    for (int i = 1; i < n_threads; i++) {
        int next_end;
        if (i == n_threads - 1) next_end = n;
        else next_end = (i + 1) * sz;
        
        inplace_merge(a.begin(), a.begin() + mid, a.begin() + next_end);
        mid = next_end;
    }
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    
    srand(time(0));

    int n = 1000000;
    int n_threads = 4;

    cout << "Размер: " << n << ", потоков: " << n_threads << endl;

    vector<int> a1(n);
    for (int i = 0; i < n; i++) a1[i] = rand() % 10000;
    vector<int> a2 = a1;

    clock_t t1 = clock();
    sort_single(a1);
    clock_t t2 = clock();
    double time1 = (double)(t2 - t1) / CLOCKS_PER_SEC;
    cout << "Обычная сортировка: " << time1 << " сек." << endl;

    clock_t t3 = clock();
    sort_parallel(a2, n_threads);
    clock_t t4 = clock();
    double time2 = (double)(t4 - t3) / CLOCKS_PER_SEC;
    cout << "Параллельная сортировка: " << time2 << " сек." << endl;

    cout << "Быстрее в " << time1 / time2 << " раз" << endl;

    return 0;
}