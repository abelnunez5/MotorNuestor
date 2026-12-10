#include "UUID.h"

#include <random>

namespace {

    std::mt19937_64& Engine()
    {
        static std::mt19937_64 generator([] 
            {
            std::random_device rd;
            std::seed_seq seed{ rd(), rd(), rd(), rd() };
            return std::mt19937_64(seed);
            }());
        return generator;
    }

}

UUID UUIDGen::Generate()
{
    static std::uniform_int_distribution<UUID> distribution(1, UINT64_MAX);
    return distribution(Engine());
}