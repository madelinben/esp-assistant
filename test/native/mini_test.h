#pragma once
// A tiny test harness so the core can be tested with just g++ (no framework to install).
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

struct TestCase { const char* name; std::function<void()> fn; };
inline std::vector<TestCase>& tests() { static std::vector<TestCase> t; return t; }
inline int& failures() { static int f = 0; return f; }
struct Register { Register(const char* n, std::function<void()> f) { tests().push_back({n, f}); } };

#define TEST(name) static void name(); static Register reg_##name(#name, name); static void name()
#define CHECK(cond) do { if (!(cond)) { std::printf("    FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); failures()++; } } while (0)
#define CHECK_NEAR(a, b, eps) do { double A = (a), B = (b); if (!(std::fabs(A - B) <= (eps))) { std::printf("    FAIL %s:%d  %s = %g, expected %g (+/- %g)\n", __FILE__, __LINE__, #a, A, B, (double)(eps)); failures()++; } } while (0)

inline int runAll() {
    int bad = 0;
    for (auto& t : tests()) {
        int before = failures();
        t.fn();
        std::printf("%s %s\n", failures() == before ? "ok  " : "FAIL", t.name);
        if (failures() != before) bad++;
    }
    std::printf("\n%zu tests, %d failed\n", tests().size(), bad);
    return bad ? 1 : 0;
}
