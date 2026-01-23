/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 14:26:07 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:33:00 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include "CgiHandler.hpp"

class Client
{
private:
	int			_fd;
	std::string	_buffer;
	CgiHandler*	_cgi_handler;
	std::string	_cgi_buffer;
	std::string _response_buffer;

public:
	Client(int fd);
	~Client();

	int getFd() const;
	
	void appendData(const std::string& data);
	std::string getData() const;
	std::string& getBuffer();
	void clearBuffer();

	void setCgiHandler(CgiHandler* handler);
	CgiHandler* getCgiHandler() const;
	
	void appendCgiOutput(const std::string& data);
	std::string getCgiOutput() const;

	void appendResponse(const std::string& data);
	std::string& getResponseBuffer();
	size_t getResponseSize() const;
	void clearResponseBuffer();
};

#endif
