#pragma once

#include <string>

class HttpRequest {
private:
    std::string method;
    std::string path;
    std::string version;

public:
    bool parse(const std::string& request);

    const std::string& get_method() const;
    const std::string& get_path() const;
    const std::string& get_version() const;
};