#include <cstdint>
#include <string>

struct ServerConfig {
	int backlog;
	std::uint16_t port;
};

bool parse_config(int argc, char* argv[], ServerConfig& config,
		  std::string& error);

int create_server_socket();
bool bind_server_socket(int fd, std::uint16_t port, std::string& error);
bool listen_on_socket(int fd, int backlog, std::string& error);
int accept_client(int client_fd, std::string& error);
bool receive_message(int client_fd, std::string& message, std::string& error);
bool send_response(int client_fd, const std::string& response,
		   std::string& error);

int server(int argc, char* argv[]);
