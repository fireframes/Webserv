/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jchompoo <jchompoo@student.42bangkok.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/16 13:40:39 by mmaksimo          #+#    #+#             */
/*   Updated: 2025/12/19 15:22:26 by jchompoo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include "Location.hpp"

class ServerConfig {
private:
	int port_;
	std::string host_;
	std::string root_;
	std::string index_;
	size_t _clientMaxBodySize;
	std::vector<Location> _locations;
	std::map<int, std::string> _errorPages;

public:
	ServerConfig()
		: port_(80), host_("localhost"), root_("./www"), index_("index.html"), _clientMaxBodySize(1048576)
	{
		// No implicit default `Location` here; locations should come from parsed config
	}

	// getters
	std::string getRoot() const { return root_; }
	std::string getIndex() const { return index_; }
	int getPort() const { return port_; }
	const std::string& getHost() const { return host_; }
	size_t getClientMaxBodySize() const { return _clientMaxBodySize; }
	std::vector<Location>& getLocations() { return _locations; }
	const std::vector<Location>& getLocations() const { return _locations; }
	std::map<int, std::string> getErrorPages() const { return _errorPages; }

	// helper to find a location by path
	Location* getLocationKey(const std::string& key) {
		for (size_t i = 0; i < _locations.size(); ++i) {
			if (_locations[i].getPath() == key) {
				return &_locations[i];
			}
		}
		return NULL;
	}

	// setters
	void setPort(int port) { port_ = port; }
	void setHost(const std::string& host) { host_ = host; }
	void setRoot(const std::string& root) { root_ = root; }
	void setIndex(const std::string& index) { index_ = index; }
	void setClientMaxBodySize(size_t size) { _clientMaxBodySize = size; }
	void addLocation(const Location& location) { _locations.push_back(location); }
	void setErrorPage(int code, const std::string& path) { _errorPages[code] = path; }
};

#endif // SERVERCONFIG_HPP
