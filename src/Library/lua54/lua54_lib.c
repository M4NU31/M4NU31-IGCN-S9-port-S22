/* Lua 5.4.8 core + standard libraries in one translation unit (no interpreter), compiled as C inside GameServer.
   The S22 GameServer embeds Lua 5.4.8; the LuaAPI plugin scripts use 5.3+ syntax (integer division, bitwise operators). */
#define MAKE_LIB
#include "onelua.c"
