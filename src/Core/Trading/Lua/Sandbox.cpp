#include "Sandbox.hpp"
#include "Tools/Logging.hpp"
#include "Trading/Common/StdTypesAdapters.hpp"
#include "Trading/Common/IndicatorSeries.hpp"
#include "Trading/Common/BarSeries.hpp"
#include "Trading/LuaIndicators/IndicatorModuleManager.hpp"
#include "Trading/LuaIndicators/IndicatorComponentManager.hpp"
#include "Trading/LuaIndicators/IndicatorParams.hpp"
#include "Trading/ScriptProvider.hpp"

using namespace Core::Trading::Lua;

void Sandbox::instructionLimitHook(lua_State *L, lua_Debug *)
{
    luaL_error(L, "instruction limit exceeded");
}

std::unique_ptr<sol::state> Sandbox::createState()
{
    auto lua = std::make_unique<sol::state>();
    registerTypeBar(*lua);
    registerTypeIndicatorSeries(*lua);
    registerTypeBarSeries(*lua);
    registerTypeIndicatorComponent(*lua);
    openSandbox(*lua);
    return lua;
}

sol::state &Sandbox::luaState(States st)
{
    static std::mutex mutex;
    static std::unordered_map<States, std::unique_ptr<sol::state>> states;

    const std::lock_guard lock(mutex);

    auto& lua = states[st];
    if (!lua)
        lua = createState();
    return *lua;
}

sol::environment Sandbox::makeEnvironment(sol::state &lua)
{
    sol::environment env(lua, sol::create);
    env["_G"] = env;

    // Безопасные базовые функции + функции песочницы
    for (const char* name : {
        "assert", "error", "ipairs", "next", "pairs", "pcall",
        "select", "tonumber", "tostring", "type", "xpcall", "_VERSION",
        "print", "info", "warn", "crit", "indicator"
    })
    {
        env[name] = lua[name];
    }

    // Изолированные копии стандартных библиотек (чтобы один индикатор не испортил их другому)
    for (const char* name : {"math", "string", "table"})
    {
        sol::table copy = lua.create_table();
        sol::table source = lua[name];
        for (const auto& [key, value] : source)
            copy[key] = value;
        env[name] = copy;
    }

    return env;
}

void Sandbox::armLimit(lua_State* L)
{
    lua_sethook(L, instructionLimitHook, LUA_MASKCOUNT, kMaxInstructionsPerCall);
}

void Sandbox::openSandbox(sol::state &lua)
{
    using Core::Trading::IndicatorModuleManager;
    using Core::Trading::IndicatorComponentManager;

    lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string, sol::lib::table);

    for (const char* name : {"dofile", "loadfile", "load", "loadstring"})
        lua[name] = sol::lua_nil;

    lua["info"] = [](const std::string& s) { tradingInfo().noquote() << QString::fromStdString(s); };
    lua["warn"] = [](const std::string& s) { tradingWarn().noquote() << QString::fromStdString(s); };
    lua["crit"] = [](const std::string& s) { tradingCrit().noquote() << QString::fromStdString(s); };

    lua["print"] = lua["info"];

    lua["indicator"] = [](const std::string& name, sol::optional<sol::table> params)
    {
        const std::string path = ScriptProvider::indicatorsPath().toStdString() + name;
        auto module = IndicatorModuleManager::instance().ensureLoaded(path);
        if (!module)
        {
            throw std::runtime_error(std::format("Faild to load module '{}'", module.error()));
        }

        const IndicatorParams overrides = params ? toParams(*params) : IndicatorParams{};
        auto comp = IndicatorComponentManager::instance().createInPool((*module), overrides);
        if (!comp)
        {
            throw std::runtime_error(std::format("Faild to create child indicator component '{}'", comp.error()));
        }

        return *comp;
    };

}

void Sandbox::registerTypeBar(sol::state& lua)
{
    lua.new_usertype<Bar>("Bar",
        "open",   &Bar::open,
        "high",   &Bar::high,
        "low",    &Bar::low,
        "close",  &Bar::close,
        "volume", &Bar::volume,
        "time",   &Bar::time
    );
}

void Sandbox::registerTypeIndicatorSeries(sol::state &lua)
{
    using Core::Trading::IndicatorSeries;

    lua.new_usertype<IndicatorSeries>("IndicatorSeries", sol::no_constructor,
        "outputs", &IndicatorSeries::outputs,
        "size",  [](const IndicatorSeries& s, sol::optional<int> output) {
            return s.size(output.value_or(0));
        },
        "get",   [](const IndicatorSeries& s, sol::optional<int> output, sol::optional<int> shift) {
            return s.get(output.value_or(0), shift.value_or(0));
        },
        "valid", [](const IndicatorSeries& s, sol::optional<int> output, sol::optional<int> shift) {
            return s.valid(output.value_or(0), shift.value_or(0));
        }
    );
}

void Sandbox::registerTypeBarSeries(sol::state &lua)
{
    using Core::Trading::BarSeries;

    lua.new_usertype<BarSeries>("BarSeries", sol::no_constructor,
        "size",  &BarSeries::size,
        "close", &BarSeries::close,
        "all",   &BarSeries::all
    );
}

void Sandbox::registerTypeIndicatorComponent(sol::state &lua)
{
    lua.new_usertype<IndicatorComponent>("IndicatorComponent", sol::no_constructor,
        "value", [](IndicatorComponent& c, sol::optional<int> output, sol::optional<int> shift) -> sol::optional<double>
        {
            const double v = c.series().get(output.value_or(0), shift.value_or(0));
            if (std::isnan(v))
                return sol::nullopt;
            return v;
        },
        "series", [](IndicatorComponent& c) { return &c.series(); }
    );
}