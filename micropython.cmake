add_library(usermod_fastaudio INTERFACE)

target_sources(usermod_fastaudio INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/fastaudio.c

    # KissFFT
    ${CMAKE_CURRENT_LIST_DIR}/kissfft/kiss_fft.c
    ${CMAKE_CURRENT_LIST_DIR}/kissfft/kiss_fftr.c
)

target_include_directories(usermod_fastaudio INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
    ${CMAKE_CURRENT_LIST_DIR}/kissfft
)

target_link_libraries(usermod INTERFACE usermod_fastaudio)
