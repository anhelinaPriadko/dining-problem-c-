#include <iostream>
#include <vector>
#include <thread>
#include <mutex>
#include <semaphore>
#include <chrono>
#include <random>
#include <memory>

// Number of philosophers (and forks)
constexpr int N = 5;

enum class State { THINKING, HUNGRY, EATING };

class DiningPhilosophers {
private:
    std::vector<State> state;
    std::mutex critical_region_mtx; // Protects state changes
    std::mutex output_mtx;          // Synchronizes console output

    // Semaphores for each philosopher to wait for forks
    std::vector<std::unique_ptr<std::binary_semaphore>> can_eat;

    int left(int i) { return (i + N - 1) % N; }
    int right(int i) { return (i + 1) % N; }

    void test(int i) {
        // Condition: philosopher is hungry AND neighbors are not eating
        if (state[i] == State::HUNGRY &&
            state[left(i)] != State::EATING &&
            state[right(i)] != State::EATING) {

            state[i] = State::EATING;
            can_eat[i]->release(); // Signal that philosopher i can start eating
        }
    }

    void log(int i, const std::string& msg, const std::string& prefix = "") {
        std::lock_guard<std::mutex> lock(output_mtx);
        std::cout << prefix << "Philosopher " << i << " " << msg << std::endl;
    }

public:
    DiningPhilosophers(int n) : state(n, State::THINKING) {
        for (int i = 0; i < n; ++i) {
            can_eat.push_back(std::make_unique<std::binary_semaphore>(0));
        }
    }

    void take_forks(int i) {
        {
            std::lock_guard<std::mutex> lock(critical_region_mtx);
            state[i] = State::HUNGRY;
            log(i, "is HUNGRY", "\t");
            test(i); // Try to acquire forks immediately
        }
        can_eat[i]->acquire(); // Wait if forks are not available
    }

    void put_forks(int i) {
        std::lock_guard<std::mutex> lock(critical_region_mtx);
        state[i] = State::THINKING;
        log(i, "is THINKING");

        // After putting down forks, check if neighbors can now eat
        test(left(i));
        test(right(i));
    }
};

// Global-ish logging for the eating action to maintain clean output
void log_eating(int i) {
    static std::mutex m;
    std::lock_guard<std::mutex> l(m);
    std::cout << "\t\t[!] Philosopher " << i << " IS EATING" << std::endl;
}

void philosopher_life(int id, DiningPhilosophers& table) {
    std::default_random_engine gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(500, 1500);

    while (true) {
        // Thinking period
        std::this_thread::sleep_for(std::chrono::milliseconds(dist(gen)));

        table.take_forks(id);

        // Eating period
        log_eating(id);
        std::this_thread::sleep_for(std::chrono::milliseconds(dist(gen)));

        table.put_forks(id);
    }
}

int main() {
    DiningPhilosophers table(N);
    std::vector<std::jthread> philosophers;

    std::cout << "=== Dining Philosophers Simulation Started ===" << std::endl;
    std::cout << "Number of philosophers: " << N << std::endl;
    std::cout << "----------------------------------------------" << std::endl;

    for (int i = 0; i < N; ++i) {
        // Using jthread (C++20) which handles join() automatically
        philosophers.emplace_back(philosopher_life, i, std::ref(table));
    }

    // The main thread will stay here while jthreads are running
    return 0;
}