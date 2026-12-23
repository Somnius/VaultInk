#pragma once

#include <OpdsTransport.h>

#include <string>

#include "OpdsAuthScope.h"

// Keeps a catalog's credentials with the catalog: a GET to another origin goes out without them, and
// a 401 from there is reported as 403, so the client neither signs in to that host nor renews a token
// because of it. Token and login requests pass through unchanged.
class OpdsScopedTransport final : public freeink::opds::OpdsTransport {
 public:
  explicit OpdsScopedTransport(freeink::opds::OpdsTransport& inner) : inner(inner) {}

  void setServer(const std::string& url) { serverUrl = url; }

  freeink::opds::HttpResult get(const std::string& url, const freeink::opds::HttpAuth& auth, const char* accept,
                                const char* acceptLanguage, const bool captureErrorBody,
                                const freeink::opds::OpdsDataSink& onChunk) override {
    if (opdsMaySendAuth(serverUrl, url)) {
      return inner.get(url, auth, accept, acceptLanguage, captureErrorBody, onChunk);
    }
    auto result = inner.get(url, freeink::opds::HttpAuth{}, accept, acceptLanguage, false, onChunk);
    if (result.status == 401) result.status = 403;
    return result;
  }

  bool postForm(const std::string& url, const std::string& body, std::string& outResponse, int& outStatus) override {
    return inner.postForm(url, body, outResponse, outStatus);
  }

  std::string resolveUrl(const std::string& base, const std::string& ref) override {
    return inner.resolveUrl(base, ref);
  }

 private:
  freeink::opds::OpdsTransport& inner;
  std::string serverUrl;
};
