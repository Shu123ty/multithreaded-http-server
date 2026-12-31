#pragma once

#include <string>

class HttpResponse {
private:
    int status_code = 200;
    std::string reason_phrase = "OK";
    std::string content_type = "text/html";
    std::string body;

public:
    void set_status(int code, const std::string& reason);
    void set_content_type(const std::string& type);
    void set_body(const std::string& content);

    std::string serialize() const;
};