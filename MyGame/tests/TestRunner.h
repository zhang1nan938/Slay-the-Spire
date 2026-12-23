#pragma once

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace test {
struct Case {
    const char* name;
    void (*run)();
};
inline std::vector<Case>& cases() {
    static std::vector<Case> all;
    return all;
}
struct Register {
    Register(const char* name, void (*run)()) { cases().push_back({name, run}); }
};
inline int runAll() {
    int failed = 0;
    for (const auto& item : cases()) {
        try {
            item.run();
            std::cout << "[PASS] " << item.name << '\n';
        } catch (const std::exception& e) {
            ++failed;
            std::cerr << "[FAIL] " << item.name << " " << e.what() << '\n';
        } catch (...) {
            ++failed;
            std::cerr << "[FAIL] " << item.name << " unknown error\n";
        }
    }
    std::cout << cases().size() << " cases, " << failed << " failures\n";
    return failed == 0 && !cases().empty() ? 0 : 1;
}
}  // namespace test

#define TEST_CASE(name) \
    static void name(); \
    static ::test::Register register_##name(#name, &name); \
    static void name()
#define CHECK(condition) do { \
    if (!(condition)) throw std::runtime_error(std::string(__FILE__) + ":" + \
        std::to_string(__LINE__) + " " #condition); \
} while (false)
