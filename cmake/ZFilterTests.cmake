function(zfilter_add_contract_test)
    set(options)
    set(one_value_args TARGET_NAME PROCESSOR_TARGET BINARY_DATA_TARGET SOURCE_DIR VARIANT_DEFINE)
    cmake_parse_arguments(ZFT "${options}" "${one_value_args}" "" ${ARGN})

    if(NOT ZFT_TARGET_NAME OR NOT ZFT_PROCESSOR_TARGET OR NOT ZFT_BINARY_DATA_TARGET OR NOT ZFT_SOURCE_DIR OR NOT ZFT_VARIANT_DEFINE)
        message(FATAL_ERROR "zfilter_add_contract_test missing required arguments")
    endif()

    juce_add_console_app(${ZFT_TARGET_NAME}
        PRODUCT_NAME "${ZFT_TARGET_NAME}"
    )

    target_sources(${ZFT_TARGET_NAME}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Tests/ContractTests.cpp"
    )

    target_include_directories(${ZFT_TARGET_NAME}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Source"
            "${ZFT_SOURCE_DIR}"
    )

    target_compile_definitions(${ZFT_TARGET_NAME}
        PRIVATE
            ${ZFT_VARIANT_DEFINE}=1
            ZFILTER_EXPECTED_VERSION="${PROJECT_VERSION}"
            ZFILTER_TEST_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Tests/Fixtures/State"
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
    )

    target_link_libraries(${ZFT_TARGET_NAME}
        PRIVATE
            ${ZFT_PROCESSOR_TARGET}
            ${ZFT_BINARY_DATA_TARGET}
            juce::juce_audio_utils
            juce::juce_dsp
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    add_test(NAME ${ZFT_TARGET_NAME} COMMAND $<TARGET_FILE:${ZFT_TARGET_NAME}>)
endfunction()
