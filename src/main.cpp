#include "GameApplication.h"
#include <exception>
#include <iostream>

int main()
{
    try {
        return runGame();
    } catch (const std::exception& error) {
        std::cerr << "Wrong Floor: " << error.what() << '\n';
        return 1;
    }
}
