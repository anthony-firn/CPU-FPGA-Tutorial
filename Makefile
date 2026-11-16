CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wno-unknown-pragmas -O2

# Hardware build. Set PLATFORM to your card or instance platform (see `xbutil examine`).
PLATFORM ?=
TARGET ?= hw
XRT ?= /opt/xilinx/xrt

.PHONY: all xclbin host test clean

all: xclbin host

xclbin: increment.xclbin

increment.xo: kernel/increment.cpp
	@test -n "$(PLATFORM)" || (echo "Set PLATFORM=<platform name>"; exit 1)
	v++ -c -t $(TARGET) --platform $(PLATFORM) -k increment_kernel -o $@ $<

increment.xclbin: increment.xo
	v++ -l -t $(TARGET) --platform $(PLATFORM) -o $@ $<

host: host_app

host_app: host/host.cpp
	$(CXX) $(CXXFLAGS) -I$(XRT)/include $< -o $@ -L$(XRT)/lib -lxrt_coreutil -pthread

# Check the kernel logic on the CPU; no Xilinx tools needed.
test: kernel_test
	./kernel_test

kernel_test: test/kernel_test.cpp kernel/increment.cpp
	$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	rm -f increment.xo increment.xclbin host_app kernel_test *.log *.link_summary *.compile_summary
	rm -rf _x .Xil
