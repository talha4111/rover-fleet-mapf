#include "roverfleet/HttpServer.hpp"
#include "roverfleet/Benchmark.hpp"
#include "roverfleet/GridMap.hpp"
#include "roverfleet/Json.hpp"
#include "roverfleet/Simulation.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
constexpr SocketHandle INVALID_SOCK = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
constexpr SocketHandle INVALID_SOCK = -1;
#endif

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

namespace roverfleet {

namespace {

void closeSocket(SocketHandle sock) {
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif
}

std::string buildHttpResponse(
    int statusCode,
    const std::string& statusText,
    const std::string& contentType,
    const std::string& body) {

    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    return oss.str();
}

std::string mimeTypeForPath(const std::string& path) {
    auto endsWith = [&](const std::string& ext) {
        return path.size() >= ext.size() &&
               path.compare(path.size() - ext.size(), ext.size(), ext) == 0;
    };
    if (endsWith(".html")) return "text/html; charset=utf-8";
    if (endsWith(".css"))  return "text/css; charset=utf-8";
    if (endsWith(".js"))   return "application/javascript; charset=utf-8";
    if (endsWith(".json")) return "application/json; charset=utf-8";
    if (endsWith(".svg"))  return "image/svg+xml";
    if (endsWith(".png"))  return "image/png";
    return "text/plain; charset=utf-8";
}

bool readFileText(const fs::path& p, std::string& out) {
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream oss;
    oss << ifs.rdbuf();
    out = oss.str();
    return true;
}

std::string toLowerAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

} // namespace

HttpServer::HttpServer(int port, std::string webDir, std::string mapsDir)
    : port_(port), webDir_(std::move(webDir)), mapsDir_(std::move(mapsDir)) {}

std::string HttpServer::handleRequest(const std::string& rawRequest) const {
    size_t headerEnd = rawRequest.find("\r\n\r\n");
    std::string headerPart = (headerEnd != std::string::npos) ? rawRequest.substr(0, headerEnd) : rawRequest;
    std::string body = (headerEnd != std::string::npos) ? rawRequest.substr(headerEnd + 4) : "";

    std::istringstream hss(headerPart);
    std::string method, target, version;
    hss >> method >> target >> version;

    // Strip query string if present
    size_t qPos = target.find('?');
    if (qPos != std::string::npos) {
        target = target.substr(0, qPos);
    }

    if (method == "OPTIONS") {
        return buildHttpResponse(204, "No Content", "text/plain", "");
    }

    if (method == "GET" && target == "/api/health") {
        return buildHttpResponse(200, "OK", "application/json",
            "{\"status\":\"ok\",\"engine\":\"RoverFleet C++20\"}");
    }

    if (method == "GET" && target == "/api/presets") {
        std::vector<fs::path> mapFiles;
        std::error_code ec;
        if (fs::exists(mapsDir_, ec)) {
            for (const auto& entry : fs::directory_iterator(mapsDir_, ec)) {
                if (entry.is_regular_file() && entry.path().extension() == ".map") {
                    mapFiles.push_back(entry.path());
                }
            }
        }
        std::sort(mapFiles.begin(), mapFiles.end());

        std::ostringstream oss;
        oss << "{\"presets\":[";
        bool first = true;
        for (const auto& p : mapFiles) {
            std::string content;
            if (!readFileText(p, content)) continue;
            if (!first) oss << ",";
            first = false;
            oss << "{\"name\":\"" << jsonEscape(p.stem().string()) << "\","
                << "\"file\":\"" << jsonEscape(p.filename().string()) << "\","
                << "\"mapText\":\"" << jsonEscape(content) << "\"}";
        }
        oss << "]}";
        return buildHttpResponse(200, "OK", "application/json", oss.str());
    }

    if (method == "POST" && target == "/api/solve") {
        std::string algorithm = "cbs";
        (void)jsonExtractString(body, "algorithm", algorithm);

        std::string mapText;
        if (!jsonExtractString(body, "mapText", mapText)) {
            return buildHttpResponse(400, "Bad Request", "application/json",
                "{\"error\":\"Missing 'mapText' field in JSON body.\"}");
        }

        try {
            GridMap map = GridMap::fromText(mapText, "web_editor");
            MapfSolution sol = Simulation::solveWithAlgorithm(map, algorithm);
            return buildHttpResponse(200, "OK", "application/json",
                Simulation::solutionToJson(map, sol));
        } catch (const MapParseException& ex) {
            return buildHttpResponse(400, "Bad Request", "application/json",
                "{\"error\":\"" + jsonEscape(ex.what()) + "\",\"line\":" + std::to_string(ex.lineNumber()) + "}");
        } catch (const std::exception& ex) {
            return buildHttpResponse(500, "Internal Server Error", "application/json",
                "{\"error\":\"" + jsonEscape(ex.what()) + "\"}");
        }
    }

    if (method == "POST" && target == "/api/benchmark") {
        std::string mapText;
        std::string mapName = "current_map";
        (void)jsonExtractString(body, "mapName", mapName);
        if (!jsonExtractString(body, "mapText", mapText)) {
            return buildHttpResponse(400, "Bad Request", "application/json",
                "{\"error\":\"Missing 'mapText' field in JSON body.\"}");
        }

        try {
            GridMap map = GridMap::fromText(mapText, mapName);
            auto rows = Benchmark::runOnMap(map, mapName);
            return buildHttpResponse(200, "OK", "application/json", Benchmark::toJson(rows));
        } catch (const std::exception& ex) {
            return buildHttpResponse(400, "Bad Request", "application/json",
                "{\"error\":\"" + jsonEscape(ex.what()) + "\"}");
        }
    }

    if (method == "POST" && target == "/api/generate") {
        double w = 14, h = 9, r = 5, e = 22, seed = 42, density = 0.35;
        (void)jsonExtractNumber(body, "width", w);
        (void)jsonExtractNumber(body, "height", h);
        (void)jsonExtractNumber(body, "rovers", r);
        (void)jsonExtractNumber(body, "energy", e);
        (void)jsonExtractNumber(body, "seed", seed);
        (void)jsonExtractNumber(body, "density", density);

        GridMap map = GridMap::generateProcedural(
            static_cast<int>(w),
            static_cast<int>(h),
            static_cast<int>(r),
            static_cast<int>(e),
            static_cast<uint32_t>(seed),
            density);

        return buildHttpResponse(200, "OK", "application/json",
            "{\"mapText\":\"" + jsonEscape(map.toMapText()) + "\"}");
    }

    // Static file serving from web/
    if (method == "GET") {
        std::string relPath = (target == "/") ? "index.html" : target.substr(1);
        if (relPath.find("..") != std::string::npos) {
            return buildHttpResponse(403, "Forbidden", "text/plain", "Forbidden");
        }
        fs::path fullPath = fs::path(webDir_) / relPath;
        std::string content;
        if (readFileText(fullPath, content)) {
            return buildHttpResponse(200, "OK", mimeTypeForPath(relPath), content);
        }
    }

    return buildHttpResponse(404, "Not Found", "application/json", "{\"error\":\"Not Found\"}");
}

int HttpServer::run() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed.\n";
        return 1;
    }
