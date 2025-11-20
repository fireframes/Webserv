/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Location.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jchompoo <jchompoo@student.42bangkok.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/20 21:54:31 by jchompoo          #+#    #+#             */
/*   Updated: 2025/11/20 21:55:15 by jchompoo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>

class Location {
private:
	std::string _path;
	std::string _root;
	std::string _alias;
	std::string _index;
	std::string _returnPath;
	std::vector<bool> _methods;
	bool _autoindex;
	size_t _maxBodySize;
	std::vector<std::string> _cgiExtensions;
	bool _uploadEnable;
	std::string _uploadStore;

public:
	Location() : _autoindex(false), _maxBodySize(1048576), _uploadEnable(false) {
		_methods.resize(5, true);
	}

	Location(const std::string& path) 
		: _path(path), _autoindex(false), _maxBodySize(1048576), _uploadEnable(false) {
		_methods.resize(5, true);
	}

	std::string getPath() const { return _path; }
	std::string getRootLocation() const { return _root; }
	std::string getAlias() const { return _alias; }
	std::string getIndexLocation() const { return _index; }
	std::string getReturn() const { return _returnPath; }
	std::vector<bool> getMethods() const { return _methods; }
	bool getAutoindex() const { return _autoindex; }
	size_t getMaxBodySize() const { return _maxBodySize; }
	std::vector<std::string> getCgiExtension() const { return _cgiExtensions; }
	bool getUploadEnable() const { return _uploadEnable; }
	std::string getUploadStore() const { return _uploadStore; }

	void setPath(const std::string& path) { _path = path; }
	void setRoot(const std::string& root) { _root = root; }
	void setAlias(const std::string& alias) { _alias = alias; }
	void setIndex(const std::string& index) { _index = index; }
	void setReturn(const std::string& returnPath) { _returnPath = returnPath; }
	void setAutoindex(bool autoindex) { _autoindex = autoindex; }
	void setMaxBodySize(size_t size) { _maxBodySize = size; }
	void setMethods(const std::vector<bool>& methods) { _methods = methods; }
	void setUploadEnable(bool enable) { _uploadEnable = enable; }
	void setUploadStore(const std::string& store) { _uploadStore = store; }
};

#endif
