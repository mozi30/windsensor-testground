cmake_minimum_required(VERSION 3.10)

project(WindsensorApp)

find_package(libmodbus CONFIG REQUIRED)

add_executable(WindsensorApp WindsensorApp.cpp WindsensorManager.cpp Windsensor.cpp)

target_link_libraries(WindsensorApp PRIVATE modbus)
