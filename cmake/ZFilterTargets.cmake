function(zfilter_add_variant_plugin)
    set(options)
    set(one_value_args TARGET_NAME PRODUCT_NAME PLUGIN_CODE VARIANT_DEFINE SOURCE_DIR BINARY_DATA_TARGET PROCESSOR_SOURCE EDITOR_SOURCE VERSION)
    set(multi_value_args SOURCES)
    cmake_parse_arguments(ZF "${options}" "${one_value_args}" "${multi_value_args}" ${ARGN})

    if(NOT ZF_TARGET_NAME OR NOT ZF_PRODUCT_NAME OR NOT ZF_PLUGIN_CODE OR NOT ZF_VARIANT_DEFINE OR NOT ZF_SOURCE_DIR)
        message(FATAL_ERROR "zfilter_add_variant_plugin missing required arguments")
    endif()

    if(NOT ZF_PROCESSOR_SOURCE)
        set(ZF_PROCESSOR_SOURCE "${ZF_SOURCE_DIR}/PluginProcessor.cpp")
    endif()

    if(NOT ZF_EDITOR_SOURCE)
        set(ZF_EDITOR_SOURCE "${ZF_SOURCE_DIR}/PluginEditor.cpp")
    endif()

    set(zfilter_version_args)
    if(ZF_VERSION)
        list(APPEND zfilter_version_args VERSION "${ZF_VERSION}")
    endif()

    juce_add_plugin(${ZF_TARGET_NAME}
        ${zfilter_version_args}
        COMPANY_NAME                "SleepingSword"
        IS_SYNTH                    FALSE
        NEEDS_MIDI_INPUT            FALSE
        NEEDS_MIDI_OUTPUT           FALSE
        IS_MIDI_EFFECT              FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD     FALSE
        PLUGIN_MANUFACTURER_CODE    ZFlt
        PLUGIN_CODE                 ${ZF_PLUGIN_CODE}
        FORMATS                     VST3 Standalone
        PRODUCT_NAME                "${ZF_PRODUCT_NAME}"
    )

    # JUCE 7.0.12's Windows resource custom command does not list its generated
    # Info.txt as a dependency. Without this edge, an incremental version bump can
    # leave Standalone/VST resource metadata at the previous version.
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        get_target_property(zfilter_generated_sources_dir ${ZF_TARGET_NAME} JUCE_GENERATED_SOURCES_DIRECTORY)
        get_target_property(zfilter_info_file ${ZF_TARGET_NAME} JUCE_INFO_FILE)
        set(zfilter_resource_rc "${zfilter_generated_sources_dir}/${ZF_TARGET_NAME}_resources.rc")
        add_custom_command(OUTPUT "${zfilter_resource_rc}" APPEND DEPENDS "${zfilter_info_file}")
    endif()

    target_sources(${ZF_TARGET_NAME}
        PRIVATE
            "${ZF_PROCESSOR_SOURCE}"
            "${ZF_EDITOR_SOURCE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/Source/Shared/DotMatrixLCD.cpp"
            ${ZF_SOURCES}
    )

    target_include_directories(${ZF_TARGET_NAME}
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/Source"
            "${ZF_SOURCE_DIR}"
    )

    target_compile_definitions(${ZF_TARGET_NAME}
        PUBLIC
            ${ZF_VARIANT_DEFINE}=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_VST3_CAN_REPLACE_VST2=0
            JUCE_DISPLAY_SPLASH_SCREEN=0
    )

    target_link_libraries(${ZF_TARGET_NAME}
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )

    if(ZF_BINARY_DATA_TARGET)
        target_link_libraries(${ZF_TARGET_NAME} PRIVATE ${ZF_BINARY_DATA_TARGET})
    endif()
endfunction()
