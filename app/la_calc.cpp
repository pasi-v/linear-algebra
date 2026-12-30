#include "evaluator.hpp"
#include "script.hpp"
#include "value.hpp"

#include <cstdio>
#include <iostream>
#include <string>
#include <unordered_map>

#include <unistd.h>

// la_calc              prompt, or a script on stdin if it is not a terminal
// la_calc <script>     run a script file
// Exit status: 0 on success, 1 if a script failed, 2 on wrong usage.
int main(int argc, char *argv[]) {
    std::unordered_map<std::string, Value> symbols;

    if (argc > 2) {
        std::cerr << "usage: la_calc [script]\n";
        return 2;
    }
    if (argc == 2) {
        return run_script_file(argv[1], symbols, std::cout, std::cerr) ? 0 : 1;
    }
    if (!isatty(fileno(stdin))) {
        return run_script(std::cin, "<stdin>", symbols, std::cout, std::cerr)
                   ? 0
                   : 1;
    }

    for (std::string line;;) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) {
            break;
        }
        if (!execute_line(line, symbols, std::cout, std::cerr)) {
            break;
        }
    }

    return 0;
}
