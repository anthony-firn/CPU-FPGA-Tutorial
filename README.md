[![Kernel test](https://github.com/anthony-firn/CPU-FPGA-Tutorial/actions/workflows/test.yml/badge.svg)](https://github.com/anthony-firn/CPU-FPGA-Tutorial/actions/workflows/test.yml)

# CPU ↔ FPGA: a first round trip

The smallest useful CPU-FPGA application: a C++ program sends 1,024 numbers to a Xilinx FPGA over PCIe, a
kernel on the FPGA adds one to each, and the program checks what comes back. It uses the open-source
[Xilinx Runtime (XRT)](https://github.com/Xilinx/XRT) for the CPU side and Vitis for the FPGA side, so the same
code runs on any XRT-supported Vitis platform: an Alveo card in your own machine or a cloud FPGA instance.

```
host/host.cpp ──XRT──► PCIe ──► kernel/increment.cpp (HLS → RTL on the FPGA) ──► back to host/host.cpp
```

| File | |
| --- | --- |
| [`kernel/increment.cpp`](kernel/increment.cpp) | The FPGA kernel, in HLS C++. Vitis generates the Verilog and the AXI interfaces. |
| [`host/host.cpp`](host/host.cpp) | Loads the bitstream, moves data to and from the card, runs the kernel, checks the result. |
| [`Makefile`](Makefile) | `make xclbin`, `make host` and `make test`. |
| [`test/kernel_test.cpp`](test/kernel_test.cpp) | Runs the kernel's logic on the CPU; CI runs it on every push. |

**Status:** the kernel logic is tested on the CPU. The hardware build and the host program need Vitis, XRT and
an FPGA, and have not been run end to end for this repository; tool versions and platform names change, so
check them against your setup.

## 1. Get an FPGA

- **Your own card:** an Alveo board (U50, U200, U250, U280) with its platform and XRT installed.
- **Cloud:** an FPGA instance whose provider supports the Vitis/XRT flow. Alibaba Cloud's f3 family
  (Virtex UltraScale+ VU9P) was the original target of this guide; check the provider's current FPGA
  documentation for supported images and platforms. Stop the instance when you are done, since FPGA instances
  bill by the hour.

Then install, or use the provider's image with, **Vitis** (for `v++`) and **XRT** (for `xbutil` and the host
library), and load their environments:

```bash
source /tools/Xilinx/Vitis/<version>/settings64.sh
source /opt/xilinx/xrt/setup.sh
xbutil examine            # lists the card and its platform name and PCIe address (BDF)
```

## 2. Build the kernel

`v++ -c` turns the HLS C++ into RTL; `v++ -l` links it into the platform's shell and produces a bitstream
(`.xclbin`). A hardware build takes from tens of minutes to a few hours.

```bash
make xclbin PLATFORM=<platform name from xbutil examine>
```

`TARGET=sw_emu` or `TARGET=hw_emu` builds for Vitis's emulators instead, which need no FPGA (see the Vitis
documentation for `emconfigutil` and `XCL_EMULATION_MODE`).

## 3. Build and run the host program

```bash
make host
./host_app increment.xclbin
# SUCCESS: the FPGA incremented all 1024 values.
```

The host program:

1. opens device 0 and loads `increment.xclbin` onto it;
2. allocates two buffers in the card memory connected to each kernel argument (`kernel.group_id`);
3. fills the input, syncs it to the card over PCIe, runs the kernel and waits;
4. syncs the output back and checks every value.

If loading fails, `xbutil examine` shows whether the card is ready, and `xbutil validate --device <BDF>`
runs the platform's own self-test.

## 4. Test the kernel without an FPGA

```bash
make test       # needs only g++
```

This runs `increment_kernel` as ordinary C++ (the HLS pragmas are ignored), including 32-bit wraparound and an
empty input. It is the same idea as Vitis HLS C simulation: check the logic before spending an hour on a build.

## Where to go next

- Process 512-bit words (`ap_uint<512>`) so each memory beat carries 16 values, and compare throughput.
- Write the kernel directly in Verilog as an RTL kernel with AXI4 master ports; the host program stays the same.
- Measure the PCIe transfer time separately from the kernel time with `xrt::bo::sync` timings.

## References

- [XRT native C++ API](https://xilinx.github.io/XRT/master/html/xrt_native_apis.html)
- [Vitis application acceleration development flow](https://docs.amd.com/r/en-US/ug1393-vitis-application-acceleration)
- [Vitis HLS user guide](https://docs.amd.com/r/en-US/ug1399-vitis-hls)

## License

MIT. See [LICENSE](LICENSE).
