/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 14:25:58 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:27:15 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../incl/Client.hpp"

Client::Client(int fd) 
    : _fd(fd), _cgi_handler(NULL), _response_buffer("") {} // Initialize pointer to NULL

Client::~Client() {
    // If a CGI handler was active but not deleted by the server, clean it up here
    if (_cgi_handler) {
        delete _cgi_handler;
    }
}

int Client::getFd() const {
    return _fd;
}

// --- Request Data Methods ---

void Client::appendData(const std::string& data) {
    _buffer.append(data);
}

std::string Client::getData() const {
    return _buffer;
}

std::string& Client::getBuffer() {
    return _buffer;
}

void Client::clearBuffer() {
    _buffer.clear();
}

// --- CGI specific methods ---

void Client::setCgiHandler(CgiHandler* handler) {
    _cgi_handler = handler;
}

CgiHandler* Client::getCgiHandler() const {
    return _cgi_handler;
}

void Client::appendCgiOutput(const std::string& data) {
    _cgi_buffer += data;
}

std::string Client::getCgiOutput() const {
    return _cgi_buffer;
}

// --- Response Buffering Methods ---

void Client::appendResponse(const std::string& data) {
    _response_buffer.append(data);
}

std::string& Client::getResponseBuffer() {
    return _response_buffer;
}

size_t Client::getResponseSize() const {
    return _response_buffer.size();
}

void Client::clearResponseBuffer() {
    _response_buffer.clear();
}
