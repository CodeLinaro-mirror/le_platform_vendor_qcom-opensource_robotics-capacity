cmake_minimum_required(VERSION 3.8)
project(qrb_colorspace_convert_lib VERSION 1.0.0)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -g -std=c++17)
endif()

include_directories(include)

# add targets
add_library(${PROJECT_NAME} SHARED
  src/opengles_common.cpp
  src/colorspace_convert.cpp
)

target_link_libraries(${PROJECT_NAME}
  EGL
  GLESv2
)

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# install headers
install(FILES
  include/${PROJECT_NAME}/colorspace_convert.hpp
  include/${PROJECT_NAME}/opengles_common.hpp
  DESTINATION include/${PROJECT_NAME}
)

install(TARGETS ${PROJECT_NAME}
  RUNTIME DESTINATION bin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)

if(BUILD_TESTING)

  include_directories(test/include)

  macro(add_test_module module)
    add_executable(${module}_test
      test/src/${module}_test.cpp
    )
    install(TARGETS
      ${module}_test
      DESTINATION bin/
    )
  endmacro(add_test_module)

  add_test_module(opengles)
  target_link_libraries(opengles_test
    ${PROJECT_NAME}
  )

endif()
