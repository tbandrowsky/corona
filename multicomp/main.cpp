
#include <iostream>
#include "isa.hpp"

int main(int argc, char* argv[])
{
    std::cout << "Hello, World!" << std::endl; 
    isa::addition_calculator test_calculator(7);

    test_calculator.trace = true;
    test_calculator.run(33, 97);

    test_calculator.trace = false;

    for (int i = 0; i < 75; i++)
    {
        int x = 75 - i;
        test_calculator.run(i, x);
    }

    return 0;
}


