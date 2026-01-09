#ifndef MAIN_INCLUDE_API_DEF_H_
#define MAIN_INCLUDE_API_DEF_H_

#include <string>
#include <vector>

extern "C" {
#include "lua.h"
}

namespace api_def {

struct Parameter {
  std::string name;
  std::string type;
  std::string description;
};

struct Function {
  std::string name;
  std::string description;
  std::vector<Parameter> parameters;
  std::string returns;
  lua_CFunction function;
};

struct Module {
  std::string name;
  std::vector<Function> functions;
};

class Registry {
 public:
  static Registry& GetInstance() {
    static Registry instance;
    return instance;
  }

  void AddModule(const Module& module) { modules_.push_back(module); }

  const std::vector<Module>& GetModules() const { return modules_; }

 private:
  Registry() = default;
  std::vector<Module> modules_;
};

}  // namespace api_def

#endif
