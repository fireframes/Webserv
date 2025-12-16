/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:21:05 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:26:18 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../incl/HttpRequest.hpp"

HttpRequest::HttpRequest() : _hasBody(false), _parseResult(SUCCESS) {}

HttpRequest::~HttpRequest() {}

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
			return _parseResult = BAD_REQUEST_400;
		}
	}
	
	std::string headerSection = rawRequest.substr(0, headerEndPos);
	std::vector<std::string> lines = splitLines(headerSection);
	
	if (lines.empty()) {
		return _parseResult = BAD_REQUEST_400;
	}
	
	size_t currentLineIndex = 0;
	while (currentLineIndex < lines.size() && lines[currentLineIndex].empty()) {
		currentLineIndex++;
	}
	
	if (currentLineIndex >= lines.size()) {
		return _parseResult = BAD_REQUEST_400;
	}
	
	if (!parseRequestLine(lines[currentLineIndex])) {
		return _parseResult = BAD_REQUEST_400;
	}
	
	if (!validateURI(_requestLine.requestTarget)) {
		return _parseResult;
	}
	
	currentLineIndex++;
	if (!parseHeaders(lines, currentLineIndex)) {
		return _parseResult = BAD_REQUEST_400;
	}
	
	if (!validateTransferEncoding()) {
		return _parseResult;
	}
	
	_hasBody = hasContentLength() || hasTransferEncoding();
	
	if (_hasBody) {
		size_t bodyStartPos = rawRequest.find("\r\n\r\n");
		if (bodyStartPos != std::string::npos) {
			bodyStartPos += 4;
		} else {
			bodyStartPos = rawRequest.find("\n\n");
			if (bodyStartPos != std::string::npos) {
				bodyStartPos += 2;
			}
		}
		
		if (bodyStartPos != std::string::npos && bodyStartPos < rawRequest.length()) {
			std::string bodyData = rawRequest.substr(bodyStartPos);
			if (!parseBody(bodyData)) {
				return _parseResult;
			}
		}
	}
	
	return _parseResult = SUCCESS;
}

std::vector<std::string> HttpRequest::splitLines(const std::string& text) {
	std::vector<std::string> lines;
	std::string::size_type start = 0;
	
	for (std::string::size_type i = 0; i < text.length(); ++i) {
		if (text[i] == '\n') {
			std::string line = text.substr(start, i - start);
			if (!line.empty() && line[line.length() - 1] == '\r') {
				line = line.substr(0, line.length() - 1);
			}
			lines.push_back(line);
			start = i + 1;
		}
	}
	
	if (start < text.length()) {
		lines.push_back(text.substr(start));
	}
	
	return lines;
}

bool HttpRequest::parseRequestLine(const std::string& line) {
	std::stringstream ss(line);
	std::string method, target, version;
	
	if (!(ss >> method >> target >> version) || !ss.eof()) {
		return false;
	}
	
	_requestLine.method = method;
	_requestLine.requestTarget = target;
	_requestLine.protocolVersion = version;
	
	return true;
}

bool HttpRequest::parseHeaders(const std::vector<std::string>& lines, size_t startIndex) {
	for (size_t i = startIndex; i < lines.size(); ++i) {
		const std::string& line = lines[i];
		
		if (line.empty()) {
			break;
		}
		
		if (line[0] == ' ' || line[0] == '\t') {
			return false;
		}
		
		size_t colonPos = line.find(':');
		if (colonPos == std::string::npos) {
			return false;
		}
		
		std::string key = line.substr(0, colonPos);
		std::string value = line.substr(colonPos + 1);
		
		trim(key);
		trim(value);
		
		std::transform(key.begin(), key.end(), key.begin(), ::tolower);
		if (key.empty()) {
			return false;
		}
		
		_headers[key] = value;
	}
	
	return true;
}


bool HttpRequest::parseBody(const std::string& bodyData) {
	if (hasTransferEncoding()) {
		std::string encoding = getHeader("Transfer-Encoding");
		std::transform(encoding.begin(), encoding.end(), encoding.begin(), ::tolower);
		
		if (encoding == "chunked") {
			return parseChunkedBody(bodyData);
		} else {
			_parseResult = NOT_IMPLEMENTED_501;
			return false;
		}
	} else if (hasContentLength()) {
		return parseContentLengthBody(bodyData);
	}
	
	return true;
}

bool HttpRequest::parseContentLengthBody(const std::string& bodyData) {
	std::string contentLengthStr = getHeader("Content-Length");
	char* endPtr;
	unsigned long contentLength = std::strtoul(contentLengthStr.c_str(), &endPtr, 10);
	
	if (*endPtr != '\0' || contentLengthStr.empty()) {
		_parseResult = BAD_REQUEST_400;
		return false;
	}
	
	if (contentLength > MAX_BODY_SIZE) {
		_parseResult = REQUEST_ENTITY_TOO_LARGE_413;
		return false;
	}
	
	if (bodyData.length() < contentLength) {
		_parseResult = BAD_REQUEST_400;
		return false;
	}
	
	_body = bodyData.substr(0, contentLength);
	return true;
}

