#include "lua_bindings.h"

#include "api_def.h"

extern "C" {
#include "lauxlib.h"
#include "lua.h"
}

void RegisterAll(lua_State* L) {
  const auto& modules = api_def::Registry::GetInstance().GetModules();
  for (const auto& module : modules) {
    lua_newtable(L);
    for (const auto& func : module.functions) {
      lua_pushcfunction(L, func.function);
      lua_setfield(L, -2, func.name.c_str());
    }
    lua_setglobal(L, module.name.c_str());
  }
}
