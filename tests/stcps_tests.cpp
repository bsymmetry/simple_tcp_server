#include <catch2/catch_test_macros.hpp>
#include "server.h"
#include <iostream>
#include <sstream>

TEST_CASE ("Test Correct # of Args") {
	SECTION("Exit Code") {
		CHECK(main() == -1);
		CHECK(main(42 == 0);
	}

	SECTION("Output Message on Error") {
		std::ostringstream output;
		auto* original = std::cout.rdbuf(output.rdbuf());

		main();

		std::cout.rdbuf(original); // restore cout
		CHECK(output.str() == "Usage: must include port # and optional backlog length");

		//output.str(""); // clear captured text
		//output.clear(); // clear stream state flags, if any

	}	

	SECTION("Error Message") {
		std::ostringstream output;
		auto* original = std::cerr.rdbuf(output.rdbuf()):
		
		main();

		std::cerr.rdbuf(original); // restore cerr
		CHECK(output.str() == "Incorrect number of arguments were provided");
	}
}

TEST_CASE ("Test Port # is Valid") {
	SECTION("Exit Codes") {
		CHECK(main(-1, 100) == -1);
		CHECK(main(8080, 100) == 0);
	}

	SECTION("Output Message When Error") {
		std::ostringstream output;
		auto* original = std::cout.rdbuf(output.rdbuf());

		main(-1, 100);

		std::cout.rdbuf(original); // restore cout
		CHECK(output.str() == "port must be between 0 and 65535");
	}

	SECTION("Error Message") {
		std::ostringstream output;
		auto* original = std::cerr.rdbuf(output.rdbuf()):

		main(-1, 100);

		std::cerr.rdbuf(original); // restore cerr
		CHECK(output.str() == "");
	}
}

TEST_CASE ("Test socket was initialized correctly") {

}

TEST_CASE ("Test socket was bound correctly") {

}

TEST_CASE ("Test socket is listening") {

}

TEST_CASE ("Test socket accepted client") {

}

TEST_CASE ("Test socket received message") {

}

TEST_CASE ("Test socket parsed message correctly") {

}

TEST_CASE ("Test socket creates response correctly") {

}

TEST_CASE ("Test socket responses correctly") {

}
