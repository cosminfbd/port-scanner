#ifndef PORT_SCANNER_PORTSCANNER_H
#define PORT_SCANNER_PORTSCANNER_H


#include <boost/asio.hpp>
#include <string>
#include <unordered_map>
#include <queue>

class PortScanner {
private:
    static const std::unordered_map<int, std::string> _basicPorts;
    static const int MAX_PORT;

    boost::asio::io_context _io;
    boost::asio::ip::tcp::resolver _resolver{_io};
    boost::asio::ip::tcp::endpoint _endpoint;
    boost::asio::strand<boost::asio::io_context::executor_type> _strand{_io.get_executor()};

    std::queue<int> _q;
    int _count;
    int MAX_THREADS;
    int _openPorts;
    int _closedPorts;
    int _filteredPorts;
    int _errorPorts;

    std::string _domainName;
    int _startPort;
    int _endPort;
    int _expiryTime;

    void scan();
    void setup_queue();
    void parse_ports(const std::string& ports);

public:
    PortScanner() = delete;
    PortScanner(std::string domainName, const std::string& ports, int threads, int expiryTime);
    PortScanner(const PortScanner&) = delete;
    ~PortScanner() = default;

    void set_domainName(const std::string& domainName);
    void set_startPort(int startPort);
    void set_endPort(int endPort);
    void set_ports(const std::string& ports);
    void set_maxThreads(int maxThreads);
    void set_expiryTime(int expiryTime);

    void start();
    void run();
};


#endif //PORT_SCANNER_PORTSCANNER_H
