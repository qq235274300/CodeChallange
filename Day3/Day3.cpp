
#include <iostream>
#include "dynamicBuffer.h"

int main()
{
	Chili::ringbuffer<int> rb(3);

	std::cout << "empty = " << rb.empty() << '\n';
	std::cout << "full  = " << rb.full() << '\n';
	std::cout << "size  = " << rb.size() << "\n\n";

	rb.push(10);
	rb.push(20);
	rb.push(30);

	std::cout << "After push 10,20,30\n";
	std::cout << "front  = " << rb.front() << '\n';   // 10
	std::cout << "latest = " << rb.latest() << '\n';  // 30
	std::cout << "size   = " << rb.size() << '\n';
	std::cout << "full   = " << rb.full() << "\n\n";
}

