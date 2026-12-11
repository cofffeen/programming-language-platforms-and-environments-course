#include <cstddef>
#include <iostream>

struct Mixed {
    char a;
    int b;
    char c;
    double d;
    short e;
};

struct __attribute__((packed)) PackedMixed {
    char a;
    int b;
    char c;
    double d;
    short e;
};

int main() {
    std::cout << "Sum of fields: "
              << sizeof(char) + sizeof(int) + sizeof(char)
                 + sizeof(double) + sizeof(short)
              << '\n';

    std::cout << "Mixed: size=" << sizeof(Mixed)
              << ", alignment=" << alignof(Mixed) << '\n';

    std::cout << "PackedMixed: size=" << sizeof(PackedMixed)
              << ", alignment=" << alignof(PackedMixed) << '\n';

    std::cout << "Mixed offsets: "
              << offsetof(Mixed, a) << ' '
              << offsetof(Mixed, b) << ' '
              << offsetof(Mixed, c) << ' '
              << offsetof(Mixed, d) << ' '
              << offsetof(Mixed, e) << '\n';

    std::cout << "Packed offsets: "
              << offsetof(PackedMixed, a) << ' '
              << offsetof(PackedMixed, b) << ' '
              << offsetof(PackedMixed, c) << ' '
              << offsetof(PackedMixed, d) << ' '
              << offsetof(PackedMixed, e) << '\n';

    PackedMixed value{};
    double* pointer = &value.d;

    std::cout << "Packed d address: "
              << static_cast<const void*>(pointer) << '\n';
}
