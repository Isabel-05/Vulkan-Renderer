#pragma once

enum class Key {
    Unknown,
    Shift,
    Tab,
    Grab,   // G
    Undo,   // Z
    Redo    // Y
};

inline Key ScancodeToKey(int scancode)
{
#ifdef __APPLE__
    if (scancode == 5)  return Key::Grab;
    if (scancode == 48) return Key::Tab;
#else
    if (scancode == 34) return Key::Grab;
    if (scancode == 15) return Key::Tab;
#endif
    if (scancode == 42) return Key::Shift;
    if (scancode == 21) return Key::Undo;
    if (scancode == 44) return Key::Redo;
    return Key::Unknown;
}