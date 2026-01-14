/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:07:12 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:31:52 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

typedef struct {
	std::string method;
	std::string requestTarget;
	std::string protocolVersion;
} RequestLine_t;

enum ParseResult {
	SUCCESS,
	INCOMPLETE,
	BAD_REQUEST_400,
	REQUEST_ENTITY_TOO_LARGE_413,
	REQUEST_URI_TOO_LONG_414,
	NOT_IMPLEMENTED_501
};

class HttpRequest {
	public:
		
		HttpRequest();
		~HttpRequest();

		ParseResult parseRequest(const std::string& rawRequest);
		
		RequestLine_t getRequestLine() const;
		std::string getMethod() const;
		std::string getTarget() const;
		std::string getProtocol() const;
		std::string getHeader(const std::string& name) const;
		const std::map<std::string, std::string>& getHeaders() const;
		std::string getBody() const;
		std::string getPath() const;
		std::string getQuery() const;
		std::string getMethodStr() const;
			
		ParseResult getParseResult() const;
		int getStatusCode() const;
		
		bool hasContentLength() const;
		bool hasTransferEncoding() const;
		
		void printDebug() const;

	private:
		static const size_t MAX_URI_LENGTH = 2048;
		static const size_t MAX_BODY_SIZE = 1048576; // 1MB default, adjust as needed
		
		RequestLine_t						_requestLine;
		std::map<std::string, std::string>	_headers;
		std::string							_body;
		bool								_hasBody;
		ParseResult							_parseResult;

		std::vector<std::string> splitLines(const std::string& text);
		bool parseRequestLine(const std::string& line);
		bool parseHeaders(const std::vector<std::string>& lines, size_t startIndex);
		bool parseBody(const std::string& bodyData);
		bool parseContentLengthBody(const std::string& bodyData);
		bool parseChunkedBody(const std::string& bodyData);
		bool validateURI(const std::string& uri);
		bool validateTransferEncoding();
		void trim(std::string& str);

};

#endif
