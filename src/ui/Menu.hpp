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

namespace verdant::labels {

void draw();

} // namespace verdant::labels
