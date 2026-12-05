#pragma once
#include <stdint.h>

// Serial commands for bench work. Type H for the list.
namespace console {
void update(uint32_t nowMs);          // call every loop pass
void help();                          // prints the command list
}
