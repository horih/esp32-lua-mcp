#ifndef MAIN_INCLUDE_LUA_EXECUTOR_H_
#define MAIN_INCLUDE_LUA_EXECUTOR_H_

#include <memory>
#include <string>

struct lua_State;

namespace lua_executor {

class LuaExecutor {
 public:
  LuaExecutor();
  ~LuaExecutor();

  LuaExecutor(const LuaExecutor&) = delete;
  LuaExecutor& operator=(const LuaExecutor&) = delete;
  LuaExecutor(LuaExecutor&&) = default;
  LuaExecutor& operator=(LuaExecutor&&) = default;

  bool ExecuteScript(const std::string& script);

 private:
  struct LuaStateDeleter {
    void operator()(lua_State* L) const;
  };
  std::unique_ptr<lua_State, LuaStateDeleter> lua_state_;
};

}  // namespace lua_executor

#endif
