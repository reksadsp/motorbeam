#include <preset_handler.h>

rgb_t red    = { 255, 0, 0 };
rgb_t orange = { 255, 50, 0 };
rgb_t yellow = { 255, 255, 0 };
rgb_t green  = { 0, 255, 0 };
rgb_t cyan   = { 0, 255, 255 };
rgb_t blue   = { 0, 0, 255 };
rgb_t purple = { 100, 0, 255 };
rgb_t pink   = { 255, 0, 150 };

// Create a preset with initial colors
Preset preset1 = { { red, orange, yellow, green, cyan, blue, purple, pink }, "Preset 1" };

// Initialize preset banks
PresetHandler::PresetBank bank1 = { { preset1, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank2 = { { { 2, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank3 = { { { 3, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank4 = { { { 4, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank5 = { { { 5, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank6 = { { { 6, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank7 = { { { 7, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
PresetHandler::PresetBank bank8 = { { { 8, red }, { 2, orange }, { 3, yellow }, { 4, green }, { 5, cyan }, { 6, blue }, { 8, purple }, { 10, pink } } };
