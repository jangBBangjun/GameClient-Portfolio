#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
constexpr std::size_t MiB = 1024 * 1024;

struct Landing {
    std::string status;
    int y;
    bool supported;
};

void landingDemo() {
    constexpr int planTime = 10;
    constexpr int commitTime = 21; // Tick 2, after processing its terrain events.
    constexpr int nextTickTime = 30;
    struct Test {
        const char* name;
        int destroyedAt;
        bool fallback;
        const char* expected;
    };
    const std::array<Test,6> tests{{
        {"stable", 100, true, "land"},
        {"removed_before_plan", 9, true, "recover"},
        {"removed_after_plan", 15, true, "recover"},
        {"removed_same_tick_before_commit", 20, true, "recover"},
        {"removed_after_commit", 22, true, "recover"},
        {"removed_without_fallback", 20, false, "cancel"},
    }};
    auto recover = [](bool fallback) {
        return fallback ? Landing{"recover", 0, true} : Landing{"cancel", 12, true};
    };
    std::cout << "scenario,policy,status,y,supported,pass\n";
    int legacyFailures = 0;
    int revisedFailures = 0;
    for (const auto& test : tests) {
        const auto hasPlatform = [&](int t) { return t < test.destroyedAt; };
        // Without support validation, a stale plan still commits to platform height.
        Landing legacy = hasPlatform(planTime) ? Landing{"land", 8, true} : recover(test.fallback);
        if (legacy.status == "land" && !hasPlatform(nextTickTime)) {
            legacy.supported = false;
            constexpr int fallDistanceInTestWindow = 10;
            legacy.y -= fallDistanceInTestWindow;
        }
        Landing revised = hasPlatform(commitTime) ? Landing{"land", 8, true} : recover(test.fallback);
        if (revised.status == "land" && !hasPlatform(nextTickTime)) {
            revised = recover(test.fallback);
        }
        auto report = [&](const char* policy, const Landing& item) {
            const bool pass = item.supported && item.y >= 0 && item.status == test.expected;
            std::cout << test.name << ',' << policy << ',' << item.status << ','
                      << item.y << ',' << item.supported << ',' << pass << '\n';
            return !pass;
        };
        legacyFailures += report("legacy", legacy);
        revisedFailures += report("revalidate", revised);
    }
    if (legacyFailures != 4 || revisedFailures != 0) {
        throw std::runtime_error("Unexpected landing regression result");
    }
}

void makeFixture(const fs::path& directory) {
    fs::create_directories(directory);
    std::vector<char> block(MiB, 'R');
    for (int id = 0; id < 12; ++id) {
        std::ofstream file(directory / (std::to_string(id) + ".bin"), std::ios::binary | std::ios::trunc);
        for (int chunk = 0; chunk < 8; ++chunk) {
            file.write(block.data(), static_cast<std::streamsize>(block.size()));
        }
        if (!file) throw std::runtime_error("Could not write fixture");
    }
}

struct Cache {
    fs::path directory;
    std::size_t limit;
    std::array<std::vector<char>, 12> data;
    std::vector<int> order;
    std::size_t peak = 0;
    std::size_t readBytes = 0;
    int misses = 0;

    Cache(fs::path path, std::size_t capacity) : directory(std::move(path)), limit(capacity) {}

    void get(int id) {
        auto it = std::find(order.begin(), order.end(), id);
        if (it != order.end()) {
            order.erase(it);
        } else {
            if (order.size() == limit) {
                std::vector<char>().swap(data[order.front()]);
                order.erase(order.begin());
            }
            auto& bytes = data[id];
            bytes.resize(8 * MiB);
            std::ifstream file(directory / (std::to_string(id) + ".bin"), std::ios::binary);
            if (!file.read(bytes.data(), static_cast<std::streamsize>(bytes.size()))
                || bytes.front() != 'R' || bytes.back() != 'R') {
                throw std::runtime_error("Bad fixture read");
            }
            peak = std::max(peak, (order.size() + 1) * bytes.size());
            readBytes += bytes.size();
            ++misses;
        }
        order.push_back(id);
    }
};

void loadingDemo(const fs::path& directory) {
    auto ms = [](Clock::time_point start) {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    };
    if (fs::exists(directory)) throw std::runtime_error("Fixture path must be new");
    makeFixture(directory);
    // Read the whole fixture once to standardize a warm filesystem-cache experiment.
    { Cache warm(directory, 2); for (int id = 0; id < 12; ++id) warm.get(id); }
    std::cout << "run,policy,startup_ms,transition_ms,first_entry_ms,repeat_entry_ms,"
                 "walk_misses,peak_payload_mib,total_read_mib\n";
    const std::array<const char*,3> policies{"preload","demand","prefetch"};
    for (int run = 0; run < 15; ++run) {
        for (int step = 0; step < 3; ++step) {
            const int policy = (run + step) % 3;
            Cache cache(directory, policy == 0 ? 12 : 3);
            auto start = Clock::now();
            if (policy == 0) for (int id = 0; id < 12; ++id) cache.get(id);
            const auto startup = ms(start);
            start = Clock::now();
            if (policy == 2) cache.get(0);
            const auto transition = ms(start);
            const int beforeWalk = cache.misses;
            start = Clock::now();
            cache.get(0);
            const auto first = ms(start);
            for (const int id : {1, 2, 3, 4, 5}) cache.get(id);
            start = Clock::now();
            cache.get(0);
            const auto repeat = ms(start);
            std::cout << run + 1 << ',' << policies[policy] << ',' << std::fixed
                      << std::setprecision(6) << startup << ',' << transition << ','
                      << first << ',' << repeat << ',' << cache.misses - beforeWalk << ','
                      << cache.peak / MiB << ',' << cache.readBytes / MiB << '\n';
        }
    }
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "landing") landingDemo();
        else if (argc == 3 && std::string(argv[1]) == "loading") loadingDemo(argv[2]);
        else throw std::runtime_error("Usage: demo landing | demo loading NEW_DIRECTORY");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
