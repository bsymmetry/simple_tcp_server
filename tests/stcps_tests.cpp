#define CATCH_CONFIG_MAIN

#include <catch2/catch.hpp>
#include "server.h"
#include <unistd.h>

TEST_CASE ("Test Correct # and type of Args") {
	std::string error;
	ServerConfig config{};

	char* argv[] = {nullptr};
	CHECK(parse_config(0, argv, config, error) == false);
	CHECK(error == "Usage: must include port # and optional backlog length");

	char backlog[] = "100";
	char* argv1[] = {backlog};
	CHECK(parse_config(1, argv1, config, error) == true);

	char port[] = "42";
	char* argv2[] = {backlog, port};
	CHECK(parse_config(2, argv2, config, error) == true);

	char bad_backlog[] = "-100";
	char* argv3[] = {bad_backlog, port};
	CHECK(parse_config(2, argv3, config, error) == false);
	CHECK(error == "backlog must be positive");

	char bad_port[] = "-2";
	char* argv4[] = {backlog, bad_port};
	CHECK(parse_config(2, argv4, config, error) == false);
	CHECK(error == "port must be between 0 and 65535");
}

TEST_CASE ("Test socket was initialized correctly") {
	CHECK(create_server_socket() == 0);
}

TEST_CASE ("Test socket was bound correctly") {
	std::string error;

	REQUIRE_FALSE(bind_server_socket(-1, 8080, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "EBADF");
	
	int fd = create_server_socket();
	CHECK(bind_server_socket(fd, 8080, error));

	close(fd);
}

TEST_CASE ("Test socket is listening") {
	std::string error;

	REQUIRE_FALSE(listen_on_socket(-1, 100, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "EBADF");

	int fd = create_server_socket();
	bind_server_socket(fd, 8080, error);
	CHECK(listen_on_socket(fd, 100, error));
	close(fd);
}

TEST_CASE ("Test socket accepted client") {
	std::string error;
	
	REQUIRE_FALSE(accept_client(-1, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "EBADF");

	int fd = create_server_socket();
	bind_server_socket(fd, 8080, error);
	int client_fd = accept_client(fd, error);
	REQUIRE(client_fd != -1);
	REQUIRE(error.empty());
	
	close(client_fd);
	close(fd);
}

TEST_CASE ("Test socket received message") {
	std::string message = "test_message";
	std::string error;

	REQUIRE_FALSE(receive_message(-1, message, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "EBADF");

	int fd = create_server_socket();
	bind_server_socket(fd, 8080, error);
	int client_fd = accept_client(fd, error);
	REQUIRE(receive_message(client_fd, message, error));

	close(client_fd);
	close(fd);
}

TEST_CASE ("Test socket responds correctly") {
	std::string response = "test_response";
	std::string error;

	REQUIRE_FALSE(send_response(-1, response, error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "EBADF");

	int fd = create_server_socket();
	bind_server_socket(fd, 8080, error);
	int client_fd = accept_client(fd, error);
	REQUIRE_FALSE(send_response(client_fd, "", error));
	REQUIRE_FALSE(error.empty());
	REQUIRE(error == "Connection closed while sending");

	REQUIRE(send_response(client_fd, response, error));

	close(client_fd);
	close(fd);
}
