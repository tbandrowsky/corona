
#include <iostream>
#include "isa.hpp"

int main(int argc, char* argv[])
{
    std::cout << "Hello, World!" << std::endl; 
    isa::addition_calculator test_calculator(4);

    test_calculator.run("123", "456");

    return 0;
}


