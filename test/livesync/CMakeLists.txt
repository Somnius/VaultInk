# mbedtls: the copy ESP-IDF ships (what the device builds with), else the same release from GitHub.
file(GLOB _espidf_mbedtls LIST_DIRECTORIES true
     "$ENV{HOME}/.platformio-ci/packages/framework-espidf/components/mbedtls/mbedtls"
     "$ENV{HOME}/.platformio/packages/framework-espidf/components/mbedtls/mbedtls")
include(FetchContent)
if(_espidf_mbedtls)
  list(GET _espidf_mbedtls 0 MBEDTLS_DIR)
else()
  FetchContent_Declare(mbedtls_src GIT_REPOSITORY https://github.com/Mbed-TLS/mbedtls.git GIT_TAG v3.6.6
                       GIT_SHALLOW TRUE GIT_SUBMODULES "")
  FetchContent_Populate(mbedtls_src)
  set(MBEDTLS_DIR ${mbedtls_src_SOURCE_DIR})
endif()

file(GLOB MBEDTLS_SOURCES ${MBEDTLS_DIR}/library/*.c)  # its default config needs most of the library
add_library(livesync_mbedtls STATIC ${MBEDTLS_SOURCES})
target_include_directories(livesync_mbedtls PUBLIC ${MBEDTLS_DIR}/include)
target_compile_options(livesync_mbedtls PRIVATE -w)

add_executable(LiveSyncCryptoTest
  LiveSyncCryptoTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
)
target_include_directories(LiveSyncCryptoTest PRIVATE ${REPO_ROOT}/lib/LiveSync)
target_link_libraries(LiveSyncCryptoTest PRIVATE livesync_mbedtls GTest::gtest_main)
gtest_discover_tests(LiveSyncCryptoTest)

FetchContent_Declare(arduinojson GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git GIT_TAG v7.4.2
                     GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(arduinojson)
# The firmware builds ArduinoJson with 4-byte string lengths (platformio.ini): a chunk is one JSON
# string and passes the 65,535 characters of the default.
add_compile_definitions(ARDUINOJSON_STRING_LENGTH_SIZE=4)

add_executable(LiveSyncPullTest
  LiveSyncPullTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
)
target_include_directories(LiveSyncPullTest PRIVATE ${REPO_ROOT}/lib/LiveSync)
target_compile_definitions(LiveSyncPullTest PRIVATE LIVESYNC_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixture"
                           DEMO_VAULT_DIR="${REPO_ROOT}/demo-vault/VaultInk Demo")
target_link_libraries(LiveSyncPullTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncPullTest)

add_executable(LiveSyncEngineTest
  LiveSyncEngineTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncEngine.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncProfiles.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(LiveSyncEngineTest PRIVATE ${REPO_ROOT}/lib/LiveSync ${REPO_ROOT}/lib/Utf8)
target_compile_definitions(LiveSyncEngineTest PRIVATE LIVESYNC_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixture"
                           DEMO_VAULT_DIR="${REPO_ROOT}/demo-vault/VaultInk Demo")
target_link_libraries(LiveSyncEngineTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncEngineTest)

add_executable(LiveSyncIdsTest
  LiveSyncIdsTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(LiveSyncIdsTest PRIVATE ${REPO_ROOT}/lib/LiveSync ${REPO_ROOT}/lib/Utf8)
target_compile_definitions(LiveSyncIdsTest PRIVATE LIVESYNC_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixture")
target_link_libraries(LiveSyncIdsTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncIdsTest)

add_executable(LiveSyncPushTest
  LiveSyncPushTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPush.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncProfiles.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncEngine.cpp
)
target_include_directories(LiveSyncPushTest PRIVATE ${REPO_ROOT}/lib/LiveSync ${REPO_ROOT}/lib/Utf8)
target_link_libraries(LiveSyncPushTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncPushTest)

add_executable(LiveSyncSetupTest LiveSyncSetupTest.cpp)
target_include_directories(LiveSyncSetupTest PRIVATE ${REPO_ROOT}/lib/LiveSync)
target_link_libraries(LiveSyncSetupTest PRIVATE GTest::gtest_main)
gtest_discover_tests(LiveSyncSetupTest)

add_executable(LiveSyncProfilesTest
  LiveSyncProfilesTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncProfiles.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncEngine.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(LiveSyncProfilesTest PRIVATE ${REPO_ROOT}/lib/LiveSync ${REPO_ROOT}/lib/Utf8)
target_link_libraries(LiveSyncProfilesTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncProfilesTest)

# A sync over the SDK's HTTP client and fake sockets: connections after an answer that was cut.
add_executable(LiveSyncConnectionTest
  LiveSyncConnectionTest.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncEngine.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncProfiles.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(LiveSyncConnectionTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/netstubs
  ${REPO_ROOT}/test/secure_http/stubs
  ${REPO_ROOT}/freeink-sdk/libs/network/SecureNet/include
  ${REPO_ROOT}/lib/LiveSync
  ${REPO_ROOT}/lib/Utf8
)
target_compile_definitions(LiveSyncConnectionTest PRIVATE LIVESYNC_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixture"
                           DEMO_VAULT_DIR="${REPO_ROOT}/demo-vault/VaultInk Demo")
target_link_libraries(LiveSyncConnectionTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(LiveSyncConnectionTest)

# Notes changed on the device (src/util/VaultEdit) over an in-memory card.
add_executable(VaultEditTest
  VaultEditTest.cpp
  ${REPO_ROOT}/src/util/VaultEdit.cpp
  ${REPO_ROOT}/lib/Vault/TaskToggle.cpp
  ${REPO_ROOT}/lib/Vault/TextFold.cpp
  ${REPO_ROOT}/lib/Vault/VaultIndex.cpp
  ${REPO_ROOT}/lib/Vault/VaultLink.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncCrypto.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncPull.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncEngine.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncIds.cpp
  ${REPO_ROOT}/lib/LiveSync/LiveSyncProfiles.cpp
  ${REPO_ROOT}/lib/Utf8/Utf8.cpp
)
target_include_directories(VaultEditTest BEFORE PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/editstubs
  ${REPO_ROOT}/lib/LiveSync
  ${REPO_ROOT}/lib/Utf8
  ${REPO_ROOT}/lib/Vault
  ${REPO_ROOT}/src
)
target_link_libraries(VaultEditTest PRIVATE livesync_mbedtls ArduinoJson GTest::gtest_main)
gtest_discover_tests(VaultEditTest)
