#include "my_lib/ConsoleSession.h"

#include <iostream>

int main() {
	std_plus::ConsoleSession session;
	session.run(std::cin, std::cout);
	return 0;
}
