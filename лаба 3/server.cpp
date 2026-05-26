#include "server.hpp"
#include <regex>
#include <algorithm>

Session::Session(tcp::socket socket, boost::asio::io_context& io_context, boost::asio::io_context::strand& strand)
    : socket_(std::move(socket)), io_context_(io_context), strand_(strand), timer_(io_context) {}

void Session::start() {
    log("НОВОЕ ПОДКЛЮЧЕНИЕ: " + socket_.remote_endpoint().address().to_string());
    do_read();
}

void Session::do_read() {
    auto self(shared_from_this());
    boost::asio::async_read_until(socket_, buffer_, "\n",
        [this, self](boost::system::error_code ec, std::size_t length) {
            if (!ec) {
                std::istream is(&buffer_);
                std::string command;
                std::getline(is, command);
                if (!command.empty() && command.back() == '\r') command.pop_back();
                
                // Убираем лишние пробелы в начале и конце
                command.erase(0, command.find_first_not_of(" "));
                command.erase(command.find_last_not_of(" ") + 1);

                if (!command.empty()) handle_command(command);
                do_read();
            } else {
                log("Клиент ушел.");
            }
        });
}

void Session::handle_command(const std::string& command) {
    log("КОМАНДА: " + command);

    auto self(shared_from_this());
    boost::asio::post(io_context_, [this, self, command]() {
        // Симуляция работы
        unsigned long long fact = 1;
        for(int i = 1; i <= 20; ++i) fact *= i;
        
        boost::asio::post(strand_, [this, self, command]() {
            // ПАРСИНГ КОМАНД
            if (command.rfind("remind", 0) == 0) {
                // ЗАДАЧА 3: Напоминание
                std::istringstream iss(command.substr(6));
                int seconds;
                if (iss >> seconds) {
                    std::string text;
                    std::getline(iss, text);
                    if (!text.empty() && text[0] == ' ') text = text.substr(1);
                    if (text.empty()) text = "Таймер сработал!";
                    
                    log("Старт таймера: " + std::to_string(seconds) + " сек.");
                    set_reminder(seconds, text);
                } else {
                    do_write("Формат: remind <сек> <текст>\n");
                }
            } 
            else if (command.find_first_of("+-*/") != std::string::npos) {
                // ЗАДАЧА 1: Калькулятор
                std::istringstream iss(command);
                double n1, n2;
                char op;
                if (iss >> n1 >> op >> n2) {
                    std::string res = calculate(n1, op, n2);
                    log("Результат: " + res);
                    do_write(res + "\n");
                } else {
                    do_write("Ошибка калькулятора (пример: 2 + 2)\n");
                }
            }
            else {
                // ЗАДАЧА 2: Среднее арифметическое
                std::istringstream iss(command);
                std::vector<double> numbers;
                double val;
                while (iss >> val) numbers.push_back(val);
                
                if (numbers.size() > 1) {
                    log("Считаем среднее для " + std::to_string(numbers.size()) + " чисел");
                    calculate_average(numbers);
                } else {
                    do_write("Неизвестная команда или мало чисел для среднего.\n");
                }
            }
        });
    });
}

std::string Session::calculate(double n1, char op, double n2) {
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

void Session::calculate_average(const std::vector<double>& numbers) {
    auto self(shared_from_this());
    double sum = 0;
    for (double n : numbers) sum += n;
    double avg = sum / numbers.size();
    
    std::ostringstream oss;
    oss << "Среднее: " << std::fixed << std::setprecision(2) << avg << "\n";
    
    std::string res = oss.str();
    log("Итог среднего: " + res);
    do_write(res);
}

void Session::set_reminder(int seconds, const std::string& text) {
    auto self(shared_from_this());
    do_write("Таймер запущен на " + std::to_string(seconds) + " сек.\n");
    
    timer_.expires_after(std::chrono::seconds(seconds));
    timer_.async_wait([this, self, text](const boost::system::error_code& ec) {
        if (!ec) {
            log("!!! ТАЙМЕР СРАБОТАЛ: " + text);
            do_write("[НАПОМИНАНИЕ]: " + text + "\n");
        }
    });
}

void Session::do_write(const std::string& message) {
    auto self(shared_from_this());
    boost::asio::async_write(socket_, boost::asio::buffer(message),
        [this, self](boost::system::error_code ec, std::size_t) {
            if (ec) log("Ошибка связи: " + ec.message());
        });
}

void Session::log(const std::string& message) {
    boost::asio::post(strand_, [message]() {
        std::cout << "[СЕРВЕР] " << message << std::endl << std::flush;
    });
}

Server::Server(boost::asio::io_context& io_context, short port, int thread_count)
    : io_context_(io_context),
      acceptor_(io_context, tcp::endpoint(tcp::v4(), port)),
      strand_(io_context) {
    
    do_accept();
    
    for (int i = 0; i < thread_count; ++i) {
        thread_pool_.emplace_back([this]() {
            io_context_.run();
        });
    }
    std::cout << ">>> СЕРВЕР ГОТОВ (ПОРТ " << port << ") <<<" << std::endl << std::flush;
}

void Server::do_accept() {
    acceptor_.async_accept([this](boost::system::error_code ec, tcp::socket socket) {
        if (!ec) {
            std::make_shared<Session>(std::move(socket), io_context_, strand_)->start();
        }
        do_accept();
    });
}
