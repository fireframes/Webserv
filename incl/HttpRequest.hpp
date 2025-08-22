/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpRequest.hpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/22 14:07:12 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/08/22 15:41:21 by mmaksimo         ###   ########.fr       */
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
		bool								valid;

		std::vector<std::string> splitLines(const std::string& request);
		bool parseRequestLine(const std::string& line);
		bool parseHeaders(const std::vector<std::string>& lines);
	
	public:
		HttpRequest();
		~HttpRequest();
	
		bool parseRequest(const std::string& rawRequest);
		
		bool isValid() const { return valid; }
		RequestLine_t getRequestLine() const { return requestLine; }
		std::string getMethod() const { return requestLine.method; }
		std::string getRequestTarget() const { return requestLine.requestTarget; }
		std::string getProtocolVersion() const { return requestLine.protocolVersion; }
		
		std::string getHeader(const std::string& name) const;
		const std::map<std::string, std::string>& getHeaders() const;
		
		void setBody(const std::string& bodyContent) { body = bodyContent; }
		std::string getBody() const { return body; }
		
		// temporary debug function
		void printDebug() const {
			std::cout << "Method: " << requestLine.method << std::endl;
			std::cout << "Target: " << requestLine.requestTarget << std::endl;
			std::cout << "Version: " << requestLine.protocolVersion << std::endl;
			std::cout << "Headers:" << std::endl;
			
			for (std::map<std::string, std::string>::const_iterator it = headers.begin(); 
				 it != headers.end(); ++it) {
				std::cout << "  " << it->first << ": " << it->second << std::endl;
			}
		}
};

#endif
