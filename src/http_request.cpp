
#include "http_request.hpp"
#include <sstream>

bool HttpRequest::parse(const std::string& request) {
    std::istringstream request_stream(request);
    std::string request_line;

    // Extract the first line
    if (!std::getline(request_stream, request_line)) {
        return false;
    }

    // Remove trailing carriage return
    if (!request_line.empty() && request_line.back() == '\r') {
        request_line.pop_back();
    }

    std::istringstream line_stream(request_line);

    // Extract method, path and version
    if (!(line_stream >> method >> path >> version)) {
        return false;
    }

    // Check for extra tokens
    std::string extra;

    if (line_stream >> extra) {
        return false;
    }

    return true;
}

const std::string& HttpRequest::get_method() const {
    return method;
}

const std::string& HttpRequest::get_path() const {
    return path;
}

const std::string& HttpRequest::get_version() const {
    return version;
}
