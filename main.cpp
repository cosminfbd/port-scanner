#include <iostream>
#include <boost/program_options.hpp>

#include "src/PortScanner.h"

namespace po = boost::program_options;

int main(const int argc, const char* argv[]) {
    po::options_description description("Allowed options");
    description.add_options()
        ("help,h", "show help message")
        ("domain,d", po::value<std::string>()->default_value("127.0.0.1"), "set domain name or IP address")
        ("ports,p", po::value<std::string>()->default_value("1-1024"), "set a port range from 1 to n")
        ("threads,t", po::value<int>()->default_value(100), "max concurrent threads")
        ("expirytime,e", po::value<int>()->default_value(2)->value_name("seconds"), "expiry time in seconds")
        ("verbose,v", "verbose output");

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, description), vm);
    po::notify(vm);

    if (vm.contains("help")) {
        std::cout << description << std::endl;
        std::cout << "Examples:" << std::endl;
        std::cout << "Scan common ports on localhost:" << std::endl;
        std::cout << "\t./port_scanner -d 127.0.0.1 -p 1-1024" << std::endl << std::endl;
        std::cout << "Full TCP port scan:" << std::endl;
        std::cout << "\t./port_scanner -d 192.168.1.1 -p 65535 -t 200" << std::endl << std::endl;
        std::cout << "Legal/Ethical warning: Scan only systems you own or have explicit permission to test." << std::endl;
        return 0;
    }

    auto domainName = vm["domain"].as<std::string>();
    auto ports = vm["ports"].as<std::string>();
    auto maxConcurrentConnections = vm["threads"].as<int>();
    auto expiryTime = vm["expirytime"].as<int>();

    PortScanner portScanner{domainName, ports, maxConcurrentConnections, expiryTime};
    portScanner.start();
    portScanner.run();

    return 0;
}
