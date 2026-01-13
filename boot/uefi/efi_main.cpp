#include "kernel/boot_info.h"
#include "kernel/console.h"
#include "kernel/serial.h"
#include "kernel/types.h"

extern "C" void kernel_main(const kernel::BootInfo* boot_info);

namespace {
using EfiHandle = void*;
using EfiStatus = k::u64;

struct EfiGuid {
  k::u32 data1;
  k::u16 data2;
  k::u16 data3;
  k::u8 data4[8];
};

struct EfiTableHeader {
  k::u64 signature;
  k::u32 revision;
  k::u32 header_size;
  k::u32 crc32;
  k::u32 reserved;
};

using EfiLocateProtocol = EfiStatus (*)(const EfiGuid* protocol, void* registration, void** interface);
using EfiGetMemoryMap = EfiStatus (*)(k::u64* map_size,
                                      void* map,
                                      k::u64* map_key,
                                      k::u64* desc_size,
                                      k::u32* desc_version);

struct EfiBootServices {
  EfiTableHeader hdr;
  void* raise_tpl;
  void* restore_tpl;
  void* allocate_pages;
  void* free_pages;
  void* get_memory_map;
  void* allocate_pool;
  void* free_pool;
  void* create_event;
  void* set_timer;
  void* wait_for_event;
  void* signal_event;
  void* close_event;
  void* check_event;
  void* install_protocol_interface;
  void* reinstall_protocol_interface;
  void* uninstall_protocol_interface;
  void* handle_protocol;
  void* reserved;
  void* register_protocol_notify;
  void* locate_handle;
  void* locate_device_path;
  void* install_configuration_table;
  void* load_image;
  void* start_image;
  void* exit;
  void* unload_image;
  void* exit_boot_services;
  void* get_next_monotonic_count;
  void* stall;
  void* set_watchdog_timer;
  void* connect_controller;
  void* disconnect_controller;
  void* open_protocol;
  void* close_protocol;
  void* open_protocol_information;
  void* protocols_per_handle;
  void* locate_handle_buffer;
  EfiLocateProtocol locate_protocol;
  void* install_multiple_protocol_interfaces;
  void* uninstall_multiple_protocol_interfaces;
  void* calculate_crc32;
  void* copy_mem;
  void* set_mem;
  void* create_event_ex;
};

struct EfiSystemTable {
  EfiTableHeader hdr;
  k::u16* firmware_vendor;
  k::u32 firmware_revision;
  void* console_in_handle;
  void* con_in;
  void* console_out_handle;
  void* con_out;
  void* standard_error_handle;
  void* std_err;
  void* runtime_services;
  EfiBootServices* boot_services;
  k::u64 number_of_table_entries;
  void* configuration_table;
};

constexpr k::u32 kPixelRgb = 0;
constexpr k::u32 kPixelBgr = 1;

struct EfiGopModeInfo {
  k::u32 version;
  k::u32 horizontal_resolution;
  k::u32 vertical_resolution;
  k::u32 pixel_format;
  k::u32 pixel_information[4];
  k::u32 pixels_per_scanline;
};

struct EfiGopMode {
  k::u32 max_mode;
  k::u32 mode;
  EfiGopModeInfo* info;
  k::u64 size_of_info;
  k::u64 frame_buffer_base;
  k::u64 frame_buffer_size;
};

struct EfiGop {
  void* query_mode;
  void* set_mode;
  void* blt;
  EfiGopMode* mode;
};

struct EfiMemoryDescriptor {
  k::u32 type;
  k::u32 pad;
  k::u64 physical_start;
  k::u64 virtual_start;
  k::u64 number_of_pages;
  k::u64 attribute;
};

constexpr EfiGuid kGopGuid = {0x9042a9de,
                              0x23dc,
                              0x4a38,
                              {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}};

kernel::PixelFormat to_pixel_format(k::u32 format) {
  if (format == kPixelBgr) {
    return kernel::PixelFormat::kBgr;
  }
  if (format == kPixelRgb) {
    return kernel::PixelFormat::kRgb;
  }
  return kernel::PixelFormat::kUnknown;
}

// map uefi memory types to the kernel memory region types.
kernel::MemoryRegionType to_region_type(k::u32 type) {
  constexpr k::u32 kEfiConventionalMemory = 7;
  constexpr k::u32 kEfiACPIReclaimMemory = 10;
  constexpr k::u32 kEfiACPIMemoryNVS = 11;
  constexpr k::u32 kEfiMemoryMappedIO = 12;
  constexpr k::u32 kEfiMemoryMappedIOPortSpace = 13;
  constexpr k::u32 kEfiBadMemory = 14;
  switch (type) {
    case kEfiConventionalMemory:
      return kernel::MemoryRegionType::kUsable;
    case kEfiACPIReclaimMemory:
      return kernel::MemoryRegionType::kAcpiReclaimable;
    case kEfiACPIMemoryNVS:
      return kernel::MemoryRegionType::kAcpiNvs;
    case kEfiMemoryMappedIO:
      return kernel::MemoryRegionType::kMmio;
    case kEfiMemoryMappedIOPortSpace:
      return kernel::MemoryRegionType::kMmioPorts;
    case kEfiBadMemory:
      return kernel::MemoryRegionType::kBadMemory;
    default:
      return kernel::MemoryRegionType::kReserved;
  }
}
} // namespace

