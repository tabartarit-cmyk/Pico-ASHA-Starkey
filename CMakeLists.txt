# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

cmake_minimum_required(VERSION 3.13)

# Get External projects here before importing the SDK
Include(FetchContent)

# TinyUSB 0.20.0
FetchContent_Declare(
  tinyusb
  GIT_REPOSITORY https://github.com/hathach/tinyusb
  GIT_TAG        3af1bec1a9161ee8dec29487831f7ac7ade9e189
)
FetchContent_MakeAvailable(tinyusb)

SET(PICO_TINYUSB_PATH "${tinyusb_SOURCE_DIR}")


SET(CMAKE_CXX_FLAGS_RELEASE "-O2")
SET(CMAKE_C_FLAGS_RELEASE "-O2")

# SET(LOG 2)

include(pico_sdk_import.cmake)

project(pico_asha VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

message("Pico SDK version is ${PICO_SDK_VERSION_STRING}")
if(PICO_SDK_VERSION_STRING VERSION_LESS "2.2.0")
  message( FATAL_ERROR "Pico SDK version must be 2.2.0 or greater" )
endif()

FetchContent_Declare(
  etl
  GIT_REPOSITORY https://github.com/ETLCPP/etl
  GIT_TAG        20.38.17
)
FetchContent_MakeAvailable(etl)

set(ASHA_SRC
  src/main.cpp
  src/runtime_settings.cpp
  src/asha_audio.c
  src/asha_bt.cpp
  src/asha_comms.cpp
  src/asha_led.cpp
  src/asha_button.cpp
  src/gatt_server.cpp
  src/hearing_aid.cpp
  src/usb_descriptors.cpp
  src/usb_audio.cpp
  lib/g722/g722_encode.cc
  lib/nanocobs/cobs.c
)

# gatt_server.cpp builds its ATT database at run time with att_db_util.
# Recent Pico SDKs already compile att_db_util.c as part of pico_btstack_ble;
# add it only if it is not there.
if (NOT PICO_BTSTACK_PATH)
  set(PICO_BTSTACK_PATH "${PICO_SDK_PATH}/lib/btstack")
endif()
get_target_property(PICO_ASHA_BLE_SRCS pico_btstack_ble INTERFACE_SOURCES)
if (NOT PICO_ASHA_BLE_SRCS MATCHES "att_db_util\\.c")
  if (EXISTS "${PICO_BTSTACK_PATH}/src/ble/att_db_util.c")
    message(STATUS "Adding att_db_util.c to the firmware sources")
    list(APPEND ASHA_SRC "${PICO_BTSTACK_PATH}/src/ble/att_db_util.c")
  else()
    message(FATAL_ERROR "att_db_util.c not found in ${PICO_BTSTACK_PATH}/src/ble")
  endif()
endif()

# -Wall only: -Werror is not used so that a new compiler warning does not stop the build
set_source_files_properties(${ASHA_SRC} PROPERTIES COMPILE_OPTIONS "-Wall")

list(APPEND pico_asha_defines "PICO_ASHA_FW_VERS_MAJOR=${CMAKE_PROJECT_VERSION_MAJOR}")
list(APPEND pico_asha_defines "PICO_ASHA_FW_VERS_MINOR=${CMAKE_PROJECT_VERSION_MINOR}")
list(APPEND pico_asha_defines "PICO_ASHA_FW_VERS_PATCH=${CMAKE_PROJECT_VERSION_PATCH}")

list(APPEND pico_asha_defines "PICO_FLASH_BANK_TOTAL_SIZE=(FLASH_SECTOR_SIZE * 8u)")
list(APPEND pico_asha_defines "PICO_USE_FASTEST_SUPPORTED_CLOCK=1")

list(APPEND pico_asha_defines "CYW43_RESOURCE_ATTRIBUTE=__attribute__((aligned(4))) __in_flash(\"cyw43_firmware\")")

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-Wdeprecated-enum-enum-conversion HAVE_DEP_ENNUM_ENUM_CONV)

add_executable(pico_asha ${ASHA_SRC})
pico_set_binary_type(pico_asha copy_to_ram)

target_include_directories(pico_asha PUBLIC src/ lib/ include/)

# CDC is owned directly by the core-0 communication transport. Enabling USB
# stdio would add a second CDC reader/writer and route protocol frames to UART.
pico_enable_stdio_usb(pico_asha 0)
pico_enable_stdio_uart(pico_asha 1)

if (HAVE_DEP_ENNUM_ENUM_CONV)
  target_compile_options(pico_asha PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-enum-enum-conversion>)
endif (HAVE_DEP_ENNUM_ENUM_CONV)

target_compile_definitions(pico_asha PUBLIC ${pico_asha_defines})

pico_add_extra_outputs(pico_asha)

target_link_libraries(pico_asha
  pico_stdlib
  pico_btstack_ble
  pico_btstack_cyw43
  pico_cyw43_arch_none
  pico_multicore
  tinyusb_device
  tinyusb_board
  etl::etl
)

target_link_options(pico_asha PUBLIC -Wl,--print-memory-usage)
