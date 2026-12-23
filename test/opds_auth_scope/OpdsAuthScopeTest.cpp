#include <gtest/gtest.h>

#include <string>

#include "activities/browser/OpdsAuthScope.h"
#include "activities/browser/OpdsScopedTransport.h"

namespace fo = freeink::opds;

TEST(OpdsAuthScope, SameOrigin) {
  EXPECT_TRUE(opdsMaySendAuth("https://books.example/opds", "https://books.example/cover.jpg"));
  EXPECT_TRUE(opdsMaySendAuth("https://Books.Example/opds", "https://books.example:443/a?b#c"));
  EXPECT_TRUE(opdsMaySendAuth("http://nas:8080/opds", "http://nas:8080/get/1"));
  EXPECT_TRUE(opdsMaySendAuth("nas.local:8080/opds", "http://nas.local:8080/get/1"));  // no scheme saved
  EXPECT_TRUE(opdsMaySendAuth("nas.local", "http://nas.local:80/"));
}

TEST(OpdsAuthScope, HttpMayMoveToHttpsOnTheDefaultPorts) {
  EXPECT_TRUE(opdsMaySendAuth("http://books.example/opds", "https://books.example/a"));
  EXPECT_TRUE(opdsMaySendAuth("books.example", "https://books.example:443/a"));
  EXPECT_FALSE(opdsMaySendAuth("http://books.example/opds", "https://books.example:8443/a"));
  EXPECT_FALSE(opdsMaySendAuth("http://books.example:8080/opds", "https://books.example/a"));
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "http://books.example/a"));
}

TEST(OpdsAuthScope, OtherServers) {
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "https://images.example/c.jpg"));
  EXPECT_FALSE(opdsMaySendAuth("http://books.example/opds", "https://images.example/c.jpg"));
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "https://books.example.evil/c.jpg"));
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "https://books.example@evil.example/c.jpg"));
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "https://evil.example:443@books.example/c.jpg"));
  EXPECT_FALSE(opdsMaySendAuth("http://books.example/opds", "http://evil.example:80@books.example?c"));
  EXPECT_TRUE(opdsMaySendAuth("https://books.example/opds", "https://books.example/by/a@b?c=d@e"));
  EXPECT_FALSE(opdsMaySendAuth("http://nas:8080/opds", "http://nas:8081/get/1"));
  EXPECT_FALSE(opdsMaySendAuth("https://books.example/opds", "/relative"));
  EXPECT_FALSE(opdsMaySendAuth("", ""));
}

namespace {
struct FakeTransport : fo::OpdsTransport {
  fo::HttpAuth auth;
  bool capture = false;
  int status = 401;

  fo::HttpResult get(const std::string&, const fo::HttpAuth& a, const char*, const char*, bool captureErrorBody,
                     const fo::OpdsDataSink&) override {
    auth = a;
    capture = captureErrorBody;
    return {status == 200, status};
  }
  bool postForm(const std::string&, const std::string&, std::string&, int&) override { return true; }
  std::string resolveUrl(const std::string&, const std::string& ref) override { return ref; }
};
}  // namespace

TEST(OpdsScopedTransport, CredentialsStayWithTheCatalog) {
  FakeTransport inner;
  OpdsScopedTransport scoped(inner);
  scoped.setServer("https://books.example/opds");
  const fo::HttpAuth auth{"lef", "secret", "token", {{"X-Key", "k"}}};
  const fo::OpdsDataSink sink = [](const uint8_t*, size_t) { return true; };

  EXPECT_EQ(scoped.get("https://books.example/a", auth, nullptr, nullptr, true, sink).status, 401);
  EXPECT_EQ(inner.auth.username, "lef");
  EXPECT_EQ(inner.auth.bearer, "token");
  EXPECT_EQ(inner.auth.headers.size(), 1u);
  EXPECT_TRUE(inner.capture);

  // Another host gets nothing, and cannot ask the client to sign in.
  EXPECT_EQ(scoped.get("https://other.example/a", auth, nullptr, nullptr, true, sink).status, 403);
  EXPECT_TRUE(inner.auth.username.empty());
  EXPECT_TRUE(inner.auth.password.empty());
  EXPECT_TRUE(inner.auth.bearer.empty());
  EXPECT_TRUE(inner.auth.headers.empty());
  EXPECT_FALSE(inner.capture);

  inner.status = 200;
  EXPECT_TRUE(scoped.get("https://other.example/a", auth, nullptr, nullptr, false, sink).ok);
}
