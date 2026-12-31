
#include <iostream>
#include <cstdio>
#include <cerrno>
#include <string>
#include <cstddef>
#include <sstream>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>


class HttpRequest{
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


// Send all bytes to the client
bool send_all(int client_fd, const char* buffer, ssize_t length) {
    ssize_t total_sent = 0;

    while (total_sent < length) {
        ssize_t bytes_sent = send(
            client_fd,
            buffer + total_sent,
            length - total_sent,
            MSG_NOSIGNAL
        );

        if (bytes_sent == -1) {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Send failed");
            return false;
        }

        if (bytes_sent == 0) {
            std::cerr << "Send made no progress" << std::endl;
            return false;
        }

        total_sent += bytes_sent;
    }

    return total_sent == length;
}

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

bool HttpRequest::parse(const std::string& request){
    std::istringstream request_stream(request);
    std::string request_line;

    if (!std::getline(request_stream, request_line)){
        return false;
    }

    std::istringstream line_stream(request_line);

    if (!(line_stream >> method >> path >> version)){
        return false;
    }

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


// Handle communication with a connected client
void handle_client(int client_fd) {
    char buffer[1024];
    std::string request;

    constexpr std::size_t MAX_HEADER_SIZE = 8192;
    
    while (true) {
        ssize_t bytes_received = recv(
            client_fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytes_received > 0) {

            request.append(buffer, bytes_received);

            std:: size_t header_end = request.find("\r\n\r\n");
            if (header_end != std::string::npos){
                if (header_end + 4 > MAX_HEADER_SIZE){
                    std:: cerr << "HTTP header too large" << std:: endl;
                    return;
                }

                request.resize(header_end + 4);
                break;
            }

            
            if (request.size() >= MAX_HEADER_SIZE){
                std::cerr << "HTTP header too large" << std::endl;
                return;
            }
            
        }
        else if (bytes_received == 0) {
            std::cout << "Client disconnected" << std::endl;
            return;
        }
        else {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Receive failed");
                return;
        }
    }

    std::cout << "Received: ";
    std::cout << request << std::endl;
    std::cout << std::endl;

    HttpRequest parsed;

    if (!parsed.parse(request)) {
        std::cerr << "Failed to parse HTTP request" << std::endl;
        return;
    }

    std::cout << "Method: " << parsed.get_method() << std::endl;
    std::cout << "Path: " << parsed.get_path() << std::endl;
    std::cout << "Version: " << parsed.get_version() << std::endl;

    HttpResponse http_response;

    http_response.set_status(200, "OK");
    http_response.set_content_type("text/html");
    http_response.set_body("<h1>Hello world</h1>");

    // Serialize the response
    std::string response = http_response.serialize();

    // Send the complete response
    if (!send_all(client_fd, response.c_str(), response.size())) {
        std::cerr << "Failed to send HTTP response" << std::endl;
        return;
    }

    std::cout << "HTTP response sent successfully" << std::endl;


}


// Create, bind and listen on the server socket
int setup_server(int port, int backlog) {

    // Create socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd == -1) {
        std::perror("Socket creation failed");
        return -1;
    }

    std::cout << "Socket created: "
              << server_fd << std::endl;


    // Allow address reuse
    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &opt, sizeof(opt)) == -1) {
        std::perror("setsockopt failed");
        close(server_fd);
        return -1;
    }


    // Configure server address
    sockaddr_in server_addr{};

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    int result = inet_pton(
        AF_INET,
        "127.0.0.1",
        &server_addr.sin_addr
    );

    if (result != 1) {
        if (result == -1) {
            std::perror("inet_pton failed");
        }
        else {
            std::cerr << "Invalid IP address" << std::endl;
        }

        close(server_fd);
        return -1;
    }


    // Bind socket
    if (bind(server_fd,
             reinterpret_cast<sockaddr*>(&server_addr),
             sizeof(server_addr)) == -1) {

        std::perror("Bind failed");
        close(server_fd);
        return -1;
    }

    std::cout << "Socket bound successfully" << std::endl;


    // Listen for connections
    if (listen(server_fd, backlog) == -1) {
        std::perror("Listen failed");
        close(server_fd);
        return -1;
    }

    std::cout << "Server listening on 127.0.0.1:"
              << port << std::endl;

    return server_fd;
}


// Manage the server lifecycle
int tcp_server(int port, int backlog) {

    int server_fd = setup_server(port, backlog);

    if (server_fd == -1) {
        return 1;
    }

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        // Accept incoming client
        int client_fd = accept(
            server_fd,
            reinterpret_cast<sockaddr*>(&client_addr),
            &client_len
        );

        if (client_fd == -1) {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Accept failed");
            break;
        }

        std::cout << "Client connected: "
                  << client_fd << std::endl;

       
        handle_client(client_fd);

       
        close(client_fd);

        std::cout << "Waiting for next client..."
                  << std::endl;
    }

    close(server_fd);

    return 1;
}


int main() {
    const int PORT = 8080;
    const int BACKLOG = 10;

    return tcp_server(PORT, BACKLOG);
}
