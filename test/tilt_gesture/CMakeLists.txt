add_executable(TiltGestureTest
  TiltGestureTest.cpp
)

target_include_directories(TiltGestureTest PRIVATE
  ${REPO_ROOT}/lib/hal
)

target_link_libraries(TiltGestureTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(TiltGestureTest)
