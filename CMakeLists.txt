cmake_minimum_required(VERSION 3.10)
project(DormDebts)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Поиск библиотеки PostgreSQL
find_package(PostgreSQL REQUIRED)

# Включаем директории с заголовочными файлами
include_directories(${PostgreSQL_INCLUDE_DIRS})

# Исходные файлы
set(SOURCES
    src/main.cpp
    src/db_manager.cpp
)

# Создание исполняемого файла
add_executable(dorm_debts ${SOURCES})

# Линковка с PostgreSQL
target_link_libraries(dorm_debts ${PostgreSQL_LIBRARIES})

# Опции компиляции
target_compile_options(dorm_debts PRIVATE -Wall -Wextra)
