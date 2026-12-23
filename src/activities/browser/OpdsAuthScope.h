#pragma once

#include <ResumableFetch.h>

#include <string>

#include "util/UrlUtils.h"

// Whether a request to `url` may carry the login, token and custom headers saved for the catalog at
// `serverUrl`: the same scheme, host and port, or the same host moved from http (80) to https (443).
// A feed can link anywhere, so every link is checked. `serverUrl` may have no scheme (http then).
inline bool opdsMaySendAuth(const std::string& serverUrl, const std::string& url) {
  // "https://a:443@b/": the client connects to a, fetchOrigin() says b. No login for such a link.
  const size_t host = url.find("://");
  if (host != std::string::npos &&
      url.substr(host + 3, url.find_first_of("/?#", host + 3) - host - 3).find('@') != std::string::npos) {
    return false;
  }
  const std::string home = freeink::fetchOrigin(UrlUtils::ensureProtocol(serverUrl));
  const std::string target = freeink::fetchOrigin(url);
  if (home.empty() || target.empty()) return false;
  if (home == target) return true;
  constexpr size_t HTTP = sizeof("http://") - 1;
  constexpr size_t PORT = sizeof(":80") - 1;
  if (home.compare(0, HTTP, "http://") != 0 || home.compare(home.size() - PORT, PORT, ":80") != 0) return false;
  return target == "https://" + home.substr(HTTP, home.size() - HTTP - PORT) + ":443";
}
