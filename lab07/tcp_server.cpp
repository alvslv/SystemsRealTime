#include <iostream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main() {
    int listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening < 0) {
        std::cerr << "Can't create socket" << std::endl;
        return 1;
    }

    sockaddr_in hint{};
    hint.sin_family = AF_INET;
    hint.sin_port = htons(54000);
    hint.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(listening, (sockaddr*)&hint, sizeof(hint)) < 0) {
        std::cerr << "Can't bind socket" << std::endl;
        close(listening);
        return 1;
    }

    if (listen(listening, SOMAXCONN) < 0) {
        std::cerr << "Can't listen" << std::endl;
        close(listening);
        return 1;
    }

    sockaddr_in client{};
    socklen_t clientSize = sizeof(client);
    int clientSocket = accept(listening, (sockaddr*)&client, &clientSize);

    if (clientSocket < 0) {
        std::cerr << "Can't accept client" << std::endl;
        close(listening);
        return 1;
    }

    char host[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client.sin_addr, host, INET_ADDRSTRLEN);
    std::cout << host << " connected on port "
              << ntohs(client.sin_port) << std::endl;

    close(listening);

    char buf[4096];

    while (true) {
        memset(buf, 0, 4096);
        int bytesReceived = recv(clientSocket, buf, 4096, 0);

        if (bytesReceived < 0) {
            std::cerr << "Error in recv()" << std::endl;
            break;
        }

        if (bytesReceived == 0) {
            std::cout << "Client disconnected" << std::endl;
            break;
        }

        std::string message(buf, bytesReceived);
        std::cout << message << std::endl;

        if (message == "#") {
            std::string answer = "bye";
            send(clientSocket, answer.c_str(), answer.size(), 0);
            break;
        }

        send(clientSocket, buf, bytesReceived, 0);
    }

    close(clientSocket);
    return 0;
}