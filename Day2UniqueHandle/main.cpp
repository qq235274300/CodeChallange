#include <iostream>
#include "Chili_UniqueHandle.h"

struct IntHandleCloser
{
    void operator()(int h) const noexcept
    {
        std::cout << "[close] handle = " << h << std::endl;
    }
};

using MyHandle = Chili::unique_handle<int, -1, IntHandleCloser>;

int main()
{
    std::cout << "==== test 1: basic construct ====" << std::endl;
    MyHandle h1(42);

    if (h1.valid())
    {
        std::cout << "h1 is valid, value = " << h1.get() << std::endl;
    }

    std::cout << "\n==== test 2: move construct ====" << std::endl;
    MyHandle h2(std::move(h1));

    std::cout << "h1 valid? " << h1.valid() << std::endl;
    std::cout << "h2 valid? " << h2.valid() << std::endl;
    std::cout << "h2 value = " << h2.get() << std::endl;

    std::cout << "\n==== test 3: release ====" << std::endl;
    int raw = h2.release();
    std::cout << "released raw = " << raw << std::endl;
    std::cout << "h2 valid after release? " << h2.valid() << std::endl;

    std::cout << "\n==== test 4: reset ====" << std::endl;
    h2.reset(100);
    std::cout << "h2 value after reset = " << h2.get() << std::endl;
}