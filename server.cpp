#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cerrno>
#include <fstream> 
#include <sstream>
#include <thread>
#include <vector>
#include <mutex>
#include <unordered_map> 

const int PORT = 8080;
const int BUFFER_SIZE = 1024;

struct ClientInfo
{
    std::string name;
    std::string mode;
};



class Server{
    private:
        int server_fd;
        struct sockaddr_in address;
        std::ofstream history;
        std::unordered_map<int, ClientInfo> clients;
        std::mutex client_mutex;
        std::vector<std::thread> client_threads;
        

        
    public:
        Server(): server_fd(0){
            memset(&address, 0, sizeof(address));
            address.sin_family = AF_INET;
            history.open("history.txt", std::ios::app);
            if(!history.is_open()){
                std::cout << "Файл истории не открылся" << std::endl;
            }


        }
        ~Server(){
            if(server_fd > 0){
                close(server_fd);
            }
            if(history.is_open()){
                history.close();
            }
            for(auto& thread : client_threads){
                if(thread.joinable()){
                    thread.join();
                }
            }
        }
        bool CreateSocket(){
            server_fd = socket(AF_INET, SOCK_STREAM, 0);
            if(server_fd  < 0){
                std::cout << "Сокет создался с ошибкой" << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сокет создан" << std::endl;
            return 1;
        }

        bool SetSocketOpt(){
            int opt = 1;

            if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
                std::cout << "Настройка сокета не удалась. " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сокет настроен" << std::endl;
            return 1;
        }

        bool BindSocker(int port){
            address.sin_addr.s_addr = INADDR_ANY;
            address.sin_port = htons(port);
            if(bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0){
                std::cout << "Ошибка привязки " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Привязка прошла успешно" << std::endl;
            return 1;
            
        }

        bool StartListening(){
            if(listen(server_fd, 5) < 0){
                std::cout << "Почему-то мы не можем слышать. Ошибка: " << strerror(errno) << std::endl;
                return 0;
            }
            std::cout << "Сервер вас слушает" << std::endl;
            return 1;
        }

        bool AcceptClients(){
            std::cout << "Ожидаем клиентов" << std::endl;
            while(true){
                int client = accept(server_fd, nullptr, nullptr);
                if(client < 0){
                    std::cout << "Клиент не смог подключиться " << strerror(errno) << std::endl;
                    continue;
                }
                std::cout << "Клиент подключился" << std::endl;
                client_threads.emplace_back([this, client](){
                    this ->HandleClient(client);
                });
                std::cout << "Поток создан. Всего: " << client_threads.size() << std::endl;
            }
            return 1;
        
        }

        std::string ReadHistory(){
            std::ifstream history("history.txt");
            if(!history.is_open()){
                return("История пуста или файл не найден\n");
            }
            std::stringstream buf;
            std::string line;
            while(std::getline(history, line)){
                buf << line << "\n";
            }
            history.close();
            return buf.str();
        }

        bool ClientCommunication(int client_socket){
            char buf[BUFFER_SIZE] = {0};
            while (true)
            {
                int reader = read(client_socket, buf, BUFFER_SIZE);
                if(reader < 0){
                    std::cout << "Ошибка чтения" << strerror(errno) << std::endl;
                    return 0;
                }else if(reader == 0){
                    std::cout << "Клиент отключился" << std::endl;
                    return 1;
                }
                buf[reader] = '\0';
                int len = strlen(buf);
                while(len > 0 && (buf[len-1] == '\n' || buf[len-1] == '\r')) {
                    buf[len-1] = '\0';
                    len--;
                }

                if(strcmp(buf, "/history") == 0){
                    std::string history_text = ReadHistory();
                    if(send(client_socket, history_text.c_str(), history_text.length(), 0) < 0){
                        std::cout << "Ошибка отправки истории: " << strerror(errno) << std::endl;
                        return 0;
                    }else{
                        std::cout << "История отправлена клиенту" << std::endl;
                    }
                    continue;
                }
                if(strncmp(buf, "/name ", 6) == 0){
                    std::string name = buf + 6;
                    if(name.empty()){
                        const char* error = "Ошибка: укажите имя после /name\n";
                        send(client_socket, error, strlen(error), 0);
                    }else{
                        {
                            clients[client_socket].name = name;
                        }
                        std::string response = "Ваше имя изменено на " + name + "\n";
                        send(client_socket, response.c_str(), response.length(), 0);
                    }
                    continue;

                }
                if(strcmp(buf, "/pingpong") == 0){
                    {
                        std::lock_guard<std::mutex> lock(client_mutex);
                        clients[client_socket].mode = "pingpong";
                    }
                    std::string response = "Режим pingpong активирован \n";
                    send(client_socket, response.c_str(), response.length(), 0);
                    continue;
                }
                if(strcmp(buf, "/chat") == 0){
                    {
                        std::lock_guard<std::mutex> lock(client_mutex);
                        clients[client_socket].mode = "chat";
                    }
                    std::string response = "Режим chat активирован \n";
                    send(client_socket, response.c_str(), response.length(), 0);
                    continue;
                }


                if(strcmp(buf, "exit") == 0){
                    std::cout << "Клиент ушел" << std::endl;
                    break;
                }
                std::string current_mode;
                std::string client_name;
                
                {
                    std::lock_guard<std::mutex> lock(client_mutex);
                    current_mode = clients[client_socket].mode;
                    client_name = clients[client_socket].name;
                }
                if(current_mode == "pingpong"){
                     const char* respons = "pong\n";
                    if(send(client_socket, respons, strlen(respons), 0) < 0){
                        std::cout << "Ошибка отправки: " << strerror(errno) << std::endl;
                        return 0;
                    }
                    std::cout << "pong отправлен" << std::endl;
                }else if(current_mode == "chat"){
                    std::string chat_message = client_name + ": " + buf + "\n";
                    {
                        std::lock_guard<std::mutex> lock(client_mutex);
                        if(history.is_open()){
                            history << "[ЧАТ] " << client_name << ": " << buf << std::endl;
                        }
                        for(const auto& p : clients){
                            int other_socket = p.first;
                            const ClientInfo& other_info = p.second;
                            if(other_socket == client_socket) continue;
                            if(other_info.mode == "chat"){
                                send(other_socket, chat_message.c_str(), chat_message.length(), 0);
                            }
                        }
                    }
                }
            }
            return 1;

        }

        void HandleClient(int client_socket){
            std::cout << "Запущен поток для клиента с сокетом" << client_socket << std::endl;
            {
                std::lock_guard<std::mutex> lock(client_mutex);
                clients[client_socket] = {"Guest", "pingpong"};
                std::cout << "Клиент зарегестрировался. Всего: " << clients.size() << std::endl;
            }
            const char* welcome = 
                "Добро пожаловать! Вы в режиме pingpong.\n"
                "Доступные команды:\n"
                "  /name <ваше_имя> - установить имя\n"
                "  /pingpong        - режим игры с сервером\n"
                "  /chat            - режим группового чата\n"
                "  /history         - просмотреть историю\n"
                "  exit             - выход\n\n"
                "Отправьте любое сообщение чтобы получить 'pong':\n";

            send(client_socket, welcome, strlen(welcome), 0);
            ClientCommunication(client_socket);
            {
                std::lock_guard<std::mutex> lock(client_mutex);
                clients.erase(client_socket);
                std::cout << "Клиент отключился. Всего: " << clients.size() << std::endl;
                
            }
            close(client_socket);
            std::cout << "Завершен поток для клиента с сокетом " << client_socket << std::endl;
        }
};

int main(){
    std::cout << "Start " << std::endl;
    Server server;
    if(!server.CreateSocket()){
        return 1;
    }
    if(!server.SetSocketOpt()){
        return 1;
    }
    if(!server.BindSocker(PORT)){
        return 1;
    }
    std::cout << "Сервер готов к работе" << std::endl;

    if(!server.StartListening()){
        return 1;
    }
    if(!server.AcceptClients()){
        return 1;
    }
    return 0;
}