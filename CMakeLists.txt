cmake_minimum_required(VERSION 3.20)
project(os_from_scratch LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(bootx64
  boot/uefi/efi_main.cpp
  kernel/kernel_main.cpp
  kernel/console.cpp
  kernel/interrupts.cpp
  kernel/memory.cpp
  kernel/scheduler.cpp
  kernel/serial.cpp
)

target_include_directories(bootx64 PRIVATE include arch)

target_compile_options(bootx64 PRIVATE
  -ffreestanding
  -fno-exceptions
  -fno-rtti
  -fno-stack-protector
  -fno-builtin
  -mno-red-zone
  -fshort-wchar
  -Wall
  -Wextra
  -Werror
)

target_link_options(bootx64 PRIVATE
  /SUBSYSTEM:EFI_APPLICATION
  /ENTRY:efi_main
  /NODEFAULTLIB
  /NOLOGO
)

set_target_properties(bootx64 PROPERTIES
  OUTPUT_NAME "BOOTX64"
  SUFFIX ".EFI"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
