cmake_minimum_required(VERSION 3.21)
project(HolidaySnow LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Qml Quick)

add_library(holidaysnowplugin MODULE NativeSnow.cpp SnowField.cpp SnowPlugin.cpp)
target_link_libraries(holidaysnowplugin PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick)
set_target_properties(holidaysnowplugin PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/HolidaySnow"
)
configure_file(qmldir "${CMAKE_BINARY_DIR}/HolidaySnow/qmldir" COPYONLY)

include(CTest)
if(BUILD_TESTING)
    add_executable(snow-field-test SnowField.cpp SnowFieldTest.cpp)
    target_link_libraries(snow-field-test PRIVATE Qt6::Core)
    add_test(NAME snow-field COMMAND snow-field-test)
endif()
