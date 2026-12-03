#include "mm/checked.hpp"
#include "mm/todo.hpp"
#include <stdint.h>
#include <limits>

namespace mm {
    std::optional<std::size_t> checked_add(std::size_t a, std::size_t b) { 
        if (b > std::numeric_limits<std::size_t>::max() - a){
            return std::nullopt;
        };
        
        return a + b; 
    }
    std::optional<std::size_t> checked_sub(std::size_t a, std::size_t b) { 

        if (a < b){
            return std::nullopt;
        };

        return a - b;
    }

    std::optional<std::size_t> checked_mul(std::size_t a, std::size_t b) { 

        if (b == 0){
            return 0;
        };

        if (a > std::numeric_limits<std::size_t>::max() / b){
            return std::nullopt;
        };

        return a * b;
    }

    int midpoint(int a, int b) { 
       unsigned int gap = (unsigned int)b - (unsigned int)a;
       return a + (int)(gap / 2);
    };

    bool less_su(std::int64_t a, std::uint64_t b) {
        if (a < 0){
            return true;
        }

        return (uint64_t)a < b;
    }
}
