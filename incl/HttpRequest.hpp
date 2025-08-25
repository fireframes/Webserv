/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:07:12 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/25 18:07:43 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
# define HTTPREQUEST_HPP

# include <vector>
# include <map>
# include <iostream>
# include <sstream>
# include <string>
# include <cstdlib>

typedef struct RequestLine_s {
	std::string method;
	std::string requestTarget;
	std::string protocolVersion;
} RequestLine_t;

void trim_wspaces(std::string& s);


class HttpRequest {

	private:
		RequestLine_t						_requestLine;
		std::map<std::string, std::string>	_headers;
		std::string							_body;
		
		bool								_hasBody;
		// bool								valid;

		std::vector<std::string> splitLines(const std::string& request);
		bool parseRequestLine(const std::string& line);
		bool parseHeaders(const std::vector<std::string>& lines, size_t* startIndex);
	
		bool hasContentLength() const;
		bool hasTransferEncoding() const;

	public:
		HttpRequest();
		~HttpRequest();
	
		bool parseRequest(const std::string& rawRequest);
		
		// bool isValid() const { return valid; }
		RequestLine_t getRequestLine() const;
		std::string getMethod() const;
		std::string getTarget() const;
		std::string getProtocol() const;
		std::string getHeader(const std::string& name) const;
		const std::map<std::string, std::string>& getHeaders() const;
		std::string getBody() const;
		
		// void setBody(const std::string& bodyContent) { _body = bodyContent; }
		
		// temporary debug function
		void printDebug() const;
};

#endif
