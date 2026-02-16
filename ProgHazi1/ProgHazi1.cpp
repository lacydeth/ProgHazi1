#include <iostream>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/sysinfo.h>
#endif

void cpu_stresser(std::atomic<bool>& running) {
    double x = 1.5;
    while (running) {
        x = std::sin(x) * std::tan(x);
    }
}

unsigned long long getTotalSystemMemory() {
#ifdef _WIN32
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    GlobalMemoryStatusEx(&status);
    return status.ullTotalPhys;
#else
    struct sysinfo si;
    sysinfo(&si);
    return (unsigned long long)si.totalram * si.mem_unit;
#endif
}

int main() {
    std::atomic<bool> running(true);
    unsigned int num_threads = std::thread::hardware_concurrency();
    std::vector<std::thread> threads;

    unsigned long long totalRAM = getTotalSystemMemory();
    std::cout << "Rendszer RAM: " << totalRAM / (1024 * 1024) << " MB" << std::endl;
    std::cout << "Inditas: " << num_threads << " CPU szalon (matek muveletekkel)..." << std::endl;

    for (unsigned int i = 0; i < num_threads; ++i) {
        threads.emplace_back(cpu_stresser, std::ref(running));
    }

    std::vector<char*> memory_blocks;
    unsigned long long currentAllocated = 0;
    size_t blockSize = 1000 * 1024 * 1024; 

    std::cout << "RAM feltoltese a fizikai limitig..." << std::endl;

    try {
        while (currentAllocated + blockSize < totalRAM) {
            char* block = new char[blockSize];

            for (size_t i = 0; i < blockSize; i += 4096) {
                block[i] = (char)(i % 1000);
            }

            memory_blocks.push_back(block);
            currentAllocated += blockSize;
            std::cout << "Lefoglalva: " << currentAllocated / (1024 * 1024) << " MB / "
                << totalRAM / (1024 * 1024) << " MB\r" << std::flush;

            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        std::cout << "\nElertuk a fizikai RAM hatarat. CPU 100%-on marad." << std::endl;
    }
    catch (const std::bad_alloc&) {
        std::cout << "\nAz OS hamarabb megallitott minket, mint a fizikai limit." << std::endl;
    }

    std::cout << "\n--- TESZT FUT ---" << std::endl;
    std::cout << "Nyomj Entert a leallitashoz!" << std::endl;
    std::cin.get();

    std::cout << "Leallitas es takaritas..." << std::endl;
    running = false;
    for (auto& t : threads) {
        t.join();
    }

    for (char* b : memory_blocks) {
        delete[] b;
    }

    return 0;
}