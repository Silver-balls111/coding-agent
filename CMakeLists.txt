cmake_minimum_required(VERSION 4.5)

project(coding-agent)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_MODULE_STD 1)

find_package(cpr CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS
    ${PROJECT_SOURCE_DIR}/src/*.cpp
)

file(GLOB_RECURSE MODULE_FILES CONFIGURE_DEPENDS 
    ${PROJECT_SOURCE_DIR}/modules/*.cppm
)

add_executable(coding-agent ${SOURCE_FILES})

target_sources(coding-agent
    PRIVATE
    FILE_SET CXX_MODULES
    BASE_DIRS ${PROJECT_SOURCE_DIR}/modules
    FILES ${MODULE_FILES}
)

target_link_libraries(
    coding-agent
    PRIVATE cpr::cpr nlohmann_json::nlohmann_json yaml-cpp::yaml-cpp
)
