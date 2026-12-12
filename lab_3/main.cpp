#include <iostream>
#include <thread>
#include <mutex>
#include <string>

std::mutex m;
int coins = 5;
int Bob_coins = 0;
int Tom_coins = 0;

void coin_sharing(std::string name, int& thief_coins, int& companion_coins)
{
    while (true)
    {
        m.lock();

        if (coins == 0 || (coins == 1 && thief_coins == companion_coins))
        {
            m.unlock();
            break;
        }

        if (thief_coins <= companion_coins)
        {
            coins--;
            thief_coins++;

            if (name == "Bob") {
                std::cout << thief_coins << "\t" << companion_coins << "\t" << coins << std::endl;
            }
            else {
                std::cout << companion_coins << "\t" << thief_coins << "\t" << coins << std::endl;
            }

            m.unlock();
        }
        else
        {
            m.unlock();
            std::this_thread::yield();
        }
    }
}

int main()
{
    std::cout << "Bob\tTom\tLeft" << std::endl;

    std::thread thread1(coin_sharing, "Bob", std::ref(Bob_coins), std::ref(Tom_coins));
    std::thread thread2(coin_sharing, "Tom", std::ref(Tom_coins), std::ref(Bob_coins));

    thread1.join();
    thread2.join();

    std::cout << " " << std::endl;
    std::cout << "Final: Bob = " << Bob_coins << ", Tom = " << Tom_coins << ", Dead man = " << coins << std::endl;

    system("pause");
    return 0;
}