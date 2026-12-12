#include "terminal_input.hpp"

#ifdef _WIN32
#include <conio.h>
#include <iostream>
#else
#include <cerrno>
#include <poll.h>
#include <unistd.h>
#endif


// found online
std::vector<std::string> TerminalInput::pollLines() {
    std::vector<std::string> lines;
    if (ended) return lines;
    for (int chunk = 0; chunk < 8; ++chunk) {
        pollfd input{STDIN_FILENO, POLLIN, 0};
        if (::poll(&input, 1, 0) <= 0) break;
        if (input.revents & POLLNVAL) { ended = true; break; }
        if (!(input.revents & (POLLIN | POLLHUP | POLLERR))) break;
        char buffer[1024];
        const ssize_t count = ::read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count > 0) pending.append(buffer, std::size_t(count));
        else if (count == 0) { ended = true; break; }
        else if (errno != EINTR && errno != EAGAIN) { ended = true; break; }
        else break;
    }
    std::size_t newline;
    while ((newline = pending.find('\n')) != std::string::npos) {
        std::string line = pending.substr(0, newline);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
        pending.erase(0, newline + 1);
    }
    if (ended && !pending.empty()) {
        lines.push_back(std::move(pending));
        pending.clear();
    }
    return lines;
}
