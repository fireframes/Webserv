/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jichompo <jichompo@student.42bangkok.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/06 18:54:09 by mmaksimo          #+#    #+#             */
/*   Updated: 2026/01/20 15:28:20 by jichompo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "HttpResponse.hpp"
#include "ServerConfig.hpp"

HttpResponse::HttpResponse()
	: _request(NULL), _server(NULL), _statusCode(0),
	  _autoIndex(false), _isCGI(false) {}

HttpResponse::HttpResponse(HttpRequest& request)
	: _request(&request), _server(NULL), _statusCode(0),
	  _autoIndex(false), _isCGI(false) {}

HttpResponse::~HttpResponse() {}

void HttpResponse::buildResponse() {
	if (requestHasError() || buildBody()) {
		buildErrorBody();
	}

	if (_autoIndex && _statusCode == 0) {
		if (buildAutoIndex(_targetFile)) {
			_statusCode = 500;
			buildErrorBody();
		} else {
			_statusCode = 200;
		}
	}

	setStatusLine();
	setHeaders();

	if (_request->getMethod() != "HEAD" && (_request->getMethod() == "GET" || _statusCode != 200)) {
		_responseContent.append(_responseBody);
	}
}

bool HttpResponse::requestHasError() {
	if (_request->getParseResult() != SUCCESS) {
		_statusCode = _request->getStatusCode();
		return true;
	}
	return false;
}

int HttpResponse::buildBody() {
	if (_server && _request->getBody().length() > _server->getClientMaxBodySize()) {
		_statusCode = 413;
		return 1;
	}

	if (handleTarget()) {
		return 1;
	}

	if (_autoIndex || _isCGI) {
		return 0;
	}

	if (_statusCode) {
		return 0;
	}

	std::string method = _request->getMethod();
	if (method == "GET" || method == "HEAD") {
		return handleGetHead();
	} else if (method == "POST") {
		return handlePost();
	} else if (method == "DELETE") {
		return handleDelete();
	}

	_statusCode = 501;
	return 1;
}

int HttpResponse::handleTarget() {
	if (!_server) {
		_statusCode = 500;
		return 1;
	}

	std::string path = _request->getTarget();
	std::string locationKey;
	std::vector<Location> locations = _server->getLocations();

	size_t bestMatch = 0;
	for (size_t i = 0; i < locations.size(); ++i) {
		std::string locPath = locations[i].getPath();
		if (path.find(locPath) == 0) {
			if (locPath == "/" || path.length() == locPath.length() || 
			    path[locPath.length()] == '/') {
				if (locPath.length() > bestMatch) {
					bestMatch = locPath.length();
					locationKey = locPath;
				}
			}
		}
	}

	if (locationKey.length() > 0) {
		Location* location = _server->getLocationKey(locationKey);
		if (!location) {
			_statusCode = 500;
			return 1;
		}

		if (checkAllowedMethod(*location)) {
			return 1;
		}

		if (_request->getBody().length() > location->getMaxBodySize(_server->getClientMaxBodySize())) {
			_statusCode = 413;
			return 1;
		}

		if (checkReturn(*location)) {
			return 1;
		}

		resolveTargetFile(*location);

		if (isDirectory(_targetFile)) {
			if (_targetFile[_targetFile.length() - 1] != '/') {
				_statusCode = 301;
				_location = _request->getTarget() + "/";
				return 1;
			}

			if (_request->getMethod() == "GET" || _request->getMethod() == "HEAD") {
				std::string indexFile = location->getIndexLocation();
				if (indexFile.empty()) {
					indexFile = _server->getIndex();
				}
				std::string potentialTarget = _targetFile + indexFile;

				if (fileExists(potentialTarget)) {
					_targetFile = potentialTarget;
					if (isDirectory(_targetFile)) {
						_statusCode = 301;
						_location = combinePaths(_request->getTarget(), indexFile);
						if (_location[_location.length() - 1] != '/') {
							_location += '/';
						}
						return 1;
					}
				} else if (location->getAutoindex()) {
					_autoIndex = true;
					return 0;
				} else {
					_statusCode = 403;
					return 1;
				}
			}
		}
	} else {
		// No location matched - use server root
		_targetFile = combinePaths(_server->getRoot(), _request->getTarget());

		if (isDirectory(_targetFile)) {
			if (_targetFile[_targetFile.length() - 1] != '/') {
				_statusCode = 301;
				_location = _request->getTarget() + "/";
				return 1;
			}

			_targetFile += _server->getIndex();
			if (!fileExists(_targetFile)) {
				_statusCode = 404;
				return 1;
			}

			if (isDirectory(_targetFile)) {
				_statusCode = 301;
				_location = combinePaths(_request->getTarget(), _server->getIndex());
				if (_location[_location.length() - 1] != '/') {
					_location += '/';
				}
				return 1;
			}
		}
		
		// Check if file exists when not a directory
		if (!fileExists(_targetFile)) {
			_statusCode = 404;
			return 1;
		}
	}

	return 0;
}

void HttpResponse::resolveTargetFile(Location& location) {
	std::string alias = location.getAlias();
	if (!alias.empty()) {
		std::string locPath = location.getPath();
		std::string remaining = _request->getTarget().substr(locPath.length());
		_targetFile = combinePaths(alias, remaining);
	} else {
		_targetFile = combinePaths(location.getRootLocation(), _request->getTarget());
	}
}

bool HttpResponse::checkReturn(Location& location) {
	std::string returnPath = location.getReturn();
	if (!returnPath.empty()) {
		_statusCode = 301;
		_location = returnPath;
		if (_location[0] != '/') {
			_location.insert(0, "/");
		}
		return true;
	}
	return false;
}

bool HttpResponse::checkAllowedMethod(Location& location) {
	std::vector<bool> methods = location.getMethods();
	std::string method = _request->getMethod();

	if ((method == "GET" && methods.size() > 0 && !methods[0]) ||
	    (method == "POST" && methods.size() > 1 && !methods[1]) ||
	    (method == "DELETE" && methods.size() > 2 && !methods[2]) ||
	    (method == "PUT" && methods.size() > 3 && !methods[3]) ||
	    (method == "HEAD" && methods.size() > 4 && !methods[4])) {
		_statusCode = 405;
		return true;
	}
	return false;
}

int HttpResponse::handleGetHead() {
	if (readFile(_targetFile)) {
		return 1;
	}
	_statusCode = 200;
	return 0;
}

int HttpResponse::handleMultipart() {
    std::string body = _request->getBody();
    std::string boundary = getBoundary();

    if (boundary.empty()) {
        _statusCode = 400;
        return 1;
    }

    size_t start = body.find(boundary);
    if (start == std::string::npos) {
        _statusCode = 400;
        return 1;
    }

    size_t filenamePos = body.find("filename=\"", start);
    if (filenamePos == std::string::npos) {
        _statusCode = 400;
        return 1;
    }
    
    filenamePos += 10;
    size_t filenameEnd = body.find("\"", filenamePos);
    std::string filename = body.substr(filenamePos, filenameEnd - filenamePos);

    size_t contentStart = body.find("\r\n\r\n", filenameEnd);
    if (contentStart == std::string::npos) {
        _statusCode = 400;
        return 1;
    }
    contentStart += 4;

    size_t contentEnd = body.find(boundary, contentStart);
    if (contentEnd == std::string::npos) {
        _statusCode = 400;
        return 1;
    }
    contentEnd -= 2;

    if (_targetFile[_targetFile.length()-1] != '/') {
        _targetFile += "/";
    }
    std::string fullPath = _targetFile + filename;

    std::ofstream file(fullPath.c_str(), std::ios::binary);
    if (file.fail()) {
        _statusCode = 500;
        return 1;
    }

    file.write(&body[contentStart], contentEnd - contentStart);
    file.close();

    _statusCode = 201;
    _location = _request->getTarget() + filename;
    _location.clear(); 
    return 0;
}

std::string HttpResponse::getBoundary() {
    std::string type = _request->getHeader("Content-Type");
    size_t pos = type.find("boundary=");
    if (pos == std::string::npos) return "";
    
    std::string boundary = type.substr(pos + 9);
    size_t end = boundary.find(';');
    if (end != std::string::npos) {
        boundary = boundary.substr(0, end);
    }
    return "--" + boundary;
}

int HttpResponse::handlePost() {
    std::string contentType = _request->getHeader("Content-Type");
    if (contentType.find("multipart/form-data") != std::string::npos) {
        return handleMultipart();
    }

    if (isDirectory(_targetFile)) {
        _statusCode = 400;
        return 1;
    }

    std::ofstream file(_targetFile.c_str(), std::ios::binary);
    if (file.fail()) {
        _statusCode = 404;
        return 1;
    }

    file.write(_request->getBody().c_str(), _request->getBody().length());
    file.close();

    _statusCode = 201;
    return 0;
}

int HttpResponse::handleDelete() {
	if (!fileExists(_targetFile)) {
		_statusCode = 404;
		return 1;
	}

	if (isDirectory(_targetFile)) {
		_statusCode = 403;
		return 1;
	}

	if (std::remove(_targetFile.c_str()) != 0) {
		_statusCode = 500;
		return 1;
	}

	_statusCode = 204;
	return 0;
}

int HttpResponse::readFile(const std::string& path) {
	std::ifstream file(path.c_str(), std::ios::binary);
	if (file.fail()) {
		_statusCode = 404;
		return 1;
	}

	std::ostringstream ss;
	ss << file.rdbuf();
	_responseBody = ss.str();
	file.close();

	return 0;
}

int HttpResponse::buildAutoIndex(const std::string& dirPath) {
	DIR* dir = opendir(dirPath.c_str());
	if (!dir) {
		return 1;
	}

	_responseBody = "<!DOCTYPE html>\n<html>\n<head>\n<title>Index of " + 
	                _request->getTarget() + "</title>\n</head>\n<body>\n";
	_responseBody += "<h1>Index of " + _request->getTarget() + "</h1>\n<hr>\n<ul>\n";

	struct dirent* entry;
	while ((entry = readdir(dir)) != NULL) {
		std::string name = entry->d_name;
		if (name == ".") continue;

		std::string href = _request->getTarget();
		if (href[href.length() - 1] != '/') {
			href += '/';
		}
		href += name;

		if (entry->d_type == DT_DIR) {
			name += '/';
		}

		_responseBody += "<li><a href=\"" + href + "\">" + name + "</a></li>\n";
	}

	_responseBody += "</ul>\n<hr>\n</body>\n</html>\n";
	closedir(dir);

	return 0;
}

void HttpResponse::buildErrorBody() {
	if (_server) {
		std::map<int, std::string> errorPages = _server->getErrorPages();
		if (errorPages.count(_statusCode) && !errorPages[_statusCode].empty()) {
			std::string errorPath = combinePaths(_server->getRoot(), 
			                                      errorPages[_statusCode]);
			int oldCode = _statusCode;
			if (readFile(errorPath)) {
				_statusCode = oldCode;
				_responseBody = getErrorPage(_statusCode);
			}
			return;
		}
	}

	_responseBody = getErrorPage(_statusCode);
}

void HttpResponse::setStatusLine() {
	_responseContent = "HTTP/1.1 " + toString(_statusCode) + " " + 
	                   statusCodeString(_statusCode) + "\r\n";
}

void HttpResponse::setHeaders() {
	contentType();
	contentLength();
	connection();
	server();
	location();
	date();
	_responseContent.append("\r\n");
}

void HttpResponse::contentType() {
	if (_statusCode == 204)
		return;

	_responseContent.append("Content-Type: ");
	
	if (_statusCode == 200 && _targetFile.rfind(".") != std::string::npos) {
		std::string ext = _targetFile.substr(_targetFile.rfind("."));
		if (ext == ".html" || ext == ".htm") {
			_responseContent.append("text/html");
		} else if (ext == ".css") {
			_responseContent.append("text/css");
		} else if (ext == ".js") {
			_responseContent.append("application/javascript");
		} else if (ext == ".json") {
			_responseContent.append("application/json");
		} else if (ext == ".png") {
			_responseContent.append("image/png");
		} else if (ext == ".jpg" || ext == ".jpeg") {
			_responseContent.append("image/jpeg");
		} else if (ext == ".gif") {
			_responseContent.append("image/gif");
		} else if (ext == ".webp") {
			_responseContent.append("image/webp");
		} else if (ext == ".ico") {
			_responseContent.append("image/x-icon");
		} else if (ext == ".svg") {
			_responseContent.append("image/svg+xml");
		} else if (ext == ".txt") {
			_responseContent.append("text/plain");
		} else {
			_responseContent.append("application/octet-stream");
		}
	} else {
		_responseContent.append("text/html");
	}
	
	_responseContent.append("\r\n");
}

void HttpResponse::contentLength() {
	if (_statusCode == 204)
		return;
	_responseContent.append("Content-Length: ");
	_responseContent.append(toString(_responseBody.length()));
	_responseContent.append("\r\n");
}

void HttpResponse::connection() {
	std::string connHeader = _request->getHeader("Connection");
	std::transform(connHeader.begin(), connHeader.end(), 
					connHeader.begin(), ::tolower);
	if (connHeader == "keep-alive") {
		_responseContent.append("Connection: keep-alive\r\n");
	}
}

void HttpResponse::server() {
	_responseContent.append("Server: webserv/1.0\r\n");
}

void HttpResponse::location() {
	if (_location.length() > 0) {
		_responseContent.append("Location: " + _location + "\r\n");
	}
}

void HttpResponse::date() {
	char buffer[100];
	time_t now = time(0);
	struct tm tm = *gmtime(&now);
	strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", &tm);
	_responseContent.append("Date: ");
	_responseContent.append(buffer);
	_responseContent.append("\r\n");
}

std::string HttpResponse::getErrorPage(int code) {
	std::string templatePath = "www/error.html";
	std::ifstream file(templatePath.c_str());
	std::string body;
	
	if (file.good()) {
		std::stringstream buffer;
		buffer << file.rdbuf();
		body = buffer.str();
		file.close();
		
		std::string errorCode = toString(code);
		std::string errorTitle = statusCodeString(code);
		std::string errorMessage;
		std::string icon;
		std::string gradient;
		std::string buttonColor;
		std::string shadowColor;
		std::string shadowHoverColor;
		
		switch (code) {
			case 400:
				errorMessage = "The request could not be understood by the server.";
				icon = "⚠️";
				gradient = "135deg, #f093fb 0%, #f5576c 100%";
				buttonColor = "white";
				shadowColor = "rgba(245,87,108,0.3)";
				shadowHoverColor = "rgba(245,87,108,0.4)";
				break;
			case 403:
				errorMessage = "You don't have permission to access this resource on this server.";
				icon = "🚫";
				gradient = "135deg, #fa709a 0%, #fee140 100%";
				buttonColor = "white";
				shadowColor = "rgba(250,112,154,0.3)";
				shadowHoverColor = "rgba(250,112,154,0.4)";
				break;
			case 404:
				errorMessage = "The page you're looking for doesn't exist on this server.";
				icon = "🔍";
				gradient = "135deg, #ff8cece7 0%, #ff7184e1 100%";
				buttonColor = "white";
				shadowColor = "rgba(245,87,108,0.3)";
				shadowHoverColor = "rgba(245,87,108,0.4)";
				break;
			case 405:
				errorMessage = "The method specified in the request is not allowed.";
				icon = "🚫";
				gradient = "135deg, #fa709a 0%, #fee140 100%";
				buttonColor = "white";
				shadowColor = "rgba(250,112,154,0.3)";
				shadowHoverColor = "rgba(250,112,154,0.4)";
				break;
			case 413:
				errorMessage = "The request entity is larger than the server is willing to process.";
				icon = "📦";
				gradient = "135deg, #f093fb 0%, #f5576c 100%";
				buttonColor = "white";
				shadowColor = "rgba(245,87,108,0.3)";
				shadowHoverColor = "rgba(245,87,108,0.4)";
				break;
			case 414:
				errorMessage = "The URI provided was too long for the server to process.";
				icon = "📏";
				gradient = "135deg, #f093fb 0%, #f5576c 100%";
				buttonColor = "white";
				shadowColor = "rgba(245,87,108,0.3)";
				shadowHoverColor = "rgba(245,87,108,0.4)";
				break;
			case 500:
				errorMessage = "Something went wrong on the server. Please try again later.";
				icon = "⚠️";
				gradient = "135deg, #d299c2 0%, #fef9d7 100%";
				buttonColor = "#333";
				shadowColor = "rgba(210,153,194,0.3)";
				shadowHoverColor = "rgba(210,153,194,0.4)";
				break;
			case 501:
				errorMessage = "The server does not support the functionality required to fulfill the request.";
				icon = "🔧";
				gradient = "135deg, #d299c2 0%, #fef9d7 100%";
				buttonColor = "#333";
				shadowColor = "rgba(210,153,194,0.3)";
				shadowHoverColor = "rgba(210,153,194,0.4)";
				break;
			case 505:
				errorMessage = "The HTTP version used in the request is not supported by the server.";
				icon = "🔢";
				gradient = "135deg, #d299c2 0%, #fef9d7 100%";
				buttonColor = "#333";
				shadowColor = "rgba(210,153,194,0.3)";
				shadowHoverColor = "rgba(210,153,194,0.4)";
				break;
			default:
				errorMessage = "An error occurred while processing your request.";
				icon = "❌";
				gradient = "135deg, #667eea 0%, #764ba2 100%";
				buttonColor = "white";
				shadowColor = "rgba(102,126,234,0.3)";
				shadowHoverColor = "rgba(102,126,234,0.4)";
		}
		
		size_t pos;
		while ((pos = body.find("{{ERROR_CODE}}")) != std::string::npos) {
			body.replace(pos, 14, errorCode);
		}
		while ((pos = body.find("{{ERROR_TITLE}}")) != std::string::npos) {
			body.replace(pos, 15, errorTitle);
		}
		while ((pos = body.find("{{ERROR_MESSAGE}}")) != std::string::npos) {
			body.replace(pos, 17, errorMessage);
		}
		while ((pos = body.find("{{ICON}}")) != std::string::npos) {
			body.replace(pos, 8, icon);
		}
		while ((pos = body.find("{{GRADIENT}}")) != std::string::npos) {
			body.replace(pos, 12, gradient);
		}
		while ((pos = body.find("{{BUTTON_COLOR}}")) != std::string::npos) {
			body.replace(pos, 16, buttonColor);
		}
		while ((pos = body.find("{{SHADOW_COLOR}}")) != std::string::npos) {
			body.replace(pos, 16, shadowColor);
		}
		while ((pos = body.find("{{SHADOW_HOVER_COLOR}}")) != std::string::npos) {
			body.replace(pos, 22, shadowHoverColor);
		}
		
		return body;
	}
	
	body = "<!DOCTYPE html>\n<html>\n<head>\n<title>" + 
			toString(code) + " " + statusCodeString(code) + 
			"</title>\n</head>\n<body>\n<h1>" + toString(code) + 
			" " + statusCodeString(code) + "</h1>\n<hr>\n" +
			"<p>webserv/1.0</p>\n</body>\n</html>\n";
	return body;
}

std::string HttpResponse::statusCodeString(int code) {
	switch (code) {
		case 200: return "OK";
		case 201: return "Created";
		case 204: return "No Content";
		case 301: return "Moved Permanently";
		case 302: return "Found";
		case 400: return "Bad Request";
		case 403: return "Forbidden";
		case 404: return "Not Found";
		case 405: return "Method Not Allowed";
		case 413: return "Request Entity Too Large";
		case 414: return "Request-URI Too Long";
		case 500: return "Internal Server Error";
		case 501: return "Not Implemented";
		case 505: return "HTTP Version Not Supported";
		default: return "Unknown";
	}
}

bool HttpResponse::fileExists(const std::string& path) {
	std::ifstream file(path.c_str());
	return file.good();
}

bool HttpResponse::isDirectory(const std::string& path) {
	struct stat fileInfo;
	if (stat(path.c_str(), &fileInfo) != 0) {
		return false;
	}
	return S_ISDIR(fileInfo.st_mode);
}

std::string HttpResponse::combinePaths(const std::string& p1, const std::string& p2) {
	if (p1.empty()) return p2;
	if (p2.empty()) return p1;

	std::string result = p1;
	if (result[result.length() - 1] != '/' && p2[0] != '/') {
		result += '/';
	} else if (result[result.length() - 1] == '/' && p2[0] == '/') {
		result.erase(result.length() - 1);
	}
	result += p2;

	return result;
}

void HttpResponse::trim(std::string& str) {
	str.erase(0, str.find_first_not_of(" \t\r\n"));
	str.erase(str.find_last_not_of(" \t\r\n") + 1);
}

std::string HttpResponse::toString(int n) {
	std::stringstream ss;
	ss << n;
	return ss.str();
}

std::string HttpResponse::getResponse() const {
	return _responseContent;
}

size_t HttpResponse::getResponseLength() const {
	return _responseContent.length();
}

int HttpResponse::getStatusCode() const {
	return _statusCode;
}

void HttpResponse::setServer(ServerConfig& server) {
	_server = &server;
}

void HttpResponse::setRequest(HttpRequest& request) {
	_request = &request;
}

void HttpResponse::clear() {
	_statusCode = 0;
	_targetFile.clear();
	_location.clear();
	_responseContent.clear();
	_responseBody.clear();
	_autoIndex = false;
	_isCGI = false;
}