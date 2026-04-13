#pragma once

#include "lua/lua.hpp"
#include "LuaBridge/LuaBridge.h"

class ComponentDB
{
public:
    static void EstablishInheritance(luabridge::LuaRef& instance_table,
        luabridge::LuaRef& parent_table) {

        luabridge::LuaRef new_metatable = luabridge::newTable(instance_table.state());
        new_metatable["__index"] = parent_table;

        instance_table.push(instance_table.state());
        new_metatable.push(instance_table.state());
        lua_setmetatable(instance_table.state(), -2);
        lua_pop(instance_table.state(), 1);
    }

    static void CppLog(const std::string& msg)
    {
        std::cout << msg << std::endl;
    }

    static void CppLogError(const std::string& msg)
    {
        std::cerr << msg << std::endl;
    }
};