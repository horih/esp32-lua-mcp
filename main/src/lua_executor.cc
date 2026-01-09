#include "lua_executor.h"

#include <stdexcept>

#include "esp_log.h"
#include "lua_bindings.h"

extern "C" {
#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"
}

namespace {
const char kTag[] = "LUA_EXECUTOR";
}

namespace lua_executor {

void LuaExecutor::LuaStateDeleter::operator()(lua_State* L) const {
  lua_close(L);
}

LuaExecutor::LuaExecutor() : lua_state_(luaL_newstate()) {
  if (!lua_state_) {
    ESP_LOGE(kTag, "Failed to create Lua state.");
  }
  luaL_openlibs(lua_state_.get());
  RegisterApiModules();
  RegisterAll(lua_state_.get());
  ESP_LOGI(kTag, "LuaExecutor initialized and bindings registered.");
}

LuaExecutor::~LuaExecutor() { ESP_LOGI(kTag, "LuaExecutor destroyed."); }

bool LuaExecutor::ExecuteScript(const std::string& script) {
  ESP_LOGI(kTag, "Executing Lua script:\n%s", script.c_str());

  if (luaL_loadstring(lua_state_.get(), script.c_str()) != LUA_OK) {
    ESP_LOGE(kTag, "Error loading Lua script: %s",
             lua_tostring(lua_state_.get(), -1));
    lua_pop(lua_state_.get(), 1);
    return false;
  }

  if (lua_pcall(lua_state_.get(), 0, LUA_MULTRET, 0) != LUA_OK) {
    ESP_LOGE(kTag, "Error executing Lua script: %s",
             lua_tostring(lua_state_.get(), -1));
    lua_pop(lua_state_.get(), 1);
    return false;
  }

  ESP_LOGI(kTag, "Lua script executed successfully.");
  return true;
}

}  // namespace lua_executor