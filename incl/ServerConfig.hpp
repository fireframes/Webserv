/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jchompoo <jchompoo@student.42bangkok.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 13:40:39 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/11/20 21:55:51 by jchompoo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include "./Location.hpp"

class Location;
class ServerConfig {
private:
	int			port_;
	std::string host_;
	std::string _root;
	std::string _index;
	size_t _clientMaxBodySize;
	std::vector<Location> _locations;
	std::map<int, std::string> _errorPages;

public:
	ServerConfig() : port_(80), host_("localhost"), _root("./www"), _index("index.html"), _clientMaxBodySize(1048576) {
		Location rootLoc("/");
		rootLoc.setRoot("./www");
		rootLoc.setIndex("index.html");
		_locations.push_back(rootLoc);
	}

	std::string getRoot() const { return _root; }
	std::string getIndex() const { return _index; }
	int getPort() const { return port_; }
	const std::string& getHost() const { return host_; }
	void setPort(int port) { port_ = port; }
	void setHost(const std::string& host) { host_ = host; }
	size_t getClientMaxBodySize() const { return _clientMaxBodySize; }
	std::vector<Location> getLocations() const { return _locations; }
	std::map<int, std::string> getErrorPages() const { return _errorPages; }

	Location* getLocationKey(const std::string& key) {
		for (size_t i = 0; i < _locations.size(); ++i) {
			if (_locations[i].getPath() == key) {
				return &_locations[i];
			}
		}
		return NULL;
	}

	void setRoot(const std::string& root) { _root = root; }
	void setIndex(const std::string& index) { _index = index; }
	void setClientMaxBodySize(size_t size) { _clientMaxBodySize = size; }
	void addLocation(const Location& location) { _locations.push_back(location); }
	void setErrorPage(int code, const std::string& path) { _errorPages[code] = path; }
};

#endif
#ifndef SERVERCONFIG_HPP
# define SERVERCONFIG_HPP

# include <iostream>
# include <vector>
# include <map>
# include "LocationConfig.hpp"

class ServerConfig
{
	private:
		int			port_;
		std::string host_;
		std::string root_;
		std::string index_;
//   	std::vector<std::string> server_names_;
		std::vector<LocationConfig> locations_;
		std::map<int, std::string> error_pages_;

	public:
		ServerConfig() : port_(80), host_("localhost") {}
		
		void setPort(int port) { port_ = port; }
		void setHost(const std::string& host) { host_ = host; }
		void setRoot(const std::string& root) { root_ = root; }
		void setIndex(const std::string& index) { index_ = index; }
//	  	void addServerName(const std::string& name) { server_names_.push_back(name); }
		void addLocation(const LocationConfig& loc) { locations_.push_back(loc); }
		void addErrorPage(int error_code, const std::string& page_path) { error_pages_[error_code] = page_path; }
		
		int getPort() const { return port_; }
		const std::string& getHost() const { return host_; }
		const std::string& getRoot() const { return root_; }
		const std::string& getIndex() const { return index_; }
//   	const std::vector<std::string>& getServerNames() const { return server_names_; }
		const std::vector<LocationConfig>& getLocations() const { return locations_; }
		const std::map<int, std::string>& getErrorPages() const { return error_pages_; }
};

#endif
