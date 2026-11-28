#pragma once

#include <string>

namespace roverfleet {

class HttpServer {
private:
    int port_;
    std::string webDir_;
    std::string mapsDir_;

    std::string handleRequest(const std::string& rawRequest) const;

public:
    HttpServer(int port, std::string webDir, std::string mapsDir);
    int run();
};

} // namespace roverfleet
