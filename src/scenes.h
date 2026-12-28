#pragma once
#include <string>
namespace bk {
// A level is named by its scene number (src/levels.h). Any thread.
void start_level(const std::string& id);  // where New Game begins; "": at the beginning
void play_level(const std::string& id);   // go there now, if a game is running
}
