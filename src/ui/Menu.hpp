#pragma once

namespace verdant::menu {

bool isOpen();
void setOpen(bool open);
void toggle();

int menuKey();
void setMenuKey(int key);
bool isWaitingForKey();

void applyTheme();
void draw();

} // namespace verdant::menu

#include <functional>

class PlayLayer;

namespace verdant::labels {

void draw();

// Adds an extra line provider to the labels overlay. It is called inside the
// overlay window, after the built-in labels, while a level is open.
void addExtra(std::function<void(PlayLayer*)> drawer);

} // namespace verdant::labels
