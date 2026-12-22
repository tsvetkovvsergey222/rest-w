#pragma once
// SQLite входит в Windows SDK; на Linux/macOS используется системная SQLite.
// Единый API sqlite3_* для всех платформ.
#ifdef _WIN32
#include <winsqlite3.h>
#else
#include <sqlite3.h>
#endif

inline bool load_sqlite_dll() { return true; }
