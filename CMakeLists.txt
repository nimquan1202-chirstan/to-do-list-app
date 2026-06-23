cmake_minimum_required(VERSION 3.16)

# Folder name: hethongquanly_qt
project(hethongquanly_qt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(${PROJECT_NAME}
    src/main.cpp

    src/core/Date.h
    src/core/Date.cpp
    src/core/TaskStatus.h
    src/core/TaskStatus.cpp
    src/core/Result.h
    src/core/TextSearch.h
    src/core/TextSearch.cpp
    src/core/Task.h
    src/core/Task.cpp
    src/core/TaskQuery.h
    src/core/TaskQuery.cpp

    src/data/ITaskRepository.h
    src/data/CsvTaskRepository.h
    src/data/CsvTaskRepository.cpp

    src/service/TaskService.h
    src/service/TaskService.cpp

    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/TaskDialog.h
    src/ui/TaskDialog.cpp
    src/ui/StatsWidget.h
    src/ui/StatsWidget.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE src)

target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets)

# Ensure UTF-8 source/execution character sets so Vietnamese prints correctly (and strings remain intact).
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

# Runtime data file
# - The app loads "tasks.csv" next to the executable.
# - We ship a default file in the repo and also fall back to resources/sample_tasks.csv.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tasks.csv")
    set(TASKS_CSV_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/tasks.csv")
else()
    set(TASKS_CSV_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/resources/sample_tasks.csv")
endif()

# Copy next to the build dir (so Run from Qt Creator works).
configure_file("${TASKS_CSV_SOURCE}" "${CMAKE_CURRENT_BINARY_DIR}/tasks.csv" COPYONLY)

# Copy next to the executable as well.
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TASKS_CSV_SOURCE}"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/tasks.csv"
)
