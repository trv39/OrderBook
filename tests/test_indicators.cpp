#include "indicators.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string& name) {
    std::cout << (ok ? "PASS " : "FAIL ") << name << '\n';
    if (!ok) {
        ++failures;
    }
}

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-9;
}

}

int main() {
    std::vector<double> line;
    for (int i = 0; i < 40; ++i) {
        line.push_back(100.0 + 2.0 * i);
    }
    const auto a = glsma(line, 30, 10.0);
    check(a.size() == line.size(), "output size matches input");
    check(std::isnan(a[28]), "no value before 30 closes");
    check(near(a[29], line[29]) && near(a[39], line[39]), "straight line is followed exactly");

    const auto b = glsma({0.0, 0.0, 3.0}, 3, 1.0);
    check(near(b[2], 2.799785652946), "weighted value matches numpy");

    std::vector<double> changed = line;
    changed[35] = 9999.0;
    const auto c = glsma(changed, 30, 10.0);
    check(near(a[34], c[34]), "future closes do not change past values");

    bool threw = false;
    try {
        glsma(line, 1, 10.0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "window below 2 is rejected");

    std::cout << "failures: " << failures << '\n';
    return failures == 0 ? 0 : 1;
}
