#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>
#include <thread>

const int BUFFER_SIZE = 1024;

void ReceiveMessages(int client_fd, bool& connected) {
    char buffer[BUFFER_SIZE];
    
    while (connected) {
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            std::cout << buffer;
            std::cout.flush();
        } else if (bytes_received == 0) {
            std::cout << "\nСервер разорвал соединение" << std::endl;
            connected = false;
            break;
        } else {
            if (connected) {
                std::cout << "\nОшибка получения данных" << std::endl;
            }
            connected = false;
            break;
        }
    }
}

int main() {
    int client_fd;
    struct sockaddr_in server_addr;
    
    client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0) {
        std::cout << "Ошибка создания сокета" << std::endl;
        return 1;
    }
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        std::cout << "Неверный адрес сервера" << std::endl;
        close(client_fd);
        return 1;
    }
    
    if (connect(client_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cout << "Ошибка подключения к серверу" << std::endl;
        close(client_fd);
        return 1;
    }
    
    std::cout << "Подключено к серверу 127.0.0.1:8080" << std::endl;
    
    bool connected = true;
    std::thread receiver(ReceiveMessages, client_fd, std::ref(connected));
    
    std::string input;
    while (connected) {
        std::cout << "> ";
        std::getline(std::cin, input);
        
        if (!connected) break;
        
        if (input == "exit") {
            send(client_fd, "exit", 4, 0);
            connected = false;
            break;
        } else if (!input.empty()) {
            send(client_fd, input.c_str(), input.length(), 0);
        }
    }
    
    if (receiver.joinable()) {
        receiver.join();
    }
    
    close(client_fd);
    std::cout << "Клиент завершил работу" << std::endl;
    
    return 0;
}