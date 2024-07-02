cmake_minimum_required(VERSION 3.8)
project(qrb_resize_acceleration_lib VERSION 1.0.0)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -std=c++17)
endif()

include_directories(include)
include_directories(${SYSROOT_INCDIR}/opencv4)

add_library(qrb_resize_acceleration_lib SHARED
  src/eva_utils_lib.cpp
)

target_link_libraries(qrb_resize_acceleration_lib
  eva
  vmmem
  dmabufheap
)

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# install headers
install(FILES
  include/${PROJECT_NAME}/eva_utils_lib.hpp
  include/${PROJECT_NAME}/eva_common_lib.hpp
  DESTINATION include/${PROJECT_NAME}
)

install(TARGETS
  qrb_resize_acceleration_lib
  RUNTIME DESTINATION bin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)