#endif

    SocketHandle serverSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSock == INVALID_SOCK) {
        std::cerr << "Failed to create TCP socket.\n";
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<uint16_t>(port_));

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "Failed to bind 127.0.0.1:" << port_ << "\n";
        closeSocket(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    if (listen(serverSock, 16) != 0) {
        std::cerr << "Failed to listen on port " << port_ << "\n";
        closeSocket(serverSock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    std::cout << "RoverFleet MAPF C++20 Engine running at http://localhost:" << port_ << "\n";
    std::cout << "Serving web assets from: " << webDir_ << "\n";
    std::cout << "Press Ctrl+C to stop.\n" << std::flush;

    while (true) {
        SocketHandle clientSock = accept(serverSock, nullptr, nullptr);
        if (clientSock == INVALID_SOCK) {
            continue;
        }

        std::string request;
        char buf[4096];
        size_t expectedBodyLen = 0;
        bool headersParsed = false;

        while (true) {
            int received = recv(clientSock, buf, sizeof(buf), 0);
            if (received <= 0) break;
            request.append(buf, received);

            if (!headersParsed) {
                size_t headerEnd = request.find("\r\n\r\n");
                if (headerEnd != std::string::npos) {
                    headersParsed = true;
                    std::string lowerHdr = toLowerAscii(request.substr(0, headerEnd));
                    size_t clPos = lowerHdr.find("content-length:");
                    if (clPos != std::string::npos) {
                        size_t valStart = clPos + 15;
                        size_t lineEnd = lowerHdr.find("\r\n", valStart);
                        std::string lenStr = lowerHdr.substr(valStart, lineEnd - valStart);
                        try {
                            expectedBodyLen = static_cast<size_t>(std::stoul(lenStr));
                        } catch (...) {
                            expectedBodyLen = 0;
                        }
                    }
                    if (request.size() - (headerEnd + 4) >= expectedBodyLen) {
                        break;
                    }
                }
            } else {
                size_t headerEnd = request.find("\r\n\r\n");
                if (request.size() - (headerEnd + 4) >= expectedBodyLen) {
                    break;
                }
            }
        }

        if (!request.empty()) {
            std::string response = handleRequest(request);
            size_t totalSent = 0;
            while (totalSent < response.size()) {
                int sent = send(
                    clientSock,
                    response.data() + totalSent,
                    static_cast<int>(response.size() - totalSent),
                    0);
                if (sent <= 0) break;
                totalSent += static_cast<size_t>(sent);
            }
        }

        closeSocket(clientSock);
    }

    closeSocket(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

} // namespace roverfleet
