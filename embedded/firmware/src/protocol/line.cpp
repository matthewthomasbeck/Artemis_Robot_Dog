#include "protocol/line.hpp"

namespace protocol {

Command parse_command(const char*) { return Command::Unknown; }

void format_status(const DevStatus*, int, char*, size_t) {}

}  // namespace protocol
