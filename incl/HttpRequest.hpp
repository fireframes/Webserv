/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:07:12 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/25 15:34:07 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPREQUEST_HPP
# define HTTPREQUEST_HPP

# include <vector>
# include <map>
# include <iostream>
# include <sstream>
# include <string>

typedef struct RequestLine_s {
	std::string method;
	std::string requestTarget;
	std::string protocolVersion;
} RequestLine_t;

void trim_wspaces(std::string& s);


class HttpRequest {

	private:
		RequestLine_t						requestLine;
		std::map<std::string, std::string>	headers;
		std::string							body;
		// bool								valid;

		std::vector<std::string> splitLines(const std::string& request);
		bool parseRequestLine(const std::string& line);
		bool parseHeaders(const std::vector<std::string>& lines, size_t startIndex);
	
	public:
		HttpRequest();
		~HttpRequest();
	
		bool parseRequest(const std::string& rawRequest);
		
		// bool isValid() const { return valid; }
		RequestLine_t getRequestLine() const { return requestLine; }
		std::string getMethod() const { return requestLine.method; }
		std::string getTarget() const { return requestLine.requestTarget; }
		std::string getProtocol() const { return requestLine.protocolVersion; }
		std::string getHeader(const std::string& name) const;
		const std::map<std::string, std::string>& getHeaders() const;
		
		void setBody(const std::string& bodyContent) { body = bodyContent; }
		std::string getBody() const { return body; }
		
		// temporary debug function
		void printDebug() const;
};

#endif
