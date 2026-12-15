#include "server.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <iostream>
#include <stdexcept>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>

bool parse_config(int argc, char* argv[], ServerConfig& config,
		  std::string& error) {
	config = {SOMAXCONN, 0}; // Default backlog and port

	try {
		if (argc > 1) {
			config.backlog = std::stoi(argv[1]);
			if (config.backlog <= 0) {
				error = "backlog must be positive";
				return false;
			}
		}
		if (argc > 2) {
			const int parsed_port = std::stoi(argv[2]);
			if (parsed_port < 0 || parsed_port > 65535) {
				error = "port must be between 0 and 65535";
				return false;
			}
			config.port = static_cast<std::uint16_t>(parsed_port);
		}
	} catch (const std::exception& ) {
		error = "Usage: must include port # and optional backlog length";
		return false;
	}

	return true;
}

int create_server_socket() {
	return socket(AF_INET, SOCK_STREAM, 0);
}

bool bind_server_socket(int fd, std::uint16_t port, std::string& error) {
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(port);

	if (bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
		error = std::strerror(errno);
		return false;
	}

	return true;
}

bool listen_on_socket(int fd, int backlog, std::string& error) {
	if (listen(fd, backlog) == -1) {
		error = std::strerror(errno);
		return false;
	}

	return true;
}

int accept_client(int server_fd, std::string& error) {
	int client_fd = accept(server_fd, nullptr, nullptr);
	if (client_fd == -1) {
		error = std::strerror(errno);
		return -1;
	}

	return client_fd;
}

// Reads one message, up to 100 bytes. This assumes the client sends
// a short request and then shuts down its writing side; TCP does not
// preserve message.
bool receive_message(int client_fd, std::string& message, std::string& error) {
	char buffer[100];
	const ssize_t count = read(client_fd, buffer, sizeof(buffer));
	if (count == -1) {
		error = std::strerror(errno);
		return false;
	}

	message.assign(buffer, static_cast<std::size_t>(count));
	return true;
}

bool send_response(int client_fd, const std::string& response, std::string& error) {
	std::size_t sent = 0;
	
	while (sent < response.size()) {
		const ssize_t count = 
			write(client_fd, response.data() + sent, response.size() - sent);
		
		if (count == -1) {
			if (errno == EINTR) {
				continue;
			}
			error = std::strerror(errno);
			return false;
		}

		if (count == 0) {
			error = "Connection closed while sending";
			return false;
		}

		sent += static_cast<std::size_t>(count);

	}

	return true;
}


int server(int argc, char* argv[]) {
	ServerConfig config{};
	std::string error;

	if (!parse_config(argc, argv, config, error)) {
		std::cout << error << '\n';
		return EXIT_FAILURE;
	}

	const int server_fd = create_server_socket();
	if (server_fd == -1) {
		std::cerr << "Failed to create socket" << std::strerror(errno) << '\n';
		return EXIT_FAILURE;
	}

	if (!bind_server_socket(server_fd, config.port, error)) {
		std::cerr << "Failed to bind socket" << error << '\n';
		close(server_fd);
		return EXIT_FAILURE;
	}

	if (!listen_on_socket(server_fd, config.backlog, error)) {
		std::cerr << "Failed to listen" << error << '\n';
		close(server_fd);
		return EXIT_FAILURE;
	}

	for (;;) {
		const int client_fd = accept_client(server_fd, error);
		if (client_fd == -1) {
			std::cerr << "Failed to accept client" << error << '\n';
			continue;
		}

		std::string message;
		if (!receive_message(client_fd, message, error)) {
			std::cerr << "Failed to read from client" << error << '\n';
		} else {
			const std::string response = message;
			if (!send_response(client_fd, response, error)) {
				std::cerr << "Failed to write to client" << error << '\n';
			}
		}

		close(client_fd);
	}

	close(server_fd);

	return EXIT_SUCCESS;
}
			
