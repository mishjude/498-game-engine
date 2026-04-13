#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include "lua/lua.hpp"

struct Modded_Actor;

class TemplateDB {
public:
    TemplateDB(const std::string& template_dir);
    void LoadTemplates();
    std::shared_ptr<Modded_Actor> GetTemplate(const std::string& name) const;
    void SetLuaState(lua_State* state);

private:
    std::string template_dir;
    std::unordered_map<std::string, std::shared_ptr<Modded_Actor>> templates;
    lua_State* L = nullptr;
    
};
#pragma once
