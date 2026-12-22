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

#define SC_ST static_cast<size_t>
#define SC_PD static_cast<ptrdiff_t>
#define SC_FL static_cast<float>
#define SC_DB static_cast<double>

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
*   Common number exception testing.
*/

template<typename T>
inline bool is_finite(T value){
    return isfinite(value);
}

template<typename T, typename U>
inline bool is_finite(T value_x, U value_y){
    return isfinite(value_x) 
        && isfinite(value_y);
}

template<typename T>
inline bool is_finite_positive(T value){
    return isfinite(value) 
        && value >= 0.0f;
}

template<typename T>
inline bool is_finite_positive(T value_x, T value_y){
    return isfinite(value_x) 
        && value_x >= 0.0f 
        && isfinite(value_y) 
        && value_y >= 0.0f;
}

template<typename T, typename U>
inline bool is_finite_positive(T value_x, U value_y){
    return isfinite(value_x) 
        && value_x >= 0.0f 
        && isfinite(value_y) 
        && value_y >= 0.0f;
}

template<typename T>
inline bool is_finite_abs(T value){
    return isfinite(value) 
        && abs(value) <= numeric_limits<T>::max();
}

template<typename T, typename U>
inline bool is_finite_abs(T value_x, U value_y){
    return isfinite(value_x) 
        && isfinite(value_y) 
        && abs(value_x) <= numeric_limits<T>::max() 
        && abs(value_y) <= numeric_limits<U>::max();
}

template<typename T>
inline bool is_finite_abs(T value_x, T value_y, T value_z){
    return isfinite(value_x) 
        && isfinite(value_y) 
        && isfinite(value_z) 
        && abs(value_x) <= numeric_limits<T>::max() 
        && abs(value_y) <= numeric_limits<T>::max() 
        && abs(value_z) <= numeric_limits<T>::max();
}

template<typename T>
inline bool is_finite_abs(T value_x, T value_y, T value_z, T value_w){
    return isfinite(value_x) 
        && isfinite(value_y) 
        && isfinite(value_z) 
        && isfinite(value_w) 
        && abs(value_x) <= numeric_limits<T>::max() 
        && abs(value_y) <= numeric_limits<T>::max() 
        && abs(value_z) <= numeric_limits<T>::max() 
        && abs(value_w) <= numeric_limits<T>::max();
}

template<typename T>
inline bool is_finite(complex<T> value){
    return isfinite(value.real()) 
        && isfinite(value.imag());
}

template<typename T>
inline bool is_finite_abs(complex<T> value){
    return isfinite(value.real()) 
        && isfinite(value.imag())
        && abs(value.real()) <= numeric_limits<T>::max()
        && abs(value.imag()) <= numeric_limits<T>::max();
}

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