#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using Cell = std::uint32_t;
using Clock = std::chrono::steady_clock;
constexpr std::size_t side = 4000;
constexpr int rounds = 10;
using Samples = std::array<double, rounds>;

// 两种顺序走同一段代码，步长以格子为单位。限制自动向量化以便比较访存。
#ifdef _MSC_VER
__declspec(noinline)
#endif
std::uint64_t scan(const Cell* cells, std::size_t outerStep, std::size_t innerStep) {
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < side; ++i) {
        const Cell* base = cells + i * outerStep;
#ifdef _MSC_VER
#pragma loop(no_vector)
#endif
        for (std::size_t j = 0; j < side; ++j) {
            sum += base[j * innerStep];
        }
    }
    return sum;
}

double median(Samples samples) {
    std::sort(samples.begin(), samples.end());
    return (samples[rounds / 2 - 1] + samples[rounds / 2]) / 2.0;
}

int main() {
    std::cout << "第 1.5 节  /  一张寻路代价图，两种遍历顺序\n"
              << side << " × " << side << "，逐行存放，每格 " << sizeof(Cell) << " 字节。\n"
              << "A  逐行求和     B  逐列求和     C  预计耗时接近\n";
#ifdef CSAPP_OPTIMIZED
    std::cout << "构建配置  MSVC x64 /O2\n";
#else
    std::cout << "未标记为优化构建。比较性能请使用随附的独立版。\n";
#endif
    std::string guess;
    do {
        std::cout << "你预计哪种更快？输入 A、B 或 C，直接回车退出 > ";
        if (!std::getline(std::cin, guess) || guess.empty()) return 0;
    } while (guess.size() != 1 || guess.find_first_of("ABCabc") == std::string::npos);

    // 分配、初始化和计算参考值均不计时。
    std::vector<Cell> grid(side * side);
    std::uint64_t expected = 0;
    for (std::size_t i = 0; i < grid.size(); ++i) {
        grid[i] = static_cast<Cell>(1 + i % 97);
        expected += grid[i];
    }

    std::cout << "正在预热并计时…\n" << std::flush;
    Samples rows{}, columns{};
    // 第 -1 轮预热。正式测量中，两种顺序各有一半机会先执行。
    for (int r = -1; r < rounds; ++r) {
        for (int pass = 0; pass < 2; ++pass) {
            const bool byRow = (r % 2 == 0) == (pass == 0);
            const auto outer = byRow ? side : 1;
            const auto inner = byRow ? 1 : side;
            const auto begin = Clock::now();
            const auto sum = scan(grid.data(), outer, inner);
            const auto end = Clock::now();
            if (sum != expected) {
                std::cerr << "求和校验失败，取消比较。\n";
                return 1;
            }
            if (r >= 0) {
                auto& samples = byRow ? rows : columns;
                samples[r] = std::chrono::duration<double, std::milli>(end - begin).count();
            }
        }
    }

    const double a = median(rows);
    const double b = median(columns);
    std::cout << "\n你的预测  " << guess << "      每种顺序各 " << rounds << " 次，取中位数\n"
              << std::fixed << std::setprecision(3)
              << "A  逐行    " << a << " ms\n"
              << "B  逐列    " << b << " ms\n"
              << "B 耗时 / A 耗时    " << std::setprecision(2) << b / a << "\n"
              << "所有轮次总和一致    " << expected << "\n"
              << "以上是单次全图扫描的耗时，不代表整帧耗时。\n";
}
