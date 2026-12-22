#pragma once
// Используем штатные заголовки SQLite и проверяем зависимости при сборке.
// MSVC: WinSQLite из Windows SDK (Windows 10/11, системная winsqlite3.dll).
// Linux, macOS и другие toolchain: SQLite3 из установленного пакета.
#ifdef REST_USE_WINSQLITE
#include <winsqlite/winsqlite3.h>
#else
#include <sqlite3.h>
#endif

inline bool load_sqlite_dll() { return true; }
