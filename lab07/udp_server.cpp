#include <iostream>
#include <string>
#include <cstring>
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

    sockaddr_in hint{};
    hint.sin_family = AF_INET;
    hint.sin_port = htons(54000);
    hint.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sock, (sockaddr*)&hint, sizeof(hint)) < 0) {
        std::cerr << "Can't bind socket" << std::endl;
        close(sock);
        return 1;
    }

    char buf[4096];
    sockaddr_in client{};
    socklen_t clientSize = sizeof(client);

    while (true) {
        memset(buf, 0, 4096);
        clientSize = sizeof(client);

        int bytesReceived = recvfrom(sock, buf, 4096, 0,
                                     (sockaddr*)&client, &clientSize);
        if (bytesReceived < 0) {
            std::cerr << "Error in recvfrom()" << std::endl;
            break;
        }

        char clientIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client.sin_addr, clientIp, INET_ADDRSTRLEN);

        std::cout << "Message recv from " << clientIp << " : "
                  << std::string(buf, bytesReceived) << std::endl;
    }

    close(sock);
    return 0;
}