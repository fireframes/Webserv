/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/20 16:15:27 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/20 23:06:46 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <vector>
#include <list>
#include <iostream>
#include <algorithm>
#include <bits/stdc++.h>

bool ends_with(const std::string& str, const std::string& suffix) {
	if (str.size() < suffix.size()) {
		return false;
	}
	return str.rfind(suffix) == (str.size() - suffix.size());
}

void trim_str(std::string& s) {
	size_t start = s.find_first_not_of(" \t\n\r");
	if (std::string::npos == start) {
		s.clear();
		return;
	}
	size_t end = s.find_last_not_of(" \t\n\r");
	s = s.substr(start, end - start + 1);
}

int main(void)
{
	

	/*	PART 1
		A recipient MUST parse an HTTP message as a sequence of octets in an
   		encoding that is a superset of US-ASCII [USASCII].  Parsing an HTTP
   		message as a stream of Unicode characters, without regard for the
   		specific encoding, creates security vulnerabilities due to the
   		varying ways that string processing libraries handle invalid
   		multibyte character sequences that contain the octet LF (%x0A).
   		String-based parsers can only be safely used within protocol elements
   		after the element has been extracted from the message, such as within
   		a header field-value after message parsing has delineated the
   		individual fields.
   */
  	// std::vector<uint8_t> bytestream;
	// checkStream(bytestream);


	// PART 2
	
	std::string str =	"GET /api/v1/users?id=4729&sort=desc&active=true HTTP/1.1\r\n"
						"Host: example.com\r\n"
						"User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)\r\n"
						"Accept: application/json\r\n"
						"Connection: keep-alive\r\n";
	
	
	// struct
	std::vector<std::string> requestTokens;
	std::string _method;
	std::string _requestTarget;
	std::string _protocolVersion;


	std::map<std::string, std::string> headers;
	std::string key;
	std::string value;
	
	std::stringstream ss(str);
	std::string line;
	
	// Request Line
	std::getline(ss, line, '\n');
	std::stringstream requestLine(line);
	std::string req;
	while (std::getline(requestLine, req, ' '))
	{
		trim_str(req);
		requestTokens.push_back(req);
	}

	std::vector<std::string>::const_iterator tit;
	std::vector<std::string>::const_iterator tite = requestTokens.end(); 
	for (tit = requestTokens.begin(); tit != tite; ++tit) {
		std::cout << *tit << std::endl;
	}

	// Header Fields
	while (std::getline(ss, line, '\n'))
	{
		size_t delimiter_pos = line.find(':');
		if (delimiter_pos != std::string::npos) {
			key = line.substr(0, delimiter_pos);
			value = line.substr(delimiter_pos + 1);
			trim_str(value);
		}
		headers[key] = value;
	}

	std::map<std::string, std::string>::const_iterator mit;
	std::map<std::string, std::string>::const_iterator mite = headers.end(); 
	for (mit = headers.begin(); mit != mite; ++mit) {
		std::cout << mit->first << ": " << mit->second << std::endl;
	}



	return 0;
}
