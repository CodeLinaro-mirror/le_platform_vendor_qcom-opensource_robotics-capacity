cmake_minimum_required(VERSION 3.8)
project(qrb_audio_common_lib VERSION 1.0.0)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -g -std=c++17)
endif()

include_directories(include)

# add targets
add_library(${PROJECT_NAME} SHARED
  src/audio_common.cpp
  src/playback_stream.cpp
  src/capture_stream.cpp
  src/audio_common_wrapper.cpp
)

target_link_libraries(${PROJECT_NAME}
  pulse
  sndfile
)

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# install headers
file(GLOB HEADER_FILES "include/${PROJECT_NAME}/*.hpp")
install(FILES ${HEADER_FILES}
  DESTINATION include/${PROJECT_NAME}
)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION bin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)