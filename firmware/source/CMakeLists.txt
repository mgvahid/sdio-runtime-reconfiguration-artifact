# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.13.1)

set(COMPATIBLE_BOARDS disco_l475_iot1 olimex_stm32_e407 native_posix nucleo_h743zi nucleo_f746zg blackpill_f411ce blackpill_f401ce)
if(NOT ${BOARD} IN_LIST COMPATIBLE_BOARDS)
    message(FATAL_ERROR "App $ENV{UROS_APP} not compatible with board ${BOARD}")
endif()

include($ENV{ZEPHYR_BASE}/cmake/app/boilerplate.cmake NO_POLICY_SCOPE)
project(microrosapp C CXX)

if(DEFINED SDIO_NODE_VARIANT_FILE)
    include(${SDIO_NODE_VARIANT_FILE})
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/build_variants/local_node_variant.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/build_variants/local_node_variant.cmake")
endif()

set(microros_src_dir   ${MICRO_ROS_FIRMWARE_DIR}/zephyr_apps/microros_extensions)
set(microros_build_dir ${MICRO_ROS_FIRMWARE_DIR}/build/microros_extensions)

if(${MICRO_ROS_TRANSPORT} STREQUAL "serial")
    add_compile_definitions(MICRO_ROS_TRANSPORT_SERIAL)
elseif(${MICRO_ROS_TRANSPORT} STREQUAL "udp")
    add_compile_definitions(MICRO_ROS_TRANSPORT_UDP)
elseif(${MICRO_ROS_TRANSPORT} STREQUAL "serial-usb")
    add_compile_definitions(MICRO_ROS_TRANSPORT_SERIALUSB)
endif()

#
# SDIO node variant selection
#
set(SDIO_NODE_VARIANT "mcu41" CACHE STRING "SDIO node variant: mcu41 or mcu42")

if(SDIO_NODE_VARIANT STREQUAL "mcu42")
    add_compile_definitions(
        SDIO_NODE_ID="mcu42"
        SDIO_NODE_NAME="sdio_mcu42_node"
        SDIO_TELEMETRY_TOPIC="/sdio/mcu42/telemetry"
        SDIO_EVENT_TOPIC="/sdio/mcu42/event"
        SDIO_CONFIG_TOPIC="/sdio/mcu42/config_cmd"
        SDIO_PREDICTION_TOPIC="/sdio/mcu42/prediction"
        SDIO_NEIGHBOR_ID="mcu41"
        SDIO_NEIGHBOR_PREDICTION_TOPIC="/sdio/mcu41/prediction"
    )
else()
    add_compile_definitions(
        SDIO_NODE_ID="mcu41"
        SDIO_NODE_NAME="sdio_mcu41_node"
        SDIO_TELEMETRY_TOPIC="/sdio/mcu41/telemetry"
        SDIO_EVENT_TOPIC="/sdio/mcu41/event"
        SDIO_CONFIG_TOPIC="/sdio/mcu41/config_cmd"
        SDIO_PREDICTION_TOPIC="/sdio/mcu41/prediction"
        SDIO_NEIGHBOR_ID="mcu42"
        SDIO_NEIGHBOR_PREDICTION_TOPIC="/sdio/mcu42/prediction"
    )
endif()


