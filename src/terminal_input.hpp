#ifndef GARDEN_TERMINAL_INPUT_HPP
#define GARDEN_TERMINAL_INPUT_HPP

#include <string>
#include <vector>

class TerminalInput {
public:
    std::vector<std::string> pollLines();
private:
    std::string pending;
    bool ended = false;
};
#endif
