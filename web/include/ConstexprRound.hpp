// Force-included for src/SoundManager.cpp only. GCC lets std::round initialise
// a constexpr variable; clang doesn't, so give it a version that can.
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <SFML/Audio.hpp>

namespace std
{
constexpr double kuet_constexpr_round(double value) 
{
    return static_cast<double>(static_cast<long long>(value < 0 ? value - 0.5 : value + 0.5));
}
}
#define round kuet_constexpr_round
