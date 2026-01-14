/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 18:54:58 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/22 20:50:04 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include "HttpRequest.hpp"
#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <fstream>
#include <ctime>
#include <sys/stat.h>
#include <dirent.h>
#include <cstdio>

class ServerConfig;
class Location;

class HttpResponse {
	public:
		HttpResponse();
		HttpResponse(HttpRequest& request);
		~HttpResponse();

		void buildResponse();
		void clear();

		std::string getResponse() const;
		size_t getResponseLength() const;
		int getStatusCode() const;

		void setServer(ServerConfig& server);
		void setRequest(HttpRequest& request);

		static std::string statusCodeString(int code);

	private:
		HttpRequest* _request;
		ServerConfig* _server;

		int _statusCode;
		std::string _targetFile;
		std::string _location;
		std::string _responseContent;
		std::string _responseBody;

		bool _autoIndex;
		bool _isCGI;

		void setStatusLine();
		void setHeaders();
		void contentType();
		void contentLength();
		void connection();
		void server();
		void location();
		void date();

		int buildBody();
		int handleTarget();
		bool requestHasError();
		void buildErrorBody();

		int handleGetHead();
		int handlePost();
		int handleDelete();

		int readFile(const std::string& path);
		int buildAutoIndex(const std::string& dirPath);

		bool checkReturn(Location& location);
		bool checkAllowedMethod(Location& location);
		void resolveTargetFile(Location& location);

		std::string getErrorPage(int code);

		static bool fileExists(const std::string& path);
		static bool isDirectory(const std::string& path);
		static std::string combinePaths(const std::string& p1, const std::string& p2);
		static void trim(std::string& str);
		static std::string toString(int n);

		int handleMultipart();
		std::string getBoundary();
};

#endif
