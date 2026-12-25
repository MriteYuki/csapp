#include <bitset>
#include <climits>
#include <iostream>

static_assert(CHAR_BIT == 8, "This replay format uses 8-bit bytes.");

// 对局开始时，客户端读取回放中的友伤开关。
bool friendly_fire_enabled(unsigned char raw) {
    return raw != 0;
}

void print_result(char exporter, unsigned char raw) {
    // 转成 unsigned，让输出流按数值打印这个字节。
    std::cout << exporter << "  decimal=" << static_cast<unsigned>(raw)
              << "  bits=" << std::bitset<8>(raw)
              << "  friendly_fire=" << std::boolalpha << friendly_fire_enabled(raw)
              << '\n';
}

int main() {
    // 模拟两个导出器各自写出的一个字节，省略文件读写。
    constexpr unsigned char a = 0;
    constexpr unsigned char b = '0';

    print_result('A', a);
    print_result('B', b);
}
