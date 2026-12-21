/*
    * File:         common.hpp

    * Author:       Tomáš Vlach
    * Login:        xvlach24
    * Email:        xvlach24@stud.fit.vut.cz

    * Description:  TODO
*/

#pragma once

#include <chrono>
#include <string>
#include <stdexcept>
#include <unordered_map>
#include <complex>

#include "common/structs.hpp"

using namespace std;

using ComplexFloat = complex<float>;
using ComplexDouble = complex<double>;

constexpr double pi = 3.14159265358979323846;

/*
*   Class keeping track of chrono timing clocks.
*/
class ChronoTimer {
public:
    using Clock = chrono::steady_clock;
    using Duration = chrono::duration<double, milli>;
    
    unordered_map<string, Clock::time_point> timers;

    void start(const string& name)
    {
        if (name.empty())
            throw invalid_argument("ChronoTimer name cannot be empty");
        if (timers.find(name) != timers.end())
            throw logic_error("ChronoTimer already running: " + name);

        timers.emplace(name, Clock::now());
    }

    double stop(const string& name)
    {
        const auto timer = timers.find(name);
        if (timer == timers.end())
            throw logic_error("ChronoTimer is not running: " + name);

        const Duration elapsed = Clock::now() - timer->second;
        timers.erase(timer);
        return elapsed.count();
    }
};

/*
*   Basic not implemented exception.
*/
class NotImplemented : public logic_error
{
public:
    NotImplemented(string func) : logic_error("Function " + func + " not yet implemented") { };
};

string insert_filename_suffix(const std::string& filename, const std::string& suffix);

bool check_power_two(size_t value);