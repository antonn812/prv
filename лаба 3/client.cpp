#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>

using boost::asio::ip::tcp;

void run_client() {
    try {
        boost::asio::io_context io_context;
        tcp::socket socket(io_context);
        tcp::resolver resolver(io_context);
        
        // Подключаемся
        boost::asio::connect(socket, resolver.resolve("127.0.0.1", "8080"));
        
        std::cout << "--- КЛИЕНТ ПОДКЛЮЧЕН ---" << std::endl;
        std::cout << "Команды: '10 + 5', '1 2 3', 'remind 5 Текст', 'exit'" << std::endl;

        while (true) {
            std::cout << "> " << std::flush;
            std::string line;
            if (!std::getline(std::cin, line) || line == "exit") break;
            
            line += "\n";
            boost::asio::write(socket, boost::asio::buffer(line));

            // Читаем ответ (синхронно для простоты)
            boost::asio::streambuf buffer;
            boost::asio::read_until(socket, buffer, "\n");
            std::istream is(&buffer);
            std::string response;
            std::getline(is, response);
            std::cout << "[СЕРВЕР]: " << response << std::endl;
        }
    } catch (std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    run_client();
    return 0;
}
