add_executable(FileDatesTest
  FileDatesTest.cpp
)

target_include_directories(FileDatesTest PRIVATE
  ${REPO_ROOT}/src
)

target_link_libraries(FileDatesTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(FileDatesTest)
