#include "../incl/HttpRequest.hpp"
#include <sstream>
#include <cstdlib>
#include <algorithm>
#include <vector>

HttpRequest::HttpRequest() : _hasBody(false), _parseResult(SUCCESS) {}

HttpRequest::~HttpRequest() {}

static void trim_helper(std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        str.clear();
        return;
    }
    size_t last = str.find_last_not_of(" \t\r\n");
    str = str.substr(first, (last - first + 1));
}

static std::vector<std::string> splitLines_helper(const std::string& str) {
    std::vector<std::string> lines;
    std::stringstream ss(str);
    std::string line;
    while (std::getline(ss, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        lines.push_back(line);
    }
    return lines;
}

ParseResult HttpRequest::parseRequest(const std::string& rawRequest) {
    _parseResult = SUCCESS;
    _headers.clear();
    _body.clear();
    
    if (rawRequest.empty()) {
        return _parseResult = BAD_REQUEST_400;
    }
    
    size_t headerEndPos = rawRequest.find("\r\n\r\n");
    if (headerEndPos == std::string::npos) {
        headerEndPos = rawRequest.find("\n\n");
        if (headerEndPos == std::string::npos) {
            return INCOMPLETE;
        }
    }
    
    std::string headerSection = rawRequest.substr(0, headerEndPos);
    std::vector<std::string> lines = splitLines_helper(headerSection);
    
    if (lines.empty()) return _parseResult = BAD_REQUEST_400;

    std::stringstream ss(lines[0]);
    ss >> _requestLine.method >> _requestLine.requestTarget >> _requestLine.protocolVersion;

    for (size_t i = 1; i < lines.size(); ++i) {
        std::string line = lines[i];
        if (line.empty()) continue;
        
        size_t colonPos = line.find(':');
        if (colonPos != std::string::npos) {
            std::string key = line.substr(0, colonPos);
            std::string value = line.substr(colonPos + 1);
            trim_helper(key);
            trim_helper(value);
            std::transform(key.begin(), key.end(), key.begin(), ::tolower);
            _headers[key] = value;
        }
    }

    if (_headers.count("content-length")) {
        size_t contentLength = std::atoi(_headers["content-length"].c_str());
        size_t headerSize = headerEndPos + 4; 
        
        if (rawRequest.length() < headerSize + contentLength) {
            return INCOMPLETE;
        }
        
        _body = rawRequest.substr(headerSize, contentLength);
        _hasBody = true;
    }

    return _parseResult;
}

std::string HttpRequest::getMethod() const { return _requestLine.method; }
std::string HttpRequest::getTarget() const { 
    std::string target = _requestLine.requestTarget;
    size_t pos = target.find('?');
    if (pos != std::string::npos)
        return target.substr(0, pos);
    return target;
}
std::string HttpRequest::getPath() const { return getTarget(); }
std::string HttpRequest::getProtocol() const { return _requestLine.protocolVersion; }
std::string HttpRequest::getBody() const { return _body; }
ParseResult HttpRequest::getParseResult() const { return _parseResult; }

int HttpRequest::getStatusCode() const {
    switch (_parseResult) {
        case SUCCESS: return 200;
        case BAD_REQUEST_400: return 400;
        case REQUEST_ENTITY_TOO_LARGE_413: return 413;
        case REQUEST_URI_TOO_LONG_414: return 414;
        case NOT_IMPLEMENTED_501: return 501;
        default: return 400;
    }
}

std::string HttpRequest::getHeader(const std::string& key) const {
    std::string lowerKey = key;
    std::transform(lowerKey.begin(), lowerKey.end(), lowerKey.begin(), ::tolower);
    if (_headers.count(lowerKey)) {
        return _headers.at(lowerKey);
    }
    return "";
}

std::string HttpRequest::getQuery() const {
    std::string target = _requestLine.requestTarget;
    size_t pos = target.find('?');
    if (pos != std::string::npos)
        return target.substr(pos + 1);
    return "";
}

std::string HttpRequest::getMethodStr() const { return _requestLine.method; }

void HttpRequest::printDebug() const {
    std::cout << "=== HTTP REQUEST DEBUG ===" << std::endl;
    std::cout << "Method:   " << _requestLine.method << std::endl;
    std::cout << "Target:   " << _requestLine.requestTarget << std::endl;
    std::cout << "Status:   " << getStatusCode() << std::endl;
    std::cout << "Headers:" << std::endl;
    std::map<std::string, std::string>::const_iterator it;
    for (it = _headers.begin(); it != _headers.end(); ++it) {
        std::cout << "  " << it->first << ": " << it->second << std::endl;
    }
    std::cout << "==========================" << std::endl;
}
