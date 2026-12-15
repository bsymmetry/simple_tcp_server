#define CATCH_CONFIG_MAIN

#include <catch2/catch.hpp>
#include "server.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string>

TEST_CASE ("Test Correct # and type of Args") {
	std::string error;
	ServerConfig config{};
	char program_name[] = "server";

	char* argv[] = {program_name, nullptr};
	CHECK(parse_config(1, argv, config, error) == true);
	CHECK(error.empty());

	char backlog[] = "100";
	char* argv1[] = {program_name, backlog};
	CHECK(parse_config(2, argv1, config, error) == true);

	char port[] = "42";
	char* argv2[] = {program_name, backlog, port};
	CHECK(parse_config(3, argv2, config, error) == true);

	char bad_backlog[] = "-100";
	char* argv3[] = {program_name, bad_backlog, port};
	CHECK(parse_config(3, argv3, config, error) == false);
	CHECK(error == "backlog must be positive");

	char bad_port[] = "-2";
	char* argv4[] = {program_name, backlog, bad_port};
	CHECK(parse_config(3, argv4, config, error) == false);
	CHECK(error == "port must be between 0 and 65535");
}

TEST_CASE ("Test socket was initialized correctly") {
	CHECK(create_server_socket() == 3);
}

TEST_CASE ("Test socket was bound correctly") {
	std::string error;

	REQUIRE_FALSE(bind_server_socket(-1, 8080, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Bad file descriptor");
	
	int fd = create_server_socket();
	CHECK(bind_server_socket(fd, 8080, error));

	close(fd);
}

TEST_CASE ("Test socket is listening") {
	std::string error;

	REQUIRE_FALSE(listen_on_socket(-1, 100, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Bad file descriptor");

	int fd = create_server_socket();
	bind_server_socket(fd, 8080, error);
	CHECK(listen_on_socket(fd, 100, error));
	close(fd);
}

TEST_CASE ("Test socket accepted client") {
	std::string error;

	REQUIRE(accept_client(-1, error) == -1);
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Bad file descriptor");

	error = "";
	int server_fd = create_server_socket();
	REQUIRE(server_fd >= 0);
	REQUIRE(bind_server_socket(server_fd, 0, error));
	REQUIRE(listen_on_socket(server_fd, 10, error));

	sockaddr_in server_addr{};
	socklen_t addr_len = sizeof(server_addr);
	REQUIRE(getsockname(server_fd, reinterpret_cast<sockaddr*>(&server_addr), &addr_len) == 0);
	int outgoing_fd = socket(AF_INET, SOCK_STREAM, 0);
	REQUIRE(outgoing_fd >= 0);

	server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	REQUIRE(connect(outgoing_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == 0);
	int accepted_fd = accept_client(server_fd, error);
	REQUIRE(accepted_fd >= 0);
	REQUIRE(error.empty());

	close(accepted_fd);
	close(outgoing_fd);
	close(server_fd);
}

TEST_CASE ("Test socket received message") {
	std::string test_message = "test_message";
	std::string error;

	REQUIRE_FALSE(receive_message(-1, test_message, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Bad file descriptor");

	int server_fd = create_server_socket();
	REQUIRE(server_fd >= 0);
	REQUIRE(bind_server_socket(server_fd, 8080, error));
	REQUIRE(listen_on_socket(server_fd, 10, error));

	sockaddr_in server_addr{};
	socklen_t addr_len = sizeof(server_addr);
	REQUIRE(getsockname(server_fd, reinterpret_cast<sockaddr*>(&server_addr), &addr_len) == 0);
	int outgoing_fd = socket(AF_INET, SOCK_STREAM, 0);
	REQUIRE(outgoing_fd >= 0);
	
	server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	REQUIRE(connect(outgoing_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == 0);

	int accepted_fd = accept_client(server_fd, error);
	REQUIRE(accepted_fd >= 0);
	const ssize_t written = write(outgoing_fd, test_message.data(), test_message.size());
	REQUIRE(written == static_cast<ssize_t>(test_message.size()));

	std::string received_message;
	REQUIRE(receive_message(accepted_fd, received_message, error));
	REQUIRE(received_message == test_message);

	close(accepted_fd);
	close(outgoing_fd);
	close(server_fd);
}

TEST_CASE ("Test socket responds correctly") {
	std::string test_message = "test_message";
	std::string response = "test_response";
	std::string error;

	REQUIRE_FALSE(send_response(-1, response, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Bad file descriptor");

	int server_fd = create_server_socket();
	REQUIRE(server_fd >= 0);
	REQUIRE(bind_server_socket(server_fd, 8000, error));
	REQUIRE(listen_on_socket(server_fd, 10, error));

	sockaddr_in server_addr{};
	socklen_t addr_len = sizeof(server_addr);
	REQUIRE(getsockname(server_fd, reinterpret_cast<sockaddr*>(&server_addr), &addr_len) == 0);
	int outgoing_fd = socket(AF_INET, SOCK_STREAM, 0);
	REQUIRE(outgoing_fd >= 0);
	
	server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	REQUIRE(connect(outgoing_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == 0);

	int accepted_fd = accept_client(server_fd, error);
	REQUIRE(accepted_fd >= 0);
	const ssize_t written = write(outgoing_fd, test_message.data(), test_message.size());
	REQUIRE(written == static_cast<ssize_t>(test_message.size()));

	std::string received_message;
	REQUIRE(receive_message(accepted_fd, received_message, error));

	REQUIRE(send_response(accepted_fd, received_message, error));
	close(outgoing_fd);

	REQUIRE_FALSE(send_response(accepted_fd, received_message, error));
	REQUIRE_FALSE(error.empty());
	//REQUIRE(error == "Connection closed while sending");

	close(accepted_fd);
	close(server_fd);
}
