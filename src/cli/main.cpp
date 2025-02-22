#include <iostream>
#include <string>
#include <vector>

#include "firnline/cli.hpp"

int main(int argc, char** argv) {
    std::vector<std::string> words(argv + 1, argv + argc);
    return firn::cli::run(words, std::cin, std::cout, std::cerr);
}
