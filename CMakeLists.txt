cmake_minimum_required(VERSION 3.16)
project(cameraCalib LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# OpenCV：本机 apt 安装的是 4.6，钉在 4.x 与树莓派（4.5/4.6）保持一致
find_package(OpenCV 4 REQUIRED)
message(STATUS "OpenCV_VERSION      : ${OpenCV_VERSION}")
message(STATUS "OpenCV_DIR          : ${OpenCV_DIR}")
message(STATUS "OpenCV_INCLUDE_DIRS : ${OpenCV_INCLUDE_DIRS}")

include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(cameraCalib src/cameraCalib.cpp)
target_link_libraries(cameraCalib ${OpenCV_LIBS})

# 代码用 cameraCalib_DIR 定位 result/upCam 的 YAML 输出路径
target_compile_definitions(cameraCalib PRIVATE
        cameraCalib_DIR="${CMAKE_SOURCE_DIR}"
)
message(STATUS "CMAKE_SOURCE_DIR: ${CMAKE_SOURCE_DIR}")
