/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:21:05 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/22 15:30:04 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

HttpRequest::HttpRequest(): valid(false) {}

HttpRequest::~HttpRequest() {}

std::vector<std::string> HttpRequest::splitLines(const std::string& request) {
	std::vector<std::string> lines;
	std::string::size_type start = 0;
	std::string::size_type pos = 0;
	
	while ((pos = request.find("\r\n", start)) != std::string::npos) {
		lines.push_back(request.substr(start, pos - start));
		start = pos + 2;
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
	
	requestLine.method = tokens[0];
	requestLine.requestTarget = tokens[1];
	requestLine.protocolVersion = tokens[2];
	
	return true;
}

bool HttpRequest::parseHeaders(const std::vector<std::string>& lines) {
	for (size_t i = 1; i < lines.size(); ++i) {
		const std::string& line = lines[i];
		
		if (line.empty()) {
			break;
		}
		
		size_t colonPos = line.find(':');
		if (colonPos == std::string::npos) {
			return false;
		}
		
		std::string key = line.substr(0, colonPos);
		std::string value = line.substr(colonPos + 1);
		
		trim_wspaces(key);
		trim_wspaces(value);
		
		if (key.empty()) {
			return false;
		}
		
		headers[key] = value;
	}
	
	return true;
}

bool HttpRequest::parseRequest(const std::string& rawRequest) {
	valid = false;
	
	std::vector<std::string> lines = splitLines(rawRequest);
	if (lines.empty()) {
		return false;
	}
	
	if (!parseRequestLine(lines[0])) {
		return false;
	}
	
	if (!parseHeaders(lines)) {
		return false;
	}
	
	valid = true;
	return true;
}

std::string HttpRequest::getHeader(const std::string& name) const {
	std::map<std::string, std::string>::const_iterator it = headers.find(name);
	return (it != headers.end()) ? it->second : "";
}

const std::map<std::string, std::string>& HttpRequest::getHeaders() const {
	return headers;
}
