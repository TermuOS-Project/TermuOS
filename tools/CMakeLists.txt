add_executable(mkfs_tfs mkfs_tfs.c)
target_compile_options(mkfs_tfs PRIVATE -O2 -Wall)

add_executable(tfs_write tfs_write.c)
target_compile_options(tfs_write PRIVATE -O2 -Wall)

set_target_properties(mkfs_tfs tfs_write PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools"
)

add_custom_target(disk.img
    COMMAND $<TARGET_FILE:mkfs_tfs> "${CMAKE_SOURCE_DIR}/disk.img" 64
    DEPENDS mkfs_tfs
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Format disk.img (64 MB TFS)"
    USES_TERMINAL
)
