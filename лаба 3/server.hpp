#ifndef SERVER_HPP
#define SERVER_HPP

#include <boost/asio.hpp>
#include <boost/bind/bind.hpp>
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <sstream>
#include <iomanip>
#include <thread>

using boost::asio::ip::tcp;

class Session : public std::enable_shared_from_this<Session> {
public:
    Session(tcp::socket socket, boost::asio::io_context& io_context, boost::asio::io_context::strand& strand);
    void start();

private:
    void do_read();
    void handle_command(const std::string& command);
    
    // Task 1: Calculator (Logic)
    std::string calculate(double n1, char op, double n2);
    
    // Task 2: Average (Logic)
    void calculate_average(const std::vector<double>& numbers);
    
    // Task 3: Reminder (Logic)
    void set_reminder(int seconds, const std::string& text);

    void do_write(const std::string& message);
    void log(const std::string& message);

    tcp::socket socket_;
    boost::asio::io_context& io_context_;
    boost::asio::io_context::strand& strand_;
    boost::asio::streambuf buffer_;
    boost::asio::steady_timer timer_;
};

class Server {
public:
    Server(boost::asio::io_context& io_context, short port, int thread_count);

private:
    void do_accept();

    tcp::acceptor acceptor_;
    boost::asio::io_context& io_context_;
    boost::asio::io_context::strand strand_;
    std::vector<std::thread> thread_pool_;
};

#endif
