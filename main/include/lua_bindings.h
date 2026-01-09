#ifndef MAIN_INCLUDE_LUA_BINDINGS_H_
#define MAIN_INCLUDE_LUA_BINDINGS_H_

struct lua_State;

void RegisterApiModules();
void RegisterAll(lua_State* L);

#endif