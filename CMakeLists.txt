#CMakeLists file for MicroTrackGenerator

cmake_minimum_required(VERSION 3.3 FATAL_ERROR)
project(SphericalParameterisationExample VERSION 1.0.0)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

###
### Find and include Geant4 libraries
###

# Set Geant4 installation path
set(CMAKE_PREFIX_PATH "/home/mtzmo/sofeware/geant4/install" ${CMAKE_PREFIX_PATH})

find_package(Geant4 REQUIRED vis_all ui_all )
include(${Geant4_USE_FILE})
message(STATUS "Found Geant4 ${Geant4_VERSION}")

###
### Configure executable and in-project libraries
###

add_executable(SphericalParameterisationExample main.cc)

#locate our project source files and make a library
	file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
	add_library(src STATIC ${sources})
	target_include_directories(src PUBLIC ${PROJECT_SOURCE_DIR}/include ${Geant4_INCLUDE_DIR})

###
### Link MicroTrackGenerator with libraries
###

target_link_libraries(${PROJECT_NAME} src ${Geant4_LIBRARIES})

#Install the executable to 'bin' directory under CMAKE_INSTALL_PREFIX
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

# 创建符号链接
add_custom_target(create_symlink ALL
  COMMAND ${CMAKE_COMMAND} -E create_symlink
          ${CMAKE_BINARY_DIR}/compile_commands.json
          ${CMAKE_SOURCE_DIR}/compile_commands.json
  COMMENT "Symlinking compile_commands.json to ../compile_commands.json"
  VERBATIM
)
