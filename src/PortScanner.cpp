#include "PortScanner.h"

#include <iostream>

using boost::asio::ip::tcp;

namespace Color {
    constexpr char Green[] = "\033[32m";
    constexpr char Red[] = "\033[31m";
    constexpr char Yellow[] = "\033[33m";
    constexpr char Reset[] = "\033[0m";
}

const std::unordered_map<int, std::string> PortScanner::_basicPorts{
    {21, "FTP"},
    {22, "SSH"},
    {23, "TelNet"},
    {25, "SMTP"},
    {53, "DNS"},
    {67, "DHCP server"},
    {68, "DHCP client"},
    {80, "HTTP"},
    {110, "POP3"},
    {143, "IMAP"},
    {161, "SNMP"},
    {443, "HTTPS"},
    {445, "SMB"},
    {465, "SMTPS"},
    {993, "IMAPS"},
    {1080, "SOCKS"},
    {1521, "ORACLE DB"},
    {3306, "MySQL"},
    {3389, "RDP"},
    {5432, "PostgreSQL"},
    {6379, "Redis"},
};

const int PortScanner::MAX_PORT = 65535;

void PortScanner::setup_queue() {
    for (int port = _startPort; port <= _endPort; port++)
        _q.push(port);
}

void PortScanner::parse_ports(const std::string& ports) {
    auto delim = std::ranges::find(ports, '-');
    if (delim == ports.end()) {
        _startPort = 1;
        _endPort = std::stoi(ports);
        return;
    }

    std::string start;
    std::string end;
    auto i = ports.begin();
    for (; i != ports.end(); ++i) {
        if (*i == '-')
            break;
        start += *i;
    }
    for (++i; i != ports.end(); ++i)
        end += *i;

    const int startPort = std::stoi(start);
    const int endPort = std::stoi(end);
    if (startPort == 0 || endPort > MAX_PORT || startPort > endPort) {
        _startPort = 1;
        _endPort = MAX_PORT;
    }
    else {
        _startPort = startPort;
        _endPort = endPort;
    }
}

PortScanner::PortScanner(std::string domainName, const std::string& ports, const int threads, const int expiryTime)
    : _q{std::queue<int>()}, _count{0}, MAX_THREADS{threads}, _openPorts{0}, _closedPorts{0}, _filteredPorts{0}, _errorPorts{0},
    _domainName{std::move(domainName)}, _startPort{1}, _endPort{MAX_PORT}, _expiryTime{expiryTime} {
    if (threads <= 0)
        throw std::invalid_argument("Concurrent connections must be positive.");
    if (expiryTime <= 0)
        throw std::invalid_argument("Expiry time must be positive.");
    parse_ports(ports);
    const auto resolvedEndpoints = _resolver.resolve(_domainName, "");
    _endpoint = *resolvedEndpoints.begin();
}

void PortScanner::set_domainName(const std::string& domainName) {
    const auto resolvedEndpoints = _resolver.resolve(domainName, "");

    _domainName = domainName;
    _endpoint = *resolvedEndpoints.begin();
}

void PortScanner::set_startPort(const int startPort) {
    _startPort = startPort;
}

void PortScanner::set_endPort(const int endPort) {
    _endPort = endPort;
}

void PortScanner::set_ports(const std::string& ports) {
    parse_ports(ports);
}

void PortScanner::set_maxThreads(const int maxThreads) {
    if (maxThreads <= 0)
        throw std::invalid_argument("Concurrent connections must be positive.");
    MAX_THREADS = maxThreads;
}

void PortScanner::set_expiryTime(const int expiryTime) {
    if (expiryTime <= 0)
        throw std::invalid_argument("Expiry time must be positive.");
    _expiryTime = expiryTime;
}

void PortScanner::start() {
    setup_queue();
    for (int i = 0; i < MAX_THREADS; i++)
        boost::asio::post(_strand, [this]() { scan(); });
}

void PortScanner::run() {
    std::cout << "PORT\tSTATE\tSERVICE\tBANNER" << std::endl;
    _io.run();
    std::cout << std::endl;
    std::cout << "Result" << std::endl;
    std::cout << "  " << Color::Green << "Open ports: " << _openPorts << Color::Reset << std::endl;
    std::cout << "  " << Color::Red << "Closed ports: " << _closedPorts << Color::Reset << std::endl;
    std::cout << "  " << Color::Yellow << "Filtered ports: " << _filteredPorts << Color::Reset << std::endl;
    std::cout << "  " << Color::Red << "Errors: " << _errorPorts << Color::Reset << std::endl;
}

void PortScanner::scan() {
    if (_q.empty() || _count >= MAX_THREADS)
        return;

    int port = _q.front();
    _q.pop();
    ++_count;

    auto socket = std::make_shared<tcp::socket>(_io);
    const auto timer = std::make_shared<boost::asio::steady_timer>(_io);
    auto complete = std::make_shared<bool>(false);

    tcp::endpoint endpoint(_endpoint.address(), port);

    timer->expires_after(std::chrono::seconds(_expiryTime));

    timer->async_wait(
        boost::asio::bind_executor(
            _strand,
            [this, complete, socket, port](const boost::system::error_code& errorCode) {
                if (!errorCode && !*complete) {
                    *complete = true;
                    socket->close();
                    std::cout << port << '\t' << Color::Yellow << "FILTERED" << Color::Reset << "\tNULL\tNULL\n";
                    ++_filteredPorts;
                    --_count;
                    scan();
                }
            }
        )
    );

    socket->async_connect(
        endpoint,
        boost::asio::bind_executor(
            _strand,
            [this, socket, timer, port, complete](const boost::system::error_code& errorCode) {
                if (*complete)
                    return;
                *complete = true;
                timer->cancel();

                std::string serviceName = "---";
                auto banner = std::make_shared<std::string>("---");

                auto basicPort = _basicPorts.find(port);
                if (basicPort != _basicPorts.end())
                    serviceName = basicPort->second;

                if (!errorCode) {
                    auto buffer = std::make_shared<std::array<char, 128>>();
                    auto bannerTimer = std::make_shared<boost::asio::steady_timer>(_io);

                    bannerTimer->expires_after(std::chrono::seconds(_expiryTime));

                    bannerTimer->async_wait(
                        boost::asio::bind_executor(
                            _strand,
                            [socket](const boost::system::error_code& ec) {
                                if (!ec) {
                                    boost::system::error_code ignored;
                                    socket->close(ignored);
                                }
                            }
                        )
                    );

                    socket->async_read_some(
                        boost::asio::buffer(*buffer),
                        boost::asio::bind_executor(
                            _strand,
                            [this, socket, bannerTimer, port, buffer, banner, serviceName](const boost::system::error_code& ec, const unsigned int n) {
                                bannerTimer->cancel();
                                if (!ec && n > 0)
                                    banner->assign(buffer->data(), n);
                                std::cout << port << '\t' << Color::Green << "OPEN" << Color::Reset << "\t" << serviceName << "\t" << *banner << std::endl;
                                ++_openPorts;
                                --_count;
                                scan();
                            }
                        )
                    );
                }
                else {
                    if (errorCode == boost::asio::error::connection_refused) {
                        std::cout << port << '\t' << Color::Red << "CLOSED" << Color::Reset << "\t" << serviceName << "\t---\n";
                        ++_closedPorts;
                    } else {
                        std::cout << port << '\t' << Color::Red << "ERROR" << Color::Reset << "\t" << errorCode.message() << '\n';
                        ++_errorPorts;
                    }

                    --_count;
                    scan();
                }
            }
        )
    );
}