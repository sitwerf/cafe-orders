cmake_minimum_required(VERSION 3.14)

project(CafeOrders LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(cafe_core
    sources/Menu.cpp
    sources/Order.cpp
    sources/DateTime.cpp
    sources/Receipt.cpp
    sources/Shift.cpp
)

target_include_directories(cafe_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/headers)

add_executable(cafe_demo sources/main.cpp)

target_link_libraries(cafe_demo PRIVATE cafe_core)

add_executable(cafe_app
    sources/gui_main.cpp
    sources/CafeWindow.cpp
    sources/MenuSettingsDialog.cpp
    sources/ShiftHistoryDialog.cpp
)

target_link_libraries(cafe_app PRIVATE cafe_core Qt6::Widgets)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(cafe_tests tests/CafeTests.cpp sources/CafeWindow.cpp sources/MenuSettingsDialog.cpp sources/ShiftHistoryDialog.cpp)
    set_target_properties(cafe_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(cafe_tests PRIVATE cafe_core Qt6::Test Qt6::Widgets)
    add_test(NAME cafe_tests COMMAND cafe_tests -platform offscreen)
endif()
