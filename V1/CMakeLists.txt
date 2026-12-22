cmake_minimum_required(VERSION 3.10)
project(selfie_light CXX)

# Same C++ version as the IDS NXT vision app examples
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_library(selfie_light src/light_config.cpp src/software_pwm.cpp)
target_include_directories(selfie_light PUBLIC src)
target_link_libraries(selfie_light PUBLIC Threads::Threads)

add_executable(selfie_light_demo app/selfie_light_demo.cpp)
target_link_libraries(selfie_light_demo selfie_light)

add_executable(selfie_light_tests tests/tests.cpp)
target_link_libraries(selfie_light_tests selfie_light)
target_compile_definitions(selfie_light_tests PRIVATE SOURCE_DIR="${CMAKE_SOURCE_DIR}")