extern "C" k::u64 efi_main(EfiHandle image_handle, EfiSystemTable* system_table) {
  (void)image_handle;

  kernel::serial::init();
  kernel::serial::write("UEFI entry\n");

  kernel::FramebufferInfo fb_info{};
  kernel::BootInfo boot_info{};
  if (system_table && system_table->boot_services && system_table->boot_services->locate_protocol) {
    EfiGop* gop = nullptr;
    if (system_table->boot_services->locate_protocol(&kGopGuid, nullptr,
                                                     reinterpret_cast<void**>(&gop)) == 0 &&
        gop && gop->mode && gop->mode->info) {
      fb_info.base = reinterpret_cast<void*>(gop->mode->frame_buffer_base);
      fb_info.width = gop->mode->info->horizontal_resolution;
      fb_info.height = gop->mode->info->vertical_resolution;
      fb_info.pixels_per_scanline = gop->mode->info->pixels_per_scanline;
      fb_info.format = to_pixel_format(gop->mode->info->pixel_format);
    }
  }

  kernel::console::init(&fb_info);
  kernel::console::write("UEFI framebuffer ready\n");

  // capture the memory map before exiting boot services.
  static k::u8 memory_map_buffer[64 * 1024];
  static kernel::MemoryRegion regions[128];
  boot_info.framebuffer = fb_info;
  boot_info.memory_map.regions = regions;
  boot_info.memory_map.region_count = 0;
  if (system_table && system_table->boot_services && system_table->boot_services->get_memory_map) {
    auto get_memory_map =
        reinterpret_cast<EfiGetMemoryMap>(system_table->boot_services->get_memory_map);
    k::u64 map_size = sizeof(memory_map_buffer);
    k::u64 map_key = 0;
    k::u64 desc_size = 0;
    k::u32 desc_version = 0;
    if (get_memory_map(&map_size, memory_map_buffer, &map_key, &desc_size, &desc_version) == 0 &&
        desc_size >= sizeof(EfiMemoryDescriptor)) {
      for (k::u64 offset = 0; offset + desc_size <= map_size; offset += desc_size) {
        if (boot_info.memory_map.region_count >=
            static_cast<k::u32>(sizeof(regions) / sizeof(regions[0]))) {
          break;
        }
        auto* desc = reinterpret_cast<EfiMemoryDescriptor*>(memory_map_buffer + offset);
        kernel::MemoryRegion& region = regions[boot_info.memory_map.region_count++];
        region.base = desc->physical_start;
        region.length = desc->number_of_pages * 4096;
        region.type = to_region_type(desc->type);
      }
    }
  }

  kernel_main(&boot_info);
  return 0;
}
