cmake_minimum_required(VERSION 3.30)
project (Mousetrap LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Mousetrap WIN32
    src/main.cpp
    res/app.rc
)

target_include_directories(Mousetrap PRIVATE res)
target_compile_definitions(Mousetrap PRIVATE UNICODE _UNICODE)

target_link_libraries(Mousetrap PRIVATE
    user32
    shell32
)