
#include <iostream>
#include "ChiliScope_guard.h"


int main()
{
	auto g = make_scope_exit([&] {std::cout << "hahah"; });
	auto s = make_scope_success([&] {std::cout << "hahah"; });
	auto f = make_scope_fail([&] {std::cout << "hahah"; });
}

