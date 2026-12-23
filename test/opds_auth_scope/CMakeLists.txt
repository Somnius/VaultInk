add_executable(OpdsAuthScopeTest
  OpdsAuthScopeTest.cpp
  ${REPO_ROOT}/src/util/UrlUtils.cpp
)

# ResumableFetch.h includes the HTTP client, which needs the socket stubs of test/secure_http.
target_include_directories(OpdsAuthScopeTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../secure_http/stubs
  ${REPO_ROOT}/src
  ${REPO_ROOT}/freeink-sdk/libs/network/SecureNet/include
  ${REPO_ROOT}/freeink-sdk/libs/network/Opds/include
)

target_link_libraries(OpdsAuthScopeTest PRIVATE
  GTest::gtest_main
)

gtest_discover_tests(OpdsAuthScopeTest)
