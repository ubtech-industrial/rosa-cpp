cmake_minimum_required(VERSION 3.24)
project(
  rosa
  VERSION 0.1.0
  LANGUAGES C CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Async++ CONFIG REQUIRED)
find_package(behaviortree_cpp CONFIG REQUIRED)
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_package(Threads REQUIRED)
find_package(tl-expected CONFIG REQUIRED)
find_package(tl-optional CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(tomlplusplus CONFIG REQUIRED)
find_package(Microsoft.GSL CONFIG REQUIRED)
find_package(iceoryx2-cxx CONFIG REQUIRED)

file(GLOB_RECURSE ROSA_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/rosa/*.cc")
file(GLOB_RECURSE ROSA_HEADERS CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/rosa/*.h"
     "${CMAKE_CURRENT_SOURCE_DIR}/rosa/*.hpp")
add_library(rosa ${ROSA_SOURCES})
add_library(rosa::rosa ALIAS rosa)
target_compile_features(rosa PUBLIC cxx_std_17)
target_sources(rosa PUBLIC FILE_SET HEADERS BASE_DIRS
                           "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${ROSA_HEADERS})
target_link_libraries(
  rosa
  PUBLIC Async++
         BT::behaviortree_cpp
         gRPC::grpc++
         protobuf::libprotobuf
         Threads::Threads
         tl::expected
         tl::optional
         nlohmann_json::nlohmann_json
         Microsoft.GSL::GSL
         iceoryx2-cxx::static-lib-cxx
  PRIVATE tomlplusplus::tomlplusplus)

option(ROSA_INSTALL "Install the ROSA SDK" ${PROJECT_IS_TOP_LEVEL})
if(ROSA_INSTALL)
  set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/rosa")
  install(
    TARGETS rosa
    EXPORT rosaTargets
    FILE_SET HEADERS
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
  install(
    EXPORT rosaTargets
    NAMESPACE rosa::
    DESTINATION "${package_dir}")
  configure_package_config_file(cmake/rosaConfig.cmake.in rosaConfig.cmake
                                INSTALL_DESTINATION "${package_dir}")
  write_basic_package_version_file(rosaConfigVersion.cmake
                                   COMPATIBILITY SameMajorVersion)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/rosaConfig.cmake"
                "${CMAKE_CURRENT_BINARY_DIR}/rosaConfigVersion.cmake"
          DESTINATION "${package_dir}")
endif()
