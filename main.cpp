#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <csignal> // Для роботи з сигналами
#include <algorithm>
#include <string>

#include "m_functions.h"

// Глобальна змінна для контролю циклу
bool keep_running = true;

const uint32_t C_TcpPort = 9779;

// Обробник сигналу (Ctrl+C)
void signal_handler(int signal) {
    if (signal == SIGINT) {
        std::cout << "\n[!] Отримано сигнал завершення (Ctrl+C). Закриваємо сервер..." << std::endl;
        keep_running = false;
    }
}

int main() {
    // Реєструємо обробник сигналу SIGINT
    std::signal(SIGINT, signal_handler);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Помилка створення сокета");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // --- ДОДАЄМО ТАЙМ-АУТ ДЛЯ ACCEPT ---
    struct timeval timeout;
    timeout.tv_sec = 1;  // 1 секунда
    timeout.tv_usec = 0;
    // SO_RCVTIMEO дозволяє accept() виходити за тайм-аутом
    setsockopt(server_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));


    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(C_TcpPort);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Помилка bind");
        close(server_fd);
        return 1;
    }

    listen(server_fd, 5);
    std::cout << "Сервер працює на порту "<<C_TcpPort<<". Натисніть Ctrl+C для виходу." << std::endl;

    // Головний цикл тепер залежить від keep_running
    char buffer[1024] = {0};
    std::string buffer_str;
    buffer_str.resize(1024);

    while (keep_running) {
        sockaddr_in client_addr;
        socklen_t addr_len = sizeof(client_addr);

        // ВАЖЛИВО: accept() — це блокуюча операція.
        // На Linux Ctrl+C перерве accept() і вона поверне -1.
        int client_socket = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);

        if (client_socket < 0) {	
            continue;
        }

        std::cout << "Клієнт підключився: " << inet_ntoa(client_addr.sin_addr) << std::endl;

        buffer_str = "";
        buffer_str.resize(1024);
        int data_size = read(client_socket, buffer_str.data(), buffer_str.size());
        buffer_str = buffer_str.substr(0, data_size);

        if(buffer_str.substr(buffer_str.size()-C_end.size(), C_end.size()) == C_end){
            std::cout<<"Read "<<data_size<<" bytes. : "<<buffer_str<<"End OK"<<std::endl;
        } else {
            std::cout<<"End error: "<<buffer_str.substr(buffer_str.size()-C_end.size(), C_end.size())<<std::endl;
            continue;
        }

        if(buffer_str.size()>=C_handshake.size() && buffer_str.substr(0, C_handshake.size()) == C_handshake){
            send(client_socket, C_handshake.data(), C_handshake.size(), 0);
            close(client_socket);
            continue;
        }

        if(buffer_str.size()>=C_command.size() && buffer_str.substr(0, C_command.size()) == C_command){
            handle_command(buffer_str);
	        send(client_socket, C_OK.data(), C_OK.size(), 0);
            close(client_socket);
            continue;
        }

        if(buffer_str.size()>=C_read_osd.size() && buffer_str.substr(0, C_read_osd.size()) == C_read_osd){
            std::string osd_reply = C_osd;
            osd_reply.append(read_osd());
            osd_reply.append(C_end);

            send(client_socket, osd_reply.data(), osd_reply.size(), 0);
            close(client_socket);
            continue;
        }

        if(buffer_str.size()>=C_write_osd.size() && buffer_str.substr(0, C_write_osd.size()) == C_write_osd){
            send(client_socket, C_write_osd.data(), C_write_osd.size(), 0);
            write_osd(buffer_str);
            close(client_socket);
            continue;
        }

        if(buffer_str.size()>=C_stream.size() && buffer_str.substr(0, C_stream.size()) == C_stream){
            send(client_socket, C_commandOK.data(), C_commandOK.size(), 0);
            close(client_socket);
            std::string ip = inet_ntoa(client_addr.sin_addr);
            std::cout<<buffer_str<<"  "<<ip<<std::endl;
            std::string cmd = buffer_str.substr(C_stream.size(),
                                                buffer_str.size()-C_stream.size());
            cmd = cmd.substr(0, cmd.size()-C_end.size());
            std::string arrayOfSubStr[100];
            int index = 0;
            splitString(cmd, '_', arrayOfSubStr, index);
            if(index >= 3){
                start_stream(ip, arrayOfSubStr[2], arrayOfSubStr[1] == "ON");
            }
            continue;
        }

        send(client_socket, C_unknown.data(), C_unknown.size(), 0);

        close(client_socket);
    }
    start_stream("", "", false);

    // Коректне закриття основного сокета перед виходом
    std::cout << "Очищення ресурсів..." << std::endl;
    close(server_fd);
    std::cout << "Сервер зупинено." << std::endl;

    return 0;
}
