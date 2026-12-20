add_library(usermod_fastaudio INTERFACE)

target_sources(usermod_fastaudio INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/fastaudio.c
)

target_include_directories(usermod_fastaudio INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(usermod INTERFACE usermod_fastaudio)
