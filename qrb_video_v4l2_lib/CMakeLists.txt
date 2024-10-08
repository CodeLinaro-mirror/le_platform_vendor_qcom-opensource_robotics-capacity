cmake_minimum_required(VERSION 3.22)
project(v4l2codecs VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE DEBUG)

include_directories(include include/utils include/v4l2)

find_package(PkgConfig REQUIRED)
pkg_check_modules(glog REQUIRED libglog)

set(INCLUDE_DIRS ${glog_INCLUDE_DIRS})

include_directories(${INCLUDE_DIRS})

file(GLOB SOURCES src/utils/*.cpp src/*.cpp src/v4l2/*.cpp)

add_library(v4l2codecs SHARED ${SOURCES})
set_target_properties(v4l2codecs PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
target_compile_definitions(v4l2codecs PRIVATE -D__USE_FILE_OFFSET64)
target_compile_options(v4l2codecs PRIVATE -O0)
target_link_libraries(v4l2codecs ${glog_LIBRARIES})

install(TARGETS v4l2codecs DESTINATION "${CMAKE_INSTALL_LIBDIR}")

set(HEADERS_INSTALL include/)
install(DIRECTORY ${HEADERS_INSTALL} DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/qrb_video")

configure_file(v4l2codecs.pc.in v4l2codecs.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/v4l2codecs.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)