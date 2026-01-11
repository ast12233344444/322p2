cmake_minimum_required(VERSION 3.20)
project(322p2 C)

set(CMAKE_C_STANDARD 99)

# 1. Create the Shared Library (.so) as requested in the PDF
# This compiles hash_parallelization.c into hash_parallelization.so
add_library(hash_parallelization SHARED hash_parallelization.c)

# 2. Create the Main Executable
add_executable(322p2 main.c)

# 3. Link the Main Executable to the Shared Library
target_link_libraries(322p2 hash_parallelization)

# 4. (Optional) Allow duplicate definitions for global vars like 'n', 'm'
# This is often needed for older C code styles provided in assignments
target_compile_options(hash_parallelization PRIVATE -fcommon)
target_compile_options(322p2 PRIVATE -fcommon)