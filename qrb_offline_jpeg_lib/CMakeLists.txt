cmake_minimum_required(VERSION 3.8)
project(qrb_offline_jpeg_lib VERSION 1.0.0)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -g -std=c++17)
endif()

include_directories(include)

# add targets
add_library(${PROJECT_NAME} SHARED
  src/dma_buffer.cpp
  src/offline_jpeg_common.cpp
  src/offline_jpeg.cpp
)

target_link_libraries(${PROJECT_NAME}
  dmabufheap
  qmmf_recorder_client
)

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# install headers
install(FILES
  include/${PROJECT_NAME}/dma_buffer.hpp
  include/${PROJECT_NAME}/offline_jpeg_common.hpp
  include/${PROJECT_NAME}/offline_jpeg.hpp
  DESTINATION include/${PROJECT_NAME}
)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION bin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)