
#include <iostream>
#include <cstdio>
#include <cerrno>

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


// Handle communication with a connected client
void handle_client(int client_fd) {
    char buffer[1024];

    while (true) {
        ssize_t bytes_received = recv(
            client_fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (bytes_received > 0) {
            std::cout << "Received: ";
            std::cout.write(buffer, bytes_received);
            std::cout << std::endl;

            if (!send_all(client_fd, buffer, bytes_received)) {
                std::cerr << "Failed to send complete data" << std::endl;
                break;
            }

            std::cout << "Bytes sent: "
                      << bytes_received << std::endl;
        }
        else if (bytes_received == 0) {
            std::cout << "Client disconnected" << std::endl;
            break;
        }
        else {
            if (errno == EINTR) {
                continue;
            }

            std::perror("Receive failed");
            break;
        }
    }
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