bool HttpRequest::parseChunkedBody(const std::string& bodyData) {
	_body.clear();
	size_t pos = 0;
	
	while (pos < bodyData.length()) {
		size_t crlfPos = bodyData.find("\r\n", pos);
		if (crlfPos == std::string::npos) {
			_parseResult = BAD_REQUEST_400;
			return false;
		}
		
		std::string chunkSizeStr = bodyData.substr(pos, crlfPos - pos);
		char* endPtr;
		unsigned long chunkSize = std::strtoul(chunkSizeStr.c_str(), &endPtr, 16);
		
		if (*endPtr != '\0' && *endPtr != ';') {
			_parseResult = BAD_REQUEST_400;
			return false;
		}
		
		if (chunkSize == 0) {
			break;
		}
		
		if (_body.length() + chunkSize > MAX_BODY_SIZE) {
			_parseResult = REQUEST_ENTITY_TOO_LARGE_413;
			return false;
		}
		
		pos = crlfPos + 2;
		if (pos + chunkSize + 2 > bodyData.length()) {
			_parseResult = BAD_REQUEST_400;
			return false;
		}
		
		_body += bodyData.substr(pos, chunkSize);
		pos += chunkSize + 2;
	}
	
	return true;
}

bool HttpRequest::validateURI(const std::string& uri) {
	if (uri.length() > MAX_URI_LENGTH) {
		_parseResult = REQUEST_URI_TOO_LONG_414;
		return false;
	}
	
	const std::string allowedChars =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~:/?#[]@!$&'()*+,;=%";
	
	for (std::string::const_iterator it = uri.begin(); it != uri.end(); ++it) {
		if (allowedChars.find(*it) == std::string::npos) {
			_parseResult = BAD_REQUEST_400;
			return false;
		}
	}
	return true;
}

bool HttpRequest::validateTransferEncoding() {
	if (!hasTransferEncoding()) {
		return true;
	}
	
	std::string encoding = getHeader("Transfer-Encoding");
	std::transform(encoding.begin(), encoding.end(), encoding.begin(), ::tolower);
	
	if (encoding != "chunked") {
		_parseResult = NOT_IMPLEMENTED_501;
		return false;
	}
	
	return true;
}

void HttpRequest::trim(std::string& str) {
	str.erase(0, str.find_first_not_of(" \t\r\n"));
	str.erase(str.find_last_not_of(" \t\r\n") + 1);
}

bool HttpRequest::hasContentLength() const {
	return _headers.find("Content-Length") != _headers.end();
}

bool HttpRequest::hasTransferEncoding() const {
	return _headers.find("Transfer-Encoding") != _headers.end();
}

RequestLine_t HttpRequest::getRequestLine() const {
	return _requestLine;
}

std::string HttpRequest::getMethod() const {
	return _requestLine.method;
}

std::string HttpRequest::getTarget() const {
	return _requestLine.requestTarget;
}

std::string HttpRequest::getProtocol() const {
	return _requestLine.protocolVersion;
}

std::string HttpRequest::getHeader(const std::string& name) const {
	std::map<std::string, std::string>::const_iterator it = _headers.find(name);
	return (it != _headers.end()) ? it->second : "";
}

const std::map<std::string, std::string>& HttpRequest::getHeaders() const {
	return _headers;
}

std::string HttpRequest::getBody() const {
	return _body;
}

ParseResult HttpRequest::getParseResult() const {
	return _parseResult;
}

int HttpRequest::getStatusCode() const {
	switch (_parseResult) {
		case SUCCESS:
			return 200;
		case BAD_REQUEST_400:
			return 400;
		case REQUEST_ENTITY_TOO_LARGE_413:
			return 413;
		case REQUEST_URI_TOO_LONG_414:
			return 414;
		case NOT_IMPLEMENTED_501:
			return 501;
		default:
			return 400;
	}
}

void HttpRequest::printDebug() const {
	std::cout << "Parse Result: " << static_cast<int>(_parseResult) << " (HTTP " << getStatusCode() << ")" << std::endl;
	std::cout << "Method: " << _requestLine.method << std::endl;
	std::cout << "Target: " << _requestLine.requestTarget << std::endl;
	std::cout << "Version: " << _requestLine.protocolVersion << std::endl;
	std::cout << "Headers:" << std::endl;
	
	std::map<std::string, std::string>::const_iterator it;
	for (it = _headers.begin(); it != _headers.end(); ++it) {
		std::cout << "  " << it->first << ": " << it->second << std::endl;
	}
}

std::string HttpRequest::getPath() const {
	size_t pos = _requestLine.requestTarget.find('?');
	if (pos != std::string::npos) {
		return _requestLine.requestTarget.substr(0, pos);
	}
	return _requestLine.requestTarget;
}

std::string HttpRequest::getQuery() const {
	size_t pos = _requestLine.requestTarget.find('?');
	if (pos != std::string::npos) {
		return _requestLine.requestTarget.substr(pos + 1);
	}
	return "";
}

std::string HttpRequest::getMethodStr() const {
	return _requestLine.method;
}
