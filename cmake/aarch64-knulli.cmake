# Cross-compile for 64-bit ARM handhelds such as the Anbernic RG40XXV (Allwinner H700, Cortex-A53).
#   cmake -S . -B build/aarch64 -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-knulli.cmake
# Set CMAKE_SYSROOT to a Knulli sysroot once we know which glibc and SDL2 it ships;
# until then this links against the cross toolchain's own glibc.
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_C_FLAGS_INIT "-mcpu=cortex-a53")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=cortex-a53")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
# Lets ctest run the cross-built tests on an x86 host when qemu-user is installed.
find_program(OCKM_QEMU_AARCH64 qemu-aarch64)
if(OCKM_QEMU_AARCH64)
  set(CMAKE_CROSSCOMPILING_EMULATOR ${OCKM_QEMU_AARCH64} -L /usr/aarch64-linux-gnu)
endif()
