#include <iostream>   // std::cout, std::cin
#include <thread>     // to handle receiving messages in the background
#include <chrono>     // for timing
#include <cstring>    // for C string handling
#include <unistd.h>   // for close()
#include <arpa/inet.h> // for networking (sockaddr_in, inet_pton, etc.)

void receive_messages(int sock) {
    char buffer[1024];
    while (true) {
        int bytes = recv(sock, buffer, sizeof(buffer)-1, 0);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            std::cout << buffer << std::endl;
        }
        else if (bytes == 0) {
            std::cout << "Server closed connection\n";
            break;
        }
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(9080);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, (sockaddr*)&server, sizeof(server)) < 0) {
        std::cerr << "Failed to connect\n";
        return 1;
    }

    std::thread(receive_messages, sock).detach();

    auto start = std::chrono::steady_clock::now();
    std::string msg;

    while (true) {
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::minutes>(now - start).count() >= 30) {
            std::cout << "Closing after 30 minutes\n";
            break;
        }

        std::getline(std::cin, msg);
        if (msg == "/quit") break;
        send(sock, msg.c_str(), msg.size(), 0);
    }

    close(sock);
    return 0;
}
