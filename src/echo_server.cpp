#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <string>

constexpr int PORT = 8080;
constexpr int BACKLOG = 10;
constexpr size_t BUF_SIZE = 4096;

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // слушаем на 0.0.0.0
    addr.sin_port = htons(PORT);

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    std::cout << "HTTP Echo server listening on port " << PORT << "...\n";

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd,
                               reinterpret_cast<sockaddr*>(&client_addr),
                               &client_len);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        std::string request;
        char buffer[BUF_SIZE];
        ssize_t bytes_read;

        // Для простоты читаем всё, что пришло, пока клиент не остановится
        while ((bytes_read = recv(client_fd, buffer, sizeof(buffer), 0)) > 0) {
            request.append(buffer, buffer + bytes_read);
            if (bytes_read < static_cast<ssize_t>(sizeof(buffer))) {
                // эвристика: клиент, скорее всего, закончил отправку
                break;
            }
        }

        if (bytes_read < 0) {
            perror("recv");
            close(client_fd);
            continue;
        }

        std::string body = "Echoed request:\n\n" + request;

        std::ostringstream response;
        response << "HTTP/1.1 200 OK\r\n"
                 << "Content-Type: text/plain\r\n"
                 << "Content-Length: " << body.size() << "\r\n"
                 << "Connection: close\r\n"
                 << "\r\n"
                 << body;

        const std::string resp_str = response.str();
        ssize_t total_sent = 0;
        while (total_sent < static_cast<ssize_t>(resp_str.size())) {
            ssize_t sent = send(client_fd,
                                resp_str.data() + total_sent,
                                resp_str.size() - total_sent,
                                0);
            if (sent <= 0) {
                perror("send");
                break;
            }
            total_sent += sent;
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}