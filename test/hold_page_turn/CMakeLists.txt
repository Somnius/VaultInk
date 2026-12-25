add_executable(HoldPageTurnTest
  HoldPageTurnTest.cpp
)

target_include_directories(HoldPageTurnTest PRIVATE
  ${REPO_ROOT}/src
)

target_link_libraries(HoldPageTurnTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(HoldPageTurnTest)
