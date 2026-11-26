/**
 * Host stand-in for the ESP32 HTTPClient, backed by libcurl.
 * SIM_SONOS_HOST, when set, swaps the host:port of every request,
 * which lets the simulator talk to a fake Sonos instead of the real one.
 */

#pragma once

#include <cstdlib>
#include <curl/curl.h>
#include "Arduino.h"

class HTTPClient {
public:
  void begin(const String& target) { url = withHostOverride(target.value); }
  void setTimeout(uint16_t ms) { timeoutMs = ms; }

  void addHeader(const String& name, const String& value) {
    headers = curl_slist_append(headers, (name.value + ": " + value.value).c_str());
  }

  int POST(const String& body) {
    CURL* curl = curl_easy_init();
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, static_cast<long>(timeoutMs));
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, collect);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

    long status = -1;
    if (curl_easy_perform(curl) == CURLE_OK) {
      curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    }

    curl_easy_cleanup(curl);
    return static_cast<int>(status);
  }

  String getString() const { return response; }

  void end() {
    curl_slist_free_all(headers);
    headers = nullptr;
    response.clear();
  }

private:
  static size_t collect(char* data, size_t size, size_t count, void* target) {
    static_cast<std::string*>(target)->append(data, size * count);
    return size * count;
  }

  static std::string withHostOverride(const std::string& target) {
    const char* host = std::getenv("SIM_SONOS_HOST");
    if (!host) return target;

    auto hostStart = target.find("://") + 3;
    auto pathStart = target.find('/', hostStart);
    return target.substr(0, hostStart) + host + target.substr(pathStart);
  }

  std::string url;
  std::string response;
  curl_slist* headers = nullptr;
  uint16_t timeoutMs = 5000;
};
