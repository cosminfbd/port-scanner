# Port Scanner

A command-line TCP port scanner written in C++20 using Boost.Asio.

## Features

- Asynchronous TCP connection attempts using Boost.Asio.
- Hostname and IP address support.
- Configurable port ranges, connection limits, and timeouts.
- Port classification: `OPEN`, `CLOSED`, `FILTERED`, and `ERROR`.
- Common service names based on well-known port numbers.
- Passive banner grabbing from open TCP ports when data is available.
- Color-coded terminal output and a final scan summary.

## Technologies

- **C++20**
- **Boost.Asio** – asynchronous networking
- **Boost.Program_options** – command-line argument parsing
- **CMake** – build configuration

## Build

### Requirements

- A compiler with C++20 support
- CMake 4.3 or later
- Boost with the Program_options component

On macOS, the dependencies can be installed using Homebrew:

```bash
brew install cmake boost
```

Clone and build the project:

```bash
git clone https://github.com/cosminfbd/port-scanner.git
cd port-scanner
cmake -S . -B build
cmake --build build
```

> The current CMake configuration includes the Apple Silicon Homebrew Boost path (`/opt/homebrew/opt/boost`). Adjust or remove this setting in `CMakeLists.txt` if Boost is installed elsewhere.

## Usage

Display the available options:

```bash
./build/Port_Scanner --help
```

Scan a small range of TCP ports on your local machine:

```bash
./build/Port_Scanner -d 127.0.0.1 -p 8000-8010
```

### Command-line options

| Short | Long | Description | Default |
|---|---|---|---|
| `-h` | `--help` | Display help | - |
| `-d` | `--domain` | Target hostname or IP address | `127.0.0.1` |
| `-p` | `--ports` | Port range (`start-end` or `N` for ports 1 through N) | `1-1024` |
| `-t` | `--threads` | Maximum concurrent connection operations | `100` |
| `-e` | `--expirytime` | Timeout in seconds | `2` |
| `-v` | `--verbose` | Reserved option; not yet implemented | - |

## How It Works

The scanner resolves the target hostname, prepares a queue of ports, and attempts TCP connections asynchronously. A Boost.Asio strand coordinates the asynchronous handlers, and timers limit connection and banner-reading operations. The concurrency limit controls in-flight operations rather than the number of operating-system threads.

Results include the port number, connection status, a known service name when available, and any received banner. A summary reports the number of open, closed, filtered, and error results.

### Limitations

- TCP scanning only; UDP scanning is not implemented.
- Service names are inferred from port numbers, not verified through protocol detection.
- A `FILTERED` result indicates a connection timeout, not necessarily a firewall.
- Banner grabbing only receives data sent by the remote service; some services will not provide a banner.

## Project Structure

```text
port-scanner/
├── src/
│   ├── PortScanner.cpp
│   └── PortScanner.h
├── .gitignore
├── CMakeLists.txt
├── main.cpp
└── README.md
```

## Disclaimer

This project is intended for educational purposes and authorized network diagnostics. Only scan systems that you own or have explicit permission to test.