FILE(GLOB app_sources
    src/*.c
    src/app/*.c
    src/threads/*.c
    src/core/*.c
    src/io/*.c
    src/ros/*.c
    src/sensing/*.c
    src/control/*.c
    src/telemetry/*.c
    src/communication/*.c
    src/wasm/*.c
    src/deployment/*.c
    ${microros_src_dir}/microros_transports.c
)

include_directories(
    ${microros_src_dir}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
enable_language(ASM)

set(WAMR_BUILD_PLATFORM "zephyr")
set(WAMR_BUILD_TARGET "THUMB")
set(WAMR_BUILD_INTERP 1)
set(WAMR_BUILD_AOT 0)
set(WAMR_BUILD_LIBC_BUILTIN 1)
set(WAMR_BUILD_LIBC_WASI 0)
set(WAMR_BUILD_GLOBAL_HEAP_POOL 1)
set(WAMR_BUILD_GLOBAL_HEAP_SIZE 131072)

set(WAMR_ROOT_DIR /root/wamr_zephyr_test/wamr)

include(${WAMR_ROOT_DIR}/build-scripts/runtime_lib.cmake)

include_directories(
    ${WAMR_ROOT_DIR}/core/iwasm/include
    ${WAMR_ROOT_DIR}/core/shared/platform/include
    ${WAMR_ROOT_DIR}/core/shared/platform/zephyr
    ${WAMR_ROOT_DIR}/core/shared/utils
)

target_sources(app PRIVATE
    ${app_sources}
    ${WAMR_RUNTIME_LIB_SOURCE}
)

zephyr_get_include_directories_for_lang_as_string(       C includes)
zephyr_get_system_include_directories_for_lang_as_string(C system_includes)
zephyr_get_compile_definitions_for_lang_as_string(       C definitions)
zephyr_get_compile_options_for_lang_as_string(           C options)

zephyr_get_include_directories_for_lang_as_string(       CXX includes_cxx)
zephyr_get_system_include_directories_for_lang_as_string(CXX system_includes_cxx)
zephyr_get_compile_definitions_for_lang_as_string(       CXX definitions_cxx)
zephyr_get_compile_options_for_lang_as_string(           CXX options_cxx)

set(external_project_cflags
    "${includes} ${definitions} ${options} ${system_includes}"
    )

set(external_project_cxxflags
    "${includes_cxx} ${definitions_cxx} ${options_cxx} ${system_includes_cxx}"
    )

include(ExternalProject)

set(microros_src_dir   ${MICRO_ROS_FIRMWARE_DIR}/zephyr_apps/microros_extensions)
set(microros_build_dir ${MICRO_ROS_FIRMWARE_DIR}/build/microros_extensions)

if(CMAKE_GENERATOR STREQUAL "Unix Makefiles")
set(submake "$(MAKE)")
else()
set(submake "make")
endif()

ExternalProject_Add(
    microroslib_project                 # Name for custom target
    PREFIX     ${microros_build_dir}    # Root dir for entire project
    SOURCE_DIR ${microros_src_dir}
    BINARY_DIR ${microros_src_dir}      # This particular build system is invoked from the root
    CONFIGURE_COMMAND ""                # Skip configuring the project, e.g. with autoconf
    BUILD_COMMAND
        ${submake}
            PREFIX=${microros_src_dir}
            CC=${CMAKE_C_COMPILER}
            AR=${CMAKE_AR}
            CFLAGS=${external_project_cflags}
            CXX=${CMAKE_CXX_COMPILER}
            CXXFLAGS=${external_project_cxxflags}
            APP_META=$ENV{UROS_APP_FOLDER}/app-colcon.meta

    INSTALL_COMMAND ""      # This particular build system has no install command
    BUILD_BYPRODUCTS ${MICROROS_LIB_DIR}/libmicroros.a
    )

file(MAKE_DIRECTORY ${MICRO_ROS_FIRMWARE_DIR}/mcu_ws/install)
file(MAKE_DIRECTORY ${MICRO_ROS_FIRMWARE_DIR}/mcu_ws/install/include)

set(MICROROS_LIB_DIR     ${MICRO_ROS_FIRMWARE_DIR}/mcu_ws/install)
set(MICROROS_INCLUDE_DIR ${MICRO_ROS_FIRMWARE_DIR}/mcu_ws/install/include)

add_library(microroslib STATIC IMPORTED GLOBAL)
add_dependencies(
    microroslib
    microroslib_project
    )

add_dependencies(microroslib_project offsets_h)

set_target_properties(microroslib PROPERTIES IMPORTED_LOCATION             ${MICROROS_LIB_DIR}/libmicroros.a)
set_target_properties(microroslib PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${MICROROS_INCLUDE_DIR})

execute_process(
    COMMAND
        make get_package_names
    WORKING_DIRECTORY
        ${microros_src_dir}
    OUTPUT_VARIABLE
        INCLUDE_ROS2_PACKAGES
    )

foreach(pkg ${INCLUDE_ROS2_PACKAGES})
    file(MAKE_DIRECTORY ${MICROROS_INCLUDE_DIR}/${pkg})
    target_include_directories(microroslib INTERFACE ${MICROROS_INCLUDE_DIR}/${pkg})
endforeach()

target_link_libraries(app PUBLIC microroslib)

set(SDIO_RESOURCE_BASELINE_JSON
    ${CMAKE_BINARY_DIR}/sdio_resource_baseline.json
)

set(SDIO_TOOLCHAIN_BIN
    /root/microros_official/firmware/zephyr-sdk/arm-zephyr-eabi/bin
)

add_custom_target(
    sdio_resource_baseline
    COMMAND python3
        ${CMAKE_CURRENT_SOURCE_DIR}/tools/resource/extract_resource_baseline.py
        ${CMAKE_BINARY_DIR}/zephyr/zephyr.elf
        ${SDIO_TOOLCHAIN_BIN}/arm-zephyr-eabi-size
        ${SDIO_TOOLCHAIN_BIN}/arm-zephyr-eabi-nm
        ${SDIO_RESOURCE_BASELINE_JSON}
    DEPENDS ${CMAKE_BINARY_DIR}/zephyr/zephyr.elf
    COMMENT "Generating SDIO resource baseline"
)