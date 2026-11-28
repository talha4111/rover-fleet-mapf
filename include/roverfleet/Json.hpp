#pragma once

#include <sstream>
#include <string>

namespace roverfleet {

inline std::string jsonEscape(const std::string& input) {
    std::ostringstream oss;
    for (unsigned char c : input) {
        switch (c) {
            case '"':  oss << "\\\""; break;
            case '\\': oss << "\\\\"; break;
            case '\b': oss << "\\b"; break;
            case '\f': oss << "\\f"; break;
            case '\n': oss << "\\n"; break;
            case '\r': oss << "\\r"; break;
            case '\t': oss << "\\t"; break;
            default:
                if (c < 0x20) {
                    oss << "\\u00";
                    const char hex[] = "0123456789abcdef";
                    oss << hex[(c >> 4) & 0xF] << hex[c & 0xF];
                } else {
                    oss << static_cast<char>(c);
                }
        }
    }
    return oss.str();
}

// Extracts a JSON string value for a given key from a flat/simple JSON object payload.
inline bool jsonExtractString(const std::string& json, const std::string& key, std::string& outVal) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return false;

    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) {
        ++pos;
    }
    if (pos >= json.size() || json[pos] != '"') return false;
    ++pos;

    std::string result;
    while (pos < json.size()) {
        char c = json[pos++];
        if (c == '"') {
            outVal = result;
            return true;
        }
        if (c == '\\' && pos < json.size()) {
            char esc = json[pos++];
            switch (esc) {
                case '"':  result.push_back('"'); break;
                case '\\': result.push_back('\\'); break;
                case '/':  result.push_back('/'); break;
                case 'b':  result.push_back('\b'); break;
                case 'f':  result.push_back('\f'); break;
                case 'n':  result.push_back('\n'); break;
                case 'r':  result.push_back('\r'); break;
                case 't':  result.push_back('\t'); break;
                default:   result.push_back(esc); break;
            }
        } else {
            result.push_back(c);
        }
    }
    return false;
}

inline bool jsonExtractNumber(const std::string& json, const std::string& key, double& outVal) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = json.find(pattern);
    if (pos == std::string::npos) return false;

    pos = json.find(':', pos + pattern.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '\r' || json[pos] == '\n')) {
        ++pos;
    }
    if (pos >= json.size()) return false;

    size_t endPos = pos;
    while (endPos < json.size() &&
           (std::isdigit(static_cast<unsigned char>(json[endPos])) ||
            json[endPos] == '-' || json[endPos] == '+' || json[endPos] == '.')) {
        ++endPos;
    }
    if (endPos == pos) return false;

    try {
        outVal = std::stod(json.substr(pos, endPos - pos));
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace roverfleet
