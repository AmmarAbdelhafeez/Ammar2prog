cmake_minimum_required(VERSION 3.20)
project(power_quality_analyser C)

# Enforce C99 standard as required by the coursework brief
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Enable strict warnings so common mistakes are caught at compile time
if (MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# All source files — add any new .c files here
add_executable(power_quality_analyser
    main.c
    waveform.c
    waveform.h
    io.c
    io.h
        waveform.c
)

# Link the maths library (required for sqrt, fabs)
# On Windows (MSVC) this is automatic; on Linux/macOS we must request it.
target_link_libraries(power_quality_analyser m)
