/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Location.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mmaksimo <mmaksimo@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/20 21:54:31 by jchompoo          #+#    #+#             */
/*   Updated: 2025/12/11 17:31:40 by mmaksimo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>
# include <algorithm>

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
    std::vector<std::string> _cgiPaths;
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
    std::vector<std::string> getCgiPath() const { return _cgiPaths; }
    bool getUploadEnable() const { return _uploadEnable; }
    std::string getUploadStore() const { return _uploadStore; }

    bool isMethodAllowed(const std::string& method) const {
        if (_methods.empty()) return false;
        if (method == "GET") return _methods[0];
        if (method == "POST") return _methods[1];
        if (method == "DELETE") return _methods[2];
        if (method == "PUT") return _methods[3];
        if (method == "HEAD") return _methods[4];
        return false;
    }

    bool isCgi() const {
        return !_cgiExtensions.empty();
    }

    void setPath(const std::string& path) { _path = path; }
    void setRoot(const std::string& root) { _root = root; }
    void setAlias(const std::string& alias) { _alias = alias; }
    void setIndex(const std::string& index) { _index = index; }
    void setReturn(const std::string& returnPath) { _returnPath = returnPath; }
    void setAutoindex(bool autoindex) { _autoindex = autoindex; }
    void setMaxBodySize(size_t size) { _maxBodySize = size; }
    void setMethods(const std::vector<bool>& methods) { _methods = methods; }
    void setCgiPath(const std::vector<std::string>& paths) { _cgiPaths = paths; }
    
    void addCgiPath(const std::string& path) { _cgiPaths.push_back(path); }
    void addCgiExtension(const std::string& extension) { _cgiExtensions.push_back(extension); }

    void setUploadEnable(bool enable) { _uploadEnable = enable; }
    void setUploadStore(const std::string& store) { _uploadStore = store; }
};

#endif
