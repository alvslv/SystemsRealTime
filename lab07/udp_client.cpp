#include <iostream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        std::cerr << "Can't create socket" << std::endl;
        return 1;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    std::string userInput;

    do {
        std::cout << "> ";
        getline(std::cin, userInput);

        if (userInput.size() > 0) {
            int sendResult = sendto(sock, userInput.c_str(), userInput.size(), 0,
                                    (sockaddr*)&server, sizeof(server));
            if (sendResult < 0) {
                std::cerr << "Error in sendto()" << std::endl;
                break;
            }
        }
    } while (userInput.size() > 0);

    close(sock);
    return 0;
}