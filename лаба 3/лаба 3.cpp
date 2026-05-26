#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <thread>
#include <windows.h>

using boost::asio::ip::tcp;

// Функция для расчетов (Задача 1)
std::string calculate(double n1, char op, double n2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    if (op == '+') oss << (n1 + n2);
    else if (op == '-') oss << (n1 - n2);
    else if (op == '*') oss << (n1 * n2);
    else if (op == '/') {
        if (n2 != 0) oss << (n1 / n2);
        else return "Ошибка: Деление на ноль";
    } else return "Ошибка: Операция не поддерживается";
    return oss.str();
}

// Сессия клиента
void session(tcp::socket socket) {
    try {
        std::cout << "[СЕРВЕР] Клиент подключен: " << socket.remote_endpoint() << std::endl;
        
        for (;;) {
            boost::asio::streambuf buffer;
            boost::system::error_code ec;
            
            // Читаем команду
            boost::asio::read_until(socket, buffer, '\n', ec);
            if (ec) break;

            std::istream is(&buffer);
            std::string command;
            std::getline(is, command);
            if (!command.empty() && command.back() == '\r') command.pop_back();

            std::cout << "[СЕРВЕР] Получено: " << command << std::endl;

            std::string response;

            // Логика варианта 4
            if (command.rfind("remind", 0) == 0) {
                // Задача 3: Таймер
                std::istringstream iss(command.substr(6));
                int seconds;
                if (iss >> seconds) {
                    std::string text;
                    std::getline(iss, text);
                    if (!text.empty() && text[0] == ' ') text = text.substr(1);
                    
                    response = "Таймер запущен на " + std::to_string(seconds) + " сек.\n";
                    boost::asio::write(socket, boost::asio::buffer(response));

                    // Запускаем таймер в отдельном потоке (асинхронность по заданию)
                    std::thread([text, seconds, &socket]() {
                        std::this_thread::sleep_for(std::chrono::seconds(seconds));
                        std::string msg = "[НАПОМИНАНИЕ]: " + text + "\n";
                        boost::system::error_code ignored_ec;
                        boost::asio::write(socket, boost::asio::buffer(msg), ignored_ec);
                    }).detach();
                    continue;
                }
            } else if (command.find_first_of("+-*/") != std::string::npos) {
                // Задача 1: Калькулятор
                std::istringstream iss(command);
                double n1, n2;
                char op;
                if (iss >> n1 >> op >> n2) response = calculate(n1, op, n2);
                else response = "Ошибка формата";
            } else {
                // Задача 2: Среднее
                std::istringstream iss(command);
                std::vector<double> nums;
                double val;
                while (iss >> val) nums.push_back(val);
                if (nums.size() > 1) {
                    double sum = 0;
                    for (double d : nums) sum += d;
                    std::ostringstream oss;
                    oss << "Среднее: " << std::fixed << std::setprecision(2) << (sum / nums.size());
                    response = oss.str();
                } else response = "Неизвестная команда";
            }

            response += "\n";
            boost::asio::write(socket, boost::asio::buffer(response));
            std::cout << "[СЕРВЕР] Отправлено: " << response;
        }
    } catch (std::exception& e) {
        std::cerr << "[СЕРВЕР] Ошибка: " << e.what() << std::endl;
    }
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    try {
        boost::asio::io_context io_context;
        tcp::acceptor acceptor(io_context, tcp::endpoint(tcp::v4(), 8080));
        std::cout << ">>> СЕРВЕР ЗАПУЩЕН (ПОРТ 8080) <<<" << std::endl;

        for (;;) {
            tcp::socket socket(io_context);
            acceptor.accept(socket);
            // Для каждого клиента свой поток (Многопоточность по заданию)
            std::thread(session, std::move(socket)).detach();
        }
    } catch (std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << std::endl;
    }
    return 0;
}
