cmake_minimum_required(VERSION 3.10)

# Define project name and language
project(SnapDaemon VERSION 1.0.0 LANGUAGES CXX)

# Require C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Set standard compiler warnings and optimizations
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -Wall -Wextra")

# Define the source files
set(SOURCES
    src/main.cpp
    src/daemon.cpp
    src/keyboard.cpp
)

# Create the executable
add_executable(snapdaemon ${SOURCES})

# Specify where to look for header files
target_include_directories(snapdaemon PRIVATE src)

# Copy config.cfg to the build directory so it is available at runtime
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config.cfg")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/config.cfg" 
         DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
endif()
