/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:21:05 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/25 18:07:23 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

HttpRequest::HttpRequest() {
	_hasBody = false;
	// valid = false;
	
}

HttpRequest::~HttpRequest() {}

std::vector<std::string> HttpRequest::splitLines(const std::string& request) {
	std::vector<std::string> lines;
	std::string::size_type start = 0;
	
	for (std::string::size_type i = 0; i < request.length(); ++i) {
		if (request[i] == '\n') {
			std::string line = request.substr(start, i - start);
			if (!line.empty() && line[line.length() - 1] == '\r') {
				line = line.substr(0, line.length() - 1);
			}
			lines.push_back(line);
			start = i + 1;
		}
	}
	
	if (start < request.length()) {
		lines.push_back(request.substr(start));
	}
	
	return lines;
}

bool HttpRequest::parseRequestLine(const std::string& line) {
	std::stringstream ss(line);
	std::string token;
	std::vector<std::string> tokens;
	
	while (ss >> token) {
		tokens.push_back(token);
	}
	
	if (tokens.size() != 3) {
		return false;
	}
	
	_requestLine.method = tokens[0];
	_requestLine.requestTarget = tokens[1];
	_requestLine.protocolVersion = tokens[2];
	
	return true;
}

bool HttpRequest::parseHeaders(const std::vector<std::string>& lines, size_t* startIndex) {
	size_t colonPos = 0;
	std::string key = ""; 
	std::string value = "";
	
	for (size_t i = *startIndex; i < lines.size(); ++i) {
		const std::string& line = lines[i];
		
		if (line.empty()) {
			_hasBody = hasContentLength() || hasTransferEncoding();
			*startIndex = i + 1;
			break;
		}
		if (line.empty()) {
			break;
		}
		if (!line.empty() && (line[0] == ' ' || line[0] == '\t')) {
			return false;
		}
		colonPos = line.find(':');
		if (colonPos == std::string::npos) {
			return false;
		}
		
		key = line.substr(0, colonPos);
		value = line.substr(colonPos + 1);
		
		trim_wspaces(key);
		trim_wspaces(value);
		
		if (key.empty()) {
			return false;
		}
		
		_headers[key] = value;
	}
	
	return true;
}

bool HttpRequest::parseRequest(const std::string& rawRequest) {
	// valid = false;
	
	std::vector<std::string> lines = splitLines(rawRequest);
	if (lines.empty()) {
		return false;
	}
	
	size_t requestLineIndex = 0;
	while (requestLineIndex < lines.size() && lines[requestLineIndex].empty()) {
		requestLineIndex++;
	}
	if (requestLineIndex >= lines.size()) {
		return false;
	}
	if (!parseRequestLine(lines[requestLineIndex])) {
		return false;
	}
	requestLineIndex++;
	if (!parseHeaders(lines, &requestLineIndex)) {
		return false;
	}

	// need to parse body if present and maybe parse from rawRequest instead of lines!
	if (_hasBody && requestLineIndex < lines.size()) {
		std::string body;
		for (size_t i = requestLineIndex; i < lines.size(); ++i) {
			body += lines[i];
			if (i != lines.size() - 1) {
				body += "\n";
			}
		}
		_body = body;
		if (_headers.find("Content-Length") != _headers.end()) {
			size_t contentLength = std::strtod(_headers["Content-Length"].c_str(), NULL);
			if (contentLength != _body.length()) {
				return false;
			}
		}
	}
	// valid = true;
	return true;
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


bool HttpRequest::hasContentLength() const {
	if (_headers.find("Content-Length") != _headers.end()) {
		return true;
	}
	return false;
}

bool HttpRequest::hasTransferEncoding() const {
	if (_headers.find("Transfer-Encoding") != _headers.end()) {
		return true;
	}
	return false;
}

// temporary debug function
void HttpRequest::printDebug() const {
	std::cout << "Method: " << _requestLine.method << std::endl;
	std::cout << "Target: " << _requestLine.requestTarget << std::endl;
	std::cout << "Version: " << _requestLine.protocolVersion << std::endl;
	std::cout << "Headers:" << std::endl;
	
	std::map<std::string, std::string>::const_iterator it;
	for (it = _headers.begin(); it != _headers.end(); ++it) {
		std::cout << "  " << it->first << ": " << it->second << std::endl;
	}
}