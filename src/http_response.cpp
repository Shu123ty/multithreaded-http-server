
#include "http_response.hpp"

void HttpResponse::set_status(int code, const std::string& reason) {
    status_code = code;
    reason_phrase = reason;
}

void HttpResponse::set_content_type(const std::string& type) {
    content_type = type;
}

void HttpResponse::set_body(const std::string& content) {
    body = content;
}

std::string HttpResponse::serialize() const {
    std::string response;

    // Status line
    response.append("HTTP/1.1 " + std::to_string(status_code)
                    + " " + reason_phrase + "\r\n");

    // Response headers
    response.append("Content-Type: " + content_type + "\r\n");
    response.append("Content-Length: " + std::to_string(body.size()) + "\r\n");
    response.append("Connection: close\r\n");

    // End of headers
    response.append("\r\n");

    // Response body
    response.append(body);

    return response;
}
