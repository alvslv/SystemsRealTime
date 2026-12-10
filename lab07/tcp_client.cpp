#include <iostream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "Can't create socket" << std::endl;
        return 1;
    }

    sockaddr_in hint{};
    hint.sin_family = AF_INET;
    hint.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &hint.sin_addr);

    if (connect(sock, (sockaddr*)&hint, sizeof(hint)) < 0) {
        std::cerr << "Can't connect to server" << std::endl;
        close(sock);
        return 1;
    }

    std::string userInput;

    while (true) {
        std::cout << "> ";
        getline(std::cin, userInput);

        if (userInput.size() == 0) {
            continue;
        }

        int sendResult = send(sock, userInput.c_str(), userInput.size(), 0);
        if (sendResult < 0) {
            std::cerr << "Error in send()" << std::endl;
            break;
        }

        char buf[4096]{};
        int bytesReceived = recv(sock, buf, 4096, 0);

        if (bytesReceived <= 0) {
            std::cout << "Server disconnected" << std::endl;
            break;
        }

        std::cout << "SERVER> " << std::string(buf, bytesReceived) << std::endl;

        if (userInput == "#") {
            break;
        }
    }

    close(sock);
    return 0;
}