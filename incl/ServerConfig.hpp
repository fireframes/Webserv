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