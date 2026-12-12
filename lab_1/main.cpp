#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <ctime>
#include <chrono>

using namespace std;

long long factorial10() {
    long long f = 1;
    for (int i = 2; i <= 10; ++i) f *= i;
    return f;
}

mutex mtx;

void Func(string name) {
    const int N = 5000000;
    long long sum = 0;
    for (int i = 0; i < N; ++i) {
        sum += factorial10();
    }
    lock_guard<mutex> lock(mtx);
    cout << name << " sum = " << sum << endl;
}

int main() {

/*
    // Пункт 1.1

    string s = "01234";
    for (unsigned int i = s.size() - 1; i >= 0; i--) {
        cout << s[i] << endl;
    }
*/


   /*  
    // Пункт 1.2

    const int N = 10000000;
    long long sum = 0;
    clock_t start = clock();
    for (int i = 0; i < N; ++i) {
        sum += factorial10();
    }
    clock_t end = clock();
    double seconds = double(end - start) / CLOCKS_PER_SEC;
    cout << "Sum = " << sum << endl;
    cout << "Time = " << seconds << " seconds" << endl;
      */


    // Пункт 1.3
   
    cout << "Parallel run:" << endl;
    auto start_par = chrono::high_resolution_clock::now();
    thread t1(Func, "t1");
    thread t2(Func, "t2");
    t1.join();
    t2.join();
    auto end_par = chrono::high_resolution_clock::now();
    chrono::duration<double> dur_par = end_par - start_par;
    cout << "Parallel time: " << dur_par.count() << " s" << endl;

    cout << "\nSequential run:" << endl;
    auto start_seq = chrono::high_resolution_clock::now();
    Func("seq1");
    Func("seq2");
    auto end_seq = chrono::high_resolution_clock::now();
    chrono::duration<double> dur_seq = end_seq - start_seq;
    cout << "Sequential time: " << dur_seq.count() << " s" << endl;
   
    system("pause");
    return 0;
  
}