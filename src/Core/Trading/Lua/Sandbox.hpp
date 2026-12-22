#ifndef SANDBOX_H
#define SANDBOX_H
#include <sol/sol.hpp>

namespace Core::Trading::Lua
{

class Sandbox
{
private:

    static constexpr int kMaxInstructionsPerCall = 1'000'000;
    static void instructionLimitHook(lua_State* L, lua_Debug*);

    explicit Sandbox() = default;

public:

    static void armLimit(sol::state& lua);

    static void openSandbox(sol::state& lua);

    template <typename T>
    static bool isRegistered(sol::state_view lua)
    {
        const std::string& metatable_name = sol::usertype_traits<T>::metatable();

        sol::object mt = lua.registry()[metatable_name];

        return mt.valid() && mt.get_type() == sol::type::table;
    }

    static void registerTypeBar(sol::state& lua);

    static void registerTypeIndicatorSeries(sol::state& lua);

};

}

#endif // SANDBOX_H
