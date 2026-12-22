cmake_minimum_required(VERSION 3.14)
project(rest_c_server VERSION 1.0)

# ----------------------------------------------------------------------------
# Стандарт C++17 (нужен для inline-переменных и structured bindings)
# ----------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ----------------------------------------------------------------------------
# Собираем все .cpp и .hpp файлы проекта
# ----------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES "main.cpp" "src/**/*.hpp" "src/**/*.cpp")
add_executable(rest_server ${SOURCES})

# ----------------------------------------------------------------------------
# Многопоточность (используется httplib.h)
# ----------------------------------------------------------------------------
find_package(Threads REQUIRED)
target_link_libraries(rest_server PRIVATE Threads::Threads)

# ----------------------------------------------------------------------------
# Платформенные зависимости
# ----------------------------------------------------------------------------
if(WIN32)
    # Windows SDK: сокеты и системная SQLite (Windows 10/11)
    target_link_libraries(rest_server PRIVATE ws2_32 winsqlite3)
else()
    # Linux / macOS: системная SQLite
    find_package(SQLite3 REQUIRED)
    target_link_libraries(rest_server PRIVATE SQLite::SQLite3)
endif()
# Автономные тесты расчётного модуля; ctest возвращает ненулевой код при ошибке.
include(CTest)
if(BUILD_TESTING)
    add_executable(test_ytm tests/test_ytm.cpp)
    add_test(NAME ytm_unit_tests COMMAND test_ytm)
endif()
