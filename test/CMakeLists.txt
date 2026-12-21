cmake_minimum_required (VERSION 3.10)

include_directories (${CMAKE_SOURCE_DIR}
                     ${CMAKE_SOURCE_DIR}/src
                     ${CMAKE_SOURCE_DIR}/src/libshared/src
                     ${CMAKE_SOURCE_DIR}/test)

include_directories (${CMAKE_INSTALL_PREFIX}/include)
link_directories(${CMAKE_INSTALL_PREFIX}/lib)

set (test_SRCS rule.t)

# 'test' is CMake's own name. The *.t scripts need Python 2.7 (run_all).
add_custom_target (check COMMAND rule.t
                         COMMAND ${CMAKE_COMMAND} -E env CLOG=$<TARGET_FILE:clog_executable>
                                 python3 -m pytest -q ${CMAKE_SOURCE_DIR}/test/test_color_input.py
                                         ${CMAKE_SOURCE_DIR}/test/test_tw_clog.py
                         DEPENDS ${test_SRCS} clog_executable)

foreach (src_FILE ${test_SRCS})
  add_executable (${src_FILE} "${src_FILE}.cpp" test.cpp)
  target_link_libraries (${src_FILE} clog libshared ${CLOG_LIBRARIES})
endforeach (src_FILE)

configure_file(run_all run_all COPYONLY)
configure_file(problems problems COPYONLY)

