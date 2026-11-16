// Runs the kernel's C++ on the CPU, as Vitis HLS C simulation would. No Xilinx tools needed.
#include <cstdint>
#include <cstdio>
#include <vector>

extern "C" void increment_kernel(const uint32_t* in, uint32_t* out, int size);

int main() {
    const std::vector<uint32_t> in = {0, 1, 41, 0xFFFFFFFEu, 0xFFFFFFFFu};
    std::vector<uint32_t> out(in.size(), 7);
    increment_kernel(in.data(), out.data(), static_cast<int>(in.size()));
    const std::vector<uint32_t> expected = {1, 2, 42, 0xFFFFFFFFu, 0u};  // wraps like 32-bit hardware
    if (out != expected) { std::puts("FAIL: wrong results"); return 1; }

    std::vector<uint32_t> untouched(3, 9);
    increment_kernel(in.data(), untouched.data(), 0);
    if (untouched != std::vector<uint32_t>(3, 9)) { std::puts("FAIL: size 0 wrote output"); return 1; }

    std::puts("kernel test passed");
    return 0;
}
