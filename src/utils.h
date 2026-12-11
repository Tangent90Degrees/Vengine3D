/**
 * Vengine utils.h
 * Created by Victor Liu on 12/11/26.
 */

#ifndef VENGINE3D_UTILS_H
#define VENGINE3D_UTILS_H
#include <functional>

namespace Vengine {
    template <typename T, typename... Rest>
    void hash_combine(std::size_t &seed, const T &v, const Rest &... rest) {
        seed = std::hash<T> {}(v) + 0x9E3779B9 + (seed << 6) + (seed >> 2);
        (hash_combine(seed, rest), ...);
    }
} // Vengine

#endif //VENGINE3D_UTILS_H
