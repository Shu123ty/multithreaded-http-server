
#include "server.hpp"

int main() {
    const int PORT = 8080;
    const int BACKLOG = 10;

    return tcp_server(PORT, BACKLOG);
}
