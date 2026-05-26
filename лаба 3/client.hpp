#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <boost/asio.hpp>
#include <iostream>
#include <string>

using boost::asio::ip::tcp;

class Client {
public:
    Client(boost::asio::io_context& io_context, const std::string& host, const std::string& port);
    void send_command(const std::string& command);

private:
    void do_read();

    tcp::socket socket_;
    boost::asio::streambuf buffer_;
};

#endif
