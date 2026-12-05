#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>
#include <functional>

// Kuka uvolili
//const int gluttony = 100;
//const int efficiency_factor = 1;

// Kuk ne poluchil zarplatu
//const int gluttony = 10;
//const int efficiency_factor = 15;

// Kuk uvolilsya sam
const int gluttony = 1;
 const int efficiency_factor = 1;

class MyMutex {
private:
    std::atomic<bool> locked = false;

public:
    void lock() {
        bool expected = false;
        while (!locked.compare_exchange_weak(expected, true)) {
            expected = false;
            std::this_thread::yield();
        }
    }

    void unlock() {
        locked.store(false);
    }
};

int dish1 = 3000;
int dish2 = 3000;
int dish3 = 3000;

int eaten1 = 0;
int eaten2 = 0;
int eaten3 = 0;

bool ate1 = false;
bool ate2 = false;
bool ate3 = false;

bool cooked = false;
bool stop = false;

int finished = 0;
int result = 0;

MyMutex m;

void Fatso(int& dish, int& eaten, bool& ate) {
    while (true) {
        m.lock();

        if (stop) {
            m.unlock();
            return;
        }

        if (!cooked || ate) {
            m.unlock();
            std::this_thread::yield();
            continue;
        }

        if (eaten > 10000) {
            ate = true;
            finished++;
            m.unlock();
            std::this_thread::yield();
            continue;
        }

        if (dish < gluttony) {
            result = 1;
            stop = true;
            m.unlock();
            return;
        }

        dish -= gluttony;
        eaten += gluttony;

        ate = true;
        finished++;

        m.unlock();
        std::this_thread::yield();
    }
}

void Cook() {
    auto start = std::chrono::steady_clock::now();

    while (true) {
        m.lock();

        if (stop) {
            m.unlock();
            return;
        }

        if (std::chrono::steady_clock::now() - start >= std::chrono::seconds(5)) {
            result = 3;
            stop = true;
            m.unlock();
            return;
        }

        if (eaten1 <= 10000) {
            dish1 += efficiency_factor;
        }
        if (eaten2 <= 10000) {
            dish2 += efficiency_factor;
        }
        if (eaten3 <= 10000) {
            dish3 += efficiency_factor;
        }

        cooked = true;
        m.unlock();

        while (true) {
            m.lock();

            if (stop) {
                m.unlock();
                return;
            }

            if (finished == 3) {
                if (eaten1 > 10000 && eaten2 > 10000 && eaten3 > 10000) {
                    result = 2;
                    stop = true;
                    m.unlock();
                    return;
                }

                cooked = false;
                finished = 0;

                ate1 = false;
                ate2 = false;
                ate3 = false;

                m.unlock();
                break;
            }

            m.unlock();
            std::this_thread::yield();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

int main() {
    std::cout << "gluttony = " << gluttony << std::endl;
    std::cout << "efficiency_factor = " << efficiency_factor << std::endl;
    std::cout << std::endl;

    std::thread fatso1(Fatso, std::ref(dish1), std::ref(eaten1), std::ref(ate1));
    std::thread fatso2(Fatso, std::ref(dish2), std::ref(eaten2), std::ref(ate2));
    std::thread fatso3(Fatso, std::ref(dish3), std::ref(eaten3), std::ref(ate3));
    std::thread cook(Cook);

    cook.join();

    fatso1.join();
    fatso2.join();
    fatso3.join();

    if (result == 1) {
        std::cout << "Kuka uvolili" << std::endl;
    } else if (result == 2) {
        std::cout << "Kuk ne poluchil zarplatu" << std::endl;
    } else if (result == 3) {
        std::cout << "Kuk uvolilsya sam" << std::endl;
    }

    std::cout << std::endl;

    std::cout << "Tolstyak 1: syel " << eaten1 << ", ostalos " << dish1 << std::endl;
    std::cout << "Tolstyak 2: syel " << eaten2 << ", ostalos " << dish2 << std::endl;
    std::cout << "Tolstyak 3: syel " << eaten3 << ", ostalos " << dish3 << std::endl;

    return 0;
}
