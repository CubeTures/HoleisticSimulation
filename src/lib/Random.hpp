#pragma once

#include <random>
class Random {
  private:
    inline static Random *instance = nullptr;
    std::mt19937 _gen;

  public:
    Random() : _gen(std::random_device()()) {
    }

    static std::mt19937 &gen() {
        if (instance == nullptr) {
            instance = new Random();
        }

        return instance->_gen;
    }
};