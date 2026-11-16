// Host program: send 1,024 words to the FPGA, run increment_kernel, check the result.
// Build against XRT (see the Makefile); run as ./host_app increment.xclbin
#include <cstdint>
#include <iostream>
#include <string>

#include <xrt/xrt_bo.h>
#include <xrt/xrt_device.h>
#include <xrt/xrt_kernel.h>

int main(int argc, char** argv) {
    const std::string xclbin = argc > 1 ? argv[1] : "increment.xclbin";
    constexpr int count = 1024;
    constexpr size_t bytes = count * sizeof(uint32_t);

    auto device = xrt::device(0);
    auto uuid = device.load_xclbin(xclbin);
    auto kernel = xrt::kernel(device, uuid, "increment_kernel");

    // Buffers in the FPGA card's memory banks that each kernel argument is connected to.
    auto in = xrt::bo(device, bytes, kernel.group_id(0));
    auto out = xrt::bo(device, bytes, kernel.group_id(1));
    auto in_data = in.map<uint32_t*>();
    auto out_data = out.map<uint32_t*>();
    for (int i = 0; i < count; i++) in_data[i] = i;

    in.sync(XCL_BO_SYNC_BO_TO_DEVICE);   // host memory -> card over PCIe
    auto run = kernel(in, out, count);
    run.wait();
    out.sync(XCL_BO_SYNC_BO_FROM_DEVICE); // card -> host memory

    for (int i = 0; i < count; i++) {
        if (out_data[i] != in_data[i] + 1) {
            std::cerr << "Mismatch at " << i << ": expected " << in_data[i] + 1 << ", got " << out_data[i] << "\n";
            return 1;
        }
    }
    std::cout << "SUCCESS: the FPGA incremented all " << count << " values.\n";
    return 0;
}
