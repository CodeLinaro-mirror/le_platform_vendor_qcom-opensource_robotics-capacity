cmake_minimum_required(VERSION 3.8)
project(qrb_voice_activation VERSION 1.0.0)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -std=c++17)
endif()

set(QRB_VA_INCLUDE
  ${SYSROOT_INCDIR}/pal
  ${SYSROOT_INCDIR}/audio-listen
  ${SYSROOT_INCDIR}/pa_pal_voiceui
  include
)
include_directories(${QRB_VA_INCLUDE})

# add targets
add_library(${PROJECT_NAME} SHARED
  src/voice_activation.cpp
)

target_link_libraries(${PROJECT_NAME} papalvoiceui)

set_target_properties(${PROJECT_NAME} PROPERTIES VERSION ${PROJECT_VERSION} SOVERSION 1)

# install headers
file(GLOB HEADER_FILES "include/${PROJECT_NAME}/*.hpp")
install(FILES ${HEADER_FILES}
  DESTINATION include/${PROJECT_NAME}
)

install(TARGETS ${PROJECT_NAME}
  EXPORT ${PROJECT_NAME}Config
  RUNTIME DESTINATION bin
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
)

install(EXPORT ${PROJECT_NAME}Config DESTINATION share/${PROJECT_NAME}/cmake)
