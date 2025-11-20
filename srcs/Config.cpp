#include "Config.hpp"

//Empty for now, see if it makes sense to transfer some function here later

Config::Config()
{
	size_ = 0;
}

void	Config::addServer(const ServerConfig& server)
{
	servers_.push_back(server);
	this->size_++;
}

size_t	Config::getSize() const
{
	return size_;
}