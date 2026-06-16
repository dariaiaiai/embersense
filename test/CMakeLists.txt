# Unity-based host unit tests.

add_library(unity STATIC unity/unity.c)
target_include_directories(unity PUBLIC unity)

set(EMBERSENSE_TESTS
    test_fir
    test_iir
    test_fft
    test_frame
    test_aqi
    test_ringbuf
    test_pipeline
)

foreach(t ${EMBERSENSE_TESTS})
    add_executable(${t} ${t}.c)
    target_compile_options(${t} PRIVATE -Wall -Wextra)
    target_link_libraries(${t} PRIVATE embersense_core unity)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
