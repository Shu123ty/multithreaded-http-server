
#include "server.hpp"
#include "http_request.hpp"
#include "http_response.hpp"

#include <iostream>
#include <cstdio>
#include <cerrno>
#include <string>
#include <cstddef>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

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

        if (bytes_sent < 0) {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Send failed");
            return false;
        }

        if (bytes_sent == 0) {
            return false;
        }

        total_sent += bytes_sent;
    }

    return total_sent == length;
}

// Handle an individual client
void handle_client(int client_fd) {
    char buffer[1024];
    std::string request;

    constexpr std::size_t MAX_HEADER_SIZE = 8192;

    // Receive complete HTTP headers
    while (true) {
        ssize_t bytes_received = recv(
            client_fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytes_received > 0) {
            request.append(buffer, bytes_received);

            std::size_t header_end = request.find("\r\n\r\n");

            if (header_end != std::string::npos) {
                if (header_end + 4 > MAX_HEADER_SIZE) {
                    std::cerr << "HTTP header too large" << std::endl;
                    return;
                }

                request.resize(header_end + 4);
                break;
            }

            if (request.size() >= MAX_HEADER_SIZE) {
                std::cerr << "HTTP header too large" << std::endl;
                return;
            }

        } else if (bytes_received == 0) {
            std::cout << "Client disconnected" << std::endl;
            return;

        } else {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Receive failed");
            return;
        }
    }

    std::cout << "Received: " << request << std::endl;

    // Parse HTTP request
    HttpRequest parsed;

    if (!parsed.parse(request)) {
        std::cerr << "Failed to parse HTTP request" << std::endl;
        return;
    }

    std::cout << "Method: " << parsed.get_method() << std::endl;
    std::cout << "Path: " << parsed.get_path() << std::endl;
    std::cout << "Version: " << parsed.get_version() << std::endl;

    // Construct HTTP response
    HttpResponse http_response;

    http_response.set_status(200, "OK");
    http_response.set_content_type("text/html");
    http_response.set_body("<h1>Hello world</h1>");

    // Serialize HTTP response
    std::string response = http_response.serialize();

    // Send HTTP response
    if (!send_all(client_fd, response.c_str(), response.size())) {
        std::cerr << "Failed to send HTTP response" << std::endl;
        return;
    }

    std::cout << "HTTP response sent successfully" << std::endl;
}

// Create and configure the listening socket
int setup_server(int port, int backlog) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        std::perror("Socket creation failed");
        return -1;
    }

    std::cout << "Socket created: " << server_fd << std::endl;

    // Allow address reuse
    int opt = 1;

    if (setsockopt(
            server_fd,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)
        ) < 0) {

        std::perror("setsockopt failed");
        close(server_fd);
        return -1;
    }

    // Configure server address
    sockaddr_in server_address{};

    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(port);

    if (inet_pton(
            AF_INET,
            "127.0.0.1",
            &server_address.sin_addr
        ) != 1) {

        std::cerr << "Invalid IP address" << std::endl;
        close(server_fd);
        return -1;
    }

    // Bind socket
    if (bind(
            server_fd,
            reinterpret_cast<sockaddr*>(&server_address),
            sizeof(server_address)
        ) < 0) {

        std::perror("Bind failed");
        close(server_fd);
        return -1;
    }

    std::cout << "Socket bound successfully" << std::endl;

    // Start listening
    if (listen(server_fd, backlog) < 0) {
        std::perror("Listen failed");
        close(server_fd);
        return -1;
    }

    std::cout << "Server listening on 127.0.0.1:"
              << port << std::endl;

    return server_fd;
}

// Main server loop
int tcp_server(int port, int backlog) {
    int server_fd = setup_server(port, backlog);

    if (server_fd < 0) {
        return 1;
    }

    while (true) {
        sockaddr_in client_address{};
        socklen_t client_length = sizeof(client_address);

        int client_fd = accept(
            server_fd,
            reinterpret_cast<sockaddr*>(&client_address),
            &client_length
        );

        if (client_fd < 0) {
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

        std::cout << "Waiting for next client..." << std::endl;
    }

    close(server_fd);

    return 1;
}
