cmake_minimum_required(VERSION 3.14)

project(CafeOrders LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(cafe_core
    sources/MenuItem.cpp
    sources/Menu.cpp
    sources/OrderItem.cpp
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
)

target_link_libraries(cafe_app PRIVATE cafe_core Qt6::Widgets)
