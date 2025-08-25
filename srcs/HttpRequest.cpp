/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:21:05 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/25 16:05:10 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpRequest.hpp"

HttpRequest::HttpRequest() {}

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
	
	requestLine.method = tokens[0];
	requestLine.requestTarget = tokens[1];
	requestLine.protocolVersion = tokens[2];
	
	return true;
}

bool HttpRequest::parseHeaders(const std::vector<std::string>& lines, size_t startIndex) {
	size_t colonPos = 0;
	std::string key = ""; 
	std::string value = "";
	
	for (size_t i = startIndex; i < lines.size(); ++i) {
		const std::string& line = lines[i];
		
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
		
		headers[key] = value;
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
	if (!parseHeaders(lines, requestLineIndex + 1)) {
		return false;
	}
	
	// valid = true;
	return true;
}

std::string HttpRequest::getHeader(const std::string& name) const {
	std::map<std::string, std::string>::const_iterator it = headers.find(name);
	return (it != headers.end()) ? it->second : "";
}

const std::map<std::string, std::string>& HttpRequest::getHeaders() const {
	return headers;
}


// temporary debug function
void HttpRequest::printDebug() const {
	std::cout << "Method: " << requestLine.method << std::endl;
	std::cout << "Target: " << requestLine.requestTarget << std::endl;
	std::cout << "Version: " << requestLine.protocolVersion << std::endl;
	std::cout << "Headers:" << std::endl;
	
	std::map<std::string, std::string>::const_iterator it;
	for (it = headers.begin(); it != headers.end(); ++it) {
		std::cout << "  " << it->first << ": " << it->second << std::endl;
	}
}