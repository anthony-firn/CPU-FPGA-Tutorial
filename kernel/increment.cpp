// Vitis HLS kernel: out[i] = in[i] + 1 for `size` 32-bit words.
// Vitis turns this C++ into RTL (Verilog) with AXI4 memory ports and an AXI4-Lite control port.
#include <cstdint>

extern "C" void increment_kernel(const uint32_t* in, uint32_t* out, int size) {
#pragma HLS INTERFACE m_axi port = in bundle = gmem0
#pragma HLS INTERFACE m_axi port = out bundle = gmem1
    for (int i = 0; i < size; i++) {
#pragma HLS PIPELINE II = 1
        out[i] = in[i] + 1;
    }
}
