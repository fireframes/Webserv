/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CgiHandler.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/11 13:32:23 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/11 17:34:51 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include "../incl/CgiHandler.hpp"

CgiHandler::CgiHandler() : _env_array(NULL), _exec_args(NULL), _child_pid(-1), _status_code(0), _script_path("") {}

CgiHandler::CgiHandler(std::string path) : _env_array(NULL), _exec_args(NULL), _child_pid(-1), _status_code(0), _script_path(path) {}

CgiHandler::~CgiHandler() {
	if (this->_env_array) {
		for (int i = 0; this->_env_array[i]; i++) free(this->_env_array[i]);
		free(this->_env_array);
	}
	if (this->_exec_args) {
		for (int i = 0; this->_exec_args[i]; i++) free(this->_exec_args[i]);
		free(this->_exec_args);
	}
}

void CgiHandler::setupEnv(HttpRequest& request, std::vector<Location>::iterator loc_settings) {
	if (loc_settings->getCgiPath().empty()) {
		// This should have been caught in Server::handleClient, but double check here
		std::cerr << "[CgiHandler] Error: No CGI interpreter path defined in location." << std::endl;
		// Might throw an exception here or set a safe default
		return; 
	}

	std::string file_ext = _script_path.substr(_script_path.find_last_of("."));
	
	const std::vector<std::string>& extensions = loc_settings->getCgiExtension();
	const std::vector<std::string>& paths = loc_settings->getCgiPath();

	size_t ext_index = (size_t)-1;
	
	// 1. Find the index of the matching extension
	for (size_t i = 0; i < extensions.size(); ++i) {
		if (extensions[i] == file_ext) {
			ext_index = i;
			break;
		}
	}

	if (ext_index == (size_t)-1 || ext_index >= paths.size()) {
		std::cerr << "[CgiHandler] Error: No matching interpreter found for extension " << file_ext << std::endl;
		return; 
	}
	
	// 2. Use the correct interpreter path based on the index
	std::string bin_path = paths[ext_index];

    _request_body = request.getBody();
	
	_cgi_env_map["AUTH_TYPE"]         = "Basic";
	_cgi_env_map["CONTENT_LENGTH"]    = request.getHeader("content-length");
	_cgi_env_map["CONTENT_TYPE"]      = request.getHeader("content-type");
	_cgi_env_map["GATEWAY_INTERFACE"] = "CGI/1.1";
	_cgi_env_map["QUERY_STRING"]      = request.getQuery();
	_cgi_env_map["REQUEST_METHOD"]    = request.getMethodStr();
	_cgi_env_map["SERVER_PROTOCOL"]   = "HTTP/1.1";
	_cgi_env_map["SERVER_SOFTWARE"]   = "Webserv/1.0";
	_cgi_env_map["PATH_INFO"]         = _script_path;
	_cgi_env_map["SCRIPT_FILENAME"]   = _script_path;
	_cgi_env_map["REMOTE_ADDR"]       = request.getHeader("host");

	// Convert to char** for execve
	_env_array = (char **)calloc(sizeof(char *), _cgi_env_map.size() + 1);
	std::map<std::string, std::string>::const_iterator it = _cgi_env_map.begin();
	for (int i = 0; it != _cgi_env_map.end(); it++, i++) {
		std::string env_entry = it->first + "=" + it->second;
		_env_array[i] = strdup(env_entry.c_str());
	}
	
	_exec_args = (char **)malloc(sizeof(char *) * 3);
	_exec_args[0] = strdup(bin_path.c_str());
    
    // Since we chdir() to the script directory, we should pass just the filename
    std::string script_name = _script_path.substr(_script_path.find_last_of('/') + 1);
	_exec_args[1] = strdup(script_name.c_str());
    
	_exec_args[2] = NULL;
}

pid_t CgiHandler::getPid() const {
	return this->_child_pid;
}

const std::string& CgiHandler::getPath() const {
	return this->_script_path;
}

void CgiHandler::runCgi(short &err_flag) {
	// 1. Create Pipes
	// input_fd:  Parent writes to [1], Child reads from [0]
	// output_fd: Child writes to [1], Parent reads from [0]
	if (pipe(input_fd) < 0 || pipe(output_fd) < 0) {
		std::cerr << "[CgiHandler] Pipe creation failed" << std::endl;
		err_flag = 500;
		return;
	}

	// 2. Fork Process
	_child_pid = fork();

	if (_child_pid == 0) {
		// ===========================
		//       CHILD PROCESS
		// ===========================
		
		if (dup2(input_fd[0], STDIN_FILENO) < 0) {
			std::cerr << "[CgiHandler] dup2 input failed" << std::endl;
			exit(1);
		}

		if (dup2(output_fd[1], STDOUT_FILENO) < 0) {
			std::cerr << "[CgiHandler] dup2 output failed" << std::endl;
			exit(1);
		}

		close(input_fd[0]);
		close(input_fd[1]);
		close(output_fd[0]);
		close(output_fd[1]);

		// Change directory to the script's location for relative path access
		std::string script_dir = _script_path.substr(0, _script_path.find_last_of('/'));
		if (chdir(script_dir.c_str()) == -1) {
			std::cerr << "[CgiHandler] chdir failed" << std::endl;
			exit(1);
		}

		execve(_exec_args[0], _exec_args, _env_array);

		std::cerr << "[CgiHandler] EXECVE FAILED: " << strerror(errno) << std::endl;
		std::cerr << "[CgiHandler] !!! CGI LAUNCH ERROR !!!" << std::endl;
		std::cerr << "[CgiHandler] Path: " << _exec_args[0] << std::endl;
		std::cerr << "[CgiHandler] Error: " << strerror(errno) << std::endl;
		
		exit(1);
	} 
	else if (_child_pid < 0) {
		std::cerr << "[CgiHandler] Fork failed" << std::endl;
		err_flag = 500;

		close(input_fd[0]);
		close(input_fd[1]);
		close(output_fd[0]);
		close(output_fd[1]);
		return;
	}

	// ===========================
	//      PARENT PROCESS
	// ===========================

	close(input_fd[0]);
	close(output_fd[1]);

    if (!_request_body.empty()) {
        if (write(input_fd[1], _request_body.c_str(), _request_body.length()) == -1) {
			std::cerr << "[CgiHandler] Error: Failed to write to CGI input pipe" << std::endl;
		}
    }
	close(input_fd[1]);

	if (fcntl(output_fd[0], F_SETFL, O_NONBLOCK) == -1) {
		std::cerr << "[CgiHandler] Warning: Could not set pipe to non-blocking" << std::endl;
	}
}

void CgiHandler::reset() {
	if (this->_env_array) {
		for (int i = 0; this->_env_array[i]; i++) free(this->_env_array[i]);
		free(this->_env_array);
		this->_env_array = NULL;
	}
	if (this->_exec_args) {
		for (int i = 0; this->_exec_args[i]; i++) free(this->_exec_args[i]);
		free(this->_exec_args);
		this->_exec_args = NULL;
	}
	this->_child_pid = -1;
	this->_status_code = 0;
	this->_script_path = "";
}

