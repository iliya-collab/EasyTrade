#ifndef SANDBOX_H
#define SANDBOX_H

#include <sol/sol.hpp>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace Core::Trading::Lua
{

class Sandbox
{
public:

    enum States
    {
        IndicatorState,
        StrategyState
    };

private:

    static constexpr int kMaxInstructionsPerCall = 1'000'000;
    static void instructionLimitHook(lua_State* L, lua_Debug*);

    explicit Sandbox() = default;

public:

    // новое независимое состояние: библиотеки и типы уже зарегистрированы
    static std::unique_ptr<sol::state> createState();
    static sol::state& luaState(States st);
    static sol::environment makeEnvironment(sol::state& lua);
    static void armLimit(lua_State* L);
    static void openSandbox(sol::state& lua);

    static void registerTypeBar(sol::state& lua);
    static void registerTypeIndicatorSeries(sol::state& lua);
    static void registerTypeBarSeries(sol::state& lua);
    static void registerTypeIndicatorComponent(sol::state& lua);

    template <typename... Args>
    static sol::protected_function_result call(const sol::protected_function& f, Args&&... args)
    {
        armLimit(f.lua_state());
        return f(std::forward<Args>(args)...);
    }

    static sol::protected_function_result runFile(sol::state& lua, const std::string& path, const sol::environment& env)
    {
        armLimit(lua.lua_state());
        return lua.safe_script_file(path, env, sol::script_pass_on_error);
    }

};

}

#endif // SANDBOX_H
