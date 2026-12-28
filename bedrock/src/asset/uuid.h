#pragma once
#include<cstdint>
#include <functional>
#include <random>

namespace brk {

    struct UUid {
        uint64_t high = 0;
        uint64_t low = 0;
        std::string ToString() {
            return std::to_string(high) + "-" + std::to_string(low); 
        }

        // 生成 RFC 4122 version 4（随机）UUID：
        // 128 位随机数，其中 6 位固定为版本号和变体位，实际约 122 位随机。
        static UUid Generate() {
            static thread_local std::mt19937_64 engine = [] {
                std::random_device rd;
                std::seed_seq seed{ rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd() };
                return std::mt19937_64(seed);
            }();

            UUid id;
            id.high = engine();
            id.low = engine();

            // version = 4（高 64 位的第 12~15 位设为 0100）
            id.high = (id.high & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
            // variant = 10xx（低 64 位的最高 2 位设为 10）
            id.low = (id.low & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;
            return id;
        }

        bool operator==(const UUid& other) const {
            return high == other.high && low == other.low;
        }

        bool operator!=(const UUid& other) const {
            return !(*this == other);
        }

        bool operator<(const UUid& other) const {
            return high < other.high || (high == other.high && low < other.low);
        }

        bool operator>(const UUid& other) const {
            return other < *this;
        }

        bool operator<=(const UUid& other) const {
            return (*this < other) || (*this == other);
        }

        bool operator>=(const UUid& other) const {
            return !(*this < other);
        }

        UUid operator=(const UUid& other) {
            high = other.high;
            low = other.low;
            return *this;
        }

    };


    constexpr UUid UUidNull = UUid{0,0};

}

namespace std {
    template<>
    struct std::hash<brk::UUid> {
        size_t operator()(const brk::UUid& uuid) const {
            return std::hash<uint64_t>{}(uuid.high) ^ (std::hash<uint64_t>{}(uuid.low) << 1);
        }
    };
}
