function(zfilter_read_version version_file out_var)
    file(READ "${version_file}" version_contents)
    string(STRIP "${version_contents}" version_value)

    if(NOT version_value MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
        message(FATAL_ERROR "Invalid VERSION file format: ${version_value}")
    endif()

    set(${out_var} "${version_value}" PARENT_SCOPE)
endfunction()
