#ifndef LOCATIONCONFIG_HPP
# define LOCATIONCONFIG_HPP

# include <iostream>
# include <vector>

class LocationConfig
{
	private:
		std::string path_;
		std::string root_;
		std::vector<std::string> index_files_;
		bool autoindex_;
		std::vector<std::string> allowed_methods_;

	public:
		LocationConfig(const std::string& path) 
			: path_(path), autoindex_(false) {}
			
		void setPath(const std::string& path) { path_ = path; }
		void setRoot(const std::string& root) { root_ = root; }
		void addIndexFile(const std::string& file) { index_files_.push_back(file); }
		void setAutoindex(bool enable) { autoindex_ = enable; }
		void addAllowedMethod(const std::string& method);
		bool isMethodAllowed(const std::string& method) const;
		
		const std::string& getPath() const { return path_; }
		const std::string& getRoot() const { return root_; }
		const std::vector<std::string>& getIndexFiles() const { return index_files_; }
		bool isAutoindex() const { return autoindex_; }
		const std::vector<std::string>& getAllowedMethods() const;
};

#endif