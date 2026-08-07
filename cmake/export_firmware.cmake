# Copy the application binary to build/out/<app>/ for distribution.
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

idf_build_get_property(build_dir BUILD_DIR)
idf_build_get_property(project_name PROJECT_NAME)

set(firmware_out_dir "${REPO_ROOT}/build/out/${project_name}")
set(firmware_bin "${build_dir}/${project_name}.bin")
set(firmware_out_bin "${firmware_out_dir}/${project_name}.bin")

add_custom_command(
    OUTPUT ${firmware_out_bin}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${firmware_out_dir}
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${firmware_bin} ${firmware_out_bin}
    DEPENDS gen_project_binary
    COMMENT "Exporting firmware to build/out/${project_name}/${project_name}.bin"
    VERBATIM
)

add_custom_target(export_firmware ALL DEPENDS ${firmware_out_bin})
