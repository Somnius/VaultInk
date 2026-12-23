if(NOT TARGET ArduinoJson)
  FetchContent_Declare(arduinojson GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git GIT_TAG v7.4.2
                       GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(arduinojson)
endif()

add_executable(BookmarkFileTest
  BookmarkFileTest.cpp
  ${REPO_ROOT}/src/util/BookCacheUtils.cpp
  ${REPO_ROOT}/src/util/BookmarkFile.cpp
  ${REPO_ROOT}/src/util/BookmarkUtil.cpp
  ${REPO_ROOT}/lib/Serialization/PersistableStore.cpp
  ${REPO_ROOT}/lib/FsHelpers/FsHelpers.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
# stubs first: they stand in for the card, the String class and the stores a moved book touches.
target_include_directories(BookmarkFileTest PRIVATE stubs ${REPO_ROOT}/lib/FsHelpers ${REPO_ROOT}/lib/Utf8
                           ${REPO_ROOT}/lib/Serialization ${REPO_ROOT}/src ${REPO_ROOT}/lib/hal)
target_compile_definitions(BookmarkFileTest PRIVATE ARDUINOJSON_ENABLE_ARDUINO_STRING=1)
target_link_libraries(BookmarkFileTest PRIVATE crosspoint_test_common ArduinoJson GTest::gtest_main)
gtest_discover_tests(BookmarkFileTest)
