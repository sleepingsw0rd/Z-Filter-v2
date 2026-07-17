cmake_minimum_required(VERSION 3.22)

include(cmake/ZFilterVersion.cmake)
zfilter_read_version("${CMAKE_CURRENT_SOURCE_DIR}/VERSION" ZFILTER_VERSION)
zfilter_read_version("${CMAKE_CURRENT_SOURCE_DIR}/VERSION_V3" ZFILTER_V3_VERSION)

project(ZFilterV2 VERSION ${ZFILTER_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ZFILTER_BUILD_MAIN "Build Z-Filter2" ON)
option(ZFILTER_BUILD_MINI "Build Z-FilterMini2" ON)
option(ZFILTER_BUILD_XL "Build Z-FilterXL2" ON)
option(ZFILTER_BUILD_V3 "Build the Z-Filter3 modern-UI prototype" ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        7.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

include(cmake/ZFilterTargets.cmake)

if(ZFILTER_BUILD_MAIN)
    juce_add_binary_data(ZFilter2Assets
        SOURCES
            GUI/GUI-WithLogo1200.png
    )

    zfilter_add_variant_plugin(
        TARGET_NAME       ZFilter2
        PRODUCT_NAME      "Z-Filter2"
        PLUGIN_CODE       ZF21
        VARIANT_DEFINE    ZFILTER_VARIANT_MAIN
        SOURCE_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Main"
        BINARY_DATA_TARGET ZFilter2Assets
        SOURCES            "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Main/FilterResponseWindow.cpp"
    )
endif()

if(ZFILTER_BUILD_V3)
    zfilter_add_variant_plugin(
        TARGET_NAME       ZFilter3
        PRODUCT_NAME      "Z-Filter3"
        PLUGIN_CODE       ZF31
        VERSION           "${ZFILTER_V3_VERSION}"
        VARIANT_DEFINE    ZFILTER_VARIANT_V3
        SOURCE_DIR        "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/V3"
        PROCESSOR_SOURCE  "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Main/PluginProcessor.cpp"
        EDITOR_SOURCE     "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/V3/PluginEditor.cpp"
        SOURCES           "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Main/FilterResponseWindow.cpp"
    )
endif()

if(ZFILTER_BUILD_MINI)
    juce_add_binary_data(ZFilterMini2Assets
        SOURCES
            GUI/GUI-mini-Logo.png
    )

    zfilter_add_variant_plugin(
        TARGET_NAME        ZFilterMini2
        PRODUCT_NAME       "Z-FilterMini2"
        PLUGIN_CODE        ZF2M
        VARIANT_DEFINE     ZFILTER_VARIANT_MINI
        SOURCE_DIR         "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Mini"
        BINARY_DATA_TARGET ZFilterMini2Assets
    )
endif()

if(ZFILTER_BUILD_XL)
    juce_add_binary_data(ZFilterXL2Assets
        SOURCES
            GUI/GUI-WithLogo1200-BigUI.png
    )

    zfilter_add_variant_plugin(
        TARGET_NAME        ZFilterXL2
        PRODUCT_NAME       "Z-FilterXL2"
        PLUGIN_CODE        ZF2X
        VARIANT_DEFINE     ZFILTER_VARIANT_XL
        SOURCE_DIR         "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/XL"
        BINARY_DATA_TARGET ZFilterXL2Assets
        SOURCES            "${CMAKE_CURRENT_SOURCE_DIR}/Source/EQMorph/ZFilter_EQMorphPresetTable.h"
    )
endif()

include(CTest)

if(BUILD_TESTING)
    include(cmake/ZFilterTests.cmake)

    if(ZFILTER_BUILD_MAIN)
        zfilter_add_contract_test(
            TARGET_NAME        ZFilter2ContractTests
            PROCESSOR_TARGET   ZFilter2
            BINARY_DATA_TARGET ZFilter2Assets
            SOURCE_DIR         "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Main"
            VARIANT_DEFINE     ZFILTER_TEST_VARIANT_MAIN
        )
    endif()

    if(ZFILTER_BUILD_MINI)
        zfilter_add_contract_test(
            TARGET_NAME        ZFilterMini2ContractTests
            PROCESSOR_TARGET   ZFilterMini2
            BINARY_DATA_TARGET ZFilterMini2Assets
            SOURCE_DIR         "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/Mini"
            VARIANT_DEFINE     ZFILTER_TEST_VARIANT_MINI
        )
    endif()

    if(ZFILTER_BUILD_XL)
        zfilter_add_contract_test(
            TARGET_NAME        ZFilterXL2ContractTests
            PROCESSOR_TARGET   ZFilterXL2
            BINARY_DATA_TARGET ZFilterXL2Assets
            SOURCE_DIR         "${CMAKE_CURRENT_SOURCE_DIR}/Source/Variants/XL"
            VARIANT_DEFINE     ZFILTER_TEST_VARIANT_XL
        )
    endif()
endif()
