/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CgiHandler.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 13:31:38 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:34:23 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CGI_HANDLER_HPP
#define CGI_HANDLER_HPP

#include <iostream>
#include <vector>
#include <map>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <cerrno>
#include <cstring>
#include "HttpRequest.hpp"
#include "Config.hpp"

class CgiHandler {
private:
	std::map<std::string, std::string> _cgi_env_map;
	char**		_env_array;
	char**		_exec_args;
	pid_t		_child_pid;
	int			_status_code;
	std::string	_script_path;
	std::string _request_body;

	// Internal helpers
	int convertHex(const std::string& hex);
	std::string charToString(char c);

public:
	int input_fd[2];
	int output_fd[2];

	CgiHandler();
	CgiHandler(std::string path);
	~CgiHandler();
	CgiHandler(const CgiHandler &other);
	CgiHandler &operator=(const CgiHandler &rhs);

	void setupEnv(HttpRequest& request, std::vector<Location>::iterator loc_settings);
	void runCgi(short &err_flag);
	void reset();
	
	pid_t       getPid() const;
	const std::string& getPath() const;
};

#endif
