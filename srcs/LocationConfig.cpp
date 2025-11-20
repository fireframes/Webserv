#include "LocationConfig.hpp"

void LocationConfig::addAllowedMethod(const std::string& method)
{
    allowed_methods_.push_back(method);
}

const std::vector<std::string>& LocationConfig::getAllowedMethods() const
{
    return allowed_methods_;
}

bool LocationConfig::isMethodAllowed(const std::string& method) const
{
    if (allowed_methods_.empty())
        return true;
    
    for (size_t i = 0; i < allowed_methods_.size(); i++)
    {
        if (allowed_methods_[i] == method)
            return true;
    }
    return false;
}