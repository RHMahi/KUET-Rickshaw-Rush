// Web build: replaces SFML's own Config.hpp, which stops with an error on
// platforms it doesn't know. Everything is linked statically.
#pragma once

#define SFML_VERSION_MAJOR 3
#define SFML_VERSION_MINOR 0
#define SFML_VERSION_PATCH 2
#define SFML_VERSION_IS_RELEASE true

#define SFML_SYSTEM_LINUX   // closest match: only picks POSIX-style type names
#define SFML_STATIC

#define SFML_API_EXPORT
#define SFML_API_IMPORT
