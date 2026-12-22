#ifndef PARSER_HPP
#define PARSER_HPP
#include <sol/sol.hpp>
#include <cmath>
#include <concepts>
#include <expected>
#include <format>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace Core::Trading::Lua
{

template<typename T>
using Result = std::expected<T, std::string>;

template<typename T>
concept Number = std::is_arithmetic_v<T> && !std::same_as<T, bool>;

template<typename T>
concept Scalar = Number<T> || std::same_as<T, bool> || std::same_as<T, std::string>;

inline constexpr std::size_t kDefaultMaxEntries = 64;

// ---- Вспомогательное ------------------------------------------------------------------

inline const char* typeName(sol::type t)
{
    switch (t)
    {
    case sol::type::none:
    case sol::type::lua_nil:       return "nil";
    case sol::type::boolean:       return "boolean";
    case sol::type::number:        return "number";
    case sol::type::string:        return "string";
    case sol::type::table:         return "table";
    case sol::type::function:      return "function";
    case sol::type::userdata:
    case sol::type::lightuserdata: return "userdata";
    default:                       return "unknown";
    }
}

inline bool isNil(const sol::object& o)
{
    return !o.valid() || o.get_type() == sol::type::lua_nil || o.get_type() == sol::type::none;
}

inline bool has(const sol::table& t, const char* key)
{
    return !isNil(t[key]);
}

// ---- Скаляры --------------------------------------------------------------------------

// Lua-значение -> C++ тип. Строгая проверка типа: число не превращается в строку и наоборот.
// Для чисел: только конечные, для целых ещё и целые в пределах типа.
template<Scalar T>
Result<T> convert(const sol::object& o, std::string_view name)
{
    constexpr sol::type want = std::same_as<T, bool>        ? sol::type::boolean
                               : std::same_as<T, std::string> ? sol::type::string
                                                              : sol::type::number;
    if (o.get_type() != want)
        return std::unexpected(std::format("{}: expected {}, got {}",
                                           name, typeName(want), typeName(o.get_type())));

    if constexpr (Number<T>)
    {
        const double num = o.as<double>();
        if (!std::isfinite(num))
            return std::unexpected(std::format("{}: must be a finite number", name));

        if constexpr (std::is_integral_v<T>)
        {
            if (num != std::floor(num))
                return std::unexpected(std::format("{}: must be an integer", name));
            if (num < static_cast<double>(std::numeric_limits<T>::lowest())
                || num > static_cast<double>(std::numeric_limits<T>::max()))
                return std::unexpected(std::format("{}: value is out of range", name));
        }
    }
    return o.as<T>();
}

// Нет поля -> nullopt; неверный тип -> ошибка
template<Scalar T>
Result<std::optional<T>> readOptional(const sol::table& t, const char* key)
{
    sol::object o = t[key];
    if (isNil(o))
        return std::nullopt;

    auto v = convert<T>(o, key);
    if (!v)
        return std::unexpected(v.error());

    return std::optional<T>{ std::move(*v) };
}

// Нет поля -> ошибка. Пустую строку и диапазоны проверяет вызывающий код
template<Scalar T>
Result<T> readRequired(const sol::table& t, const char* key)
{
    sol::object o = t[key];
    if (isNil(o))
        return std::unexpected(std::format("{}: is required", key));

    return convert<T>(o, key);
}

// ---- Таблицы и массивы ----------------------------------------------------------------

inline Result<std::optional<sol::table>>
readTable(const sol::table& t, const char* key)
{
    sol::object o = t[key];
    if (isNil(o))
        return std::nullopt;

    if (o.get_type() != sol::type::table)
        return std::unexpected(std::format("{}: expected table, got {}", key, typeName(o.get_type())));

    return std::optional<sol::table>{ o.as<sol::table>() };
}

inline Result<sol::table>
requireTable(const sol::table& t, const char* key)
{
    auto r = readTable(t, key);
    if (!r)
        return std::unexpected(r.error());
    if (!*r)
        return std::unexpected(std::format("{}: is required", key));
    return **r;
}

// Элементы массива как есть. Нет поля -> пустой вектор.
// Массив должен быть без дыр и без именованных ключей
inline Result<std::vector<sol::object>>
readItems(const sol::table& t, const char* key, std::size_t maxSize = kDefaultMaxEntries)
{
    std::vector<sol::object> out;

    sol::object o = t[key];
    if (isNil(o))
        return out;

    if (o.get_type() != sol::type::table)
        return std::unexpected(std::format("{}: expected array, got {}", key, typeName(o.get_type())));

    sol::table arr = o.as<sol::table>();
    const std::size_t n = arr.size();

    std::size_t count = 0;
    for (const auto& kvp : arr)
    {
        (void)kvp;
        ++count;
    }
    if (count != n)
        return std::unexpected(std::format("{}: must be an array without gaps or named keys", key));
    if (n > maxSize)
        return std::unexpected(std::format("{}: at most {} entries", key, maxSize));

    out.reserve(n);
    for (std::size_t i = 1; i <= n; ++i)
        out.push_back(arr.get<sol::object>(static_cast<int>(i)));
    return out;
}

// Массив скаляров
template<Scalar T>
Result<std::vector<T>>
readArray(const sol::table& t, const char* key, std::size_t maxSize = kDefaultMaxEntries)
{
    auto items = readItems(t, key, maxSize);
    if (!items)
        return std::unexpected(items.error());

    std::vector<T> out;
    out.reserve(items->size());
    for (std::size_t i = 0; i < items->size(); ++i)
    {
        auto v = convert<T>((*items)[i], std::format("{}[{}]", key, i + 1));
        if (!v)
            return std::unexpected(v.error());
        out.push_back(std::move(*v));
    }
    return out;
}

// Массив таблиц
inline Result<std::vector<sol::table>>
readTables(const sol::table& t, const char* key, std::size_t maxSize = kDefaultMaxEntries)
{
    auto items = readItems(t, key, maxSize);
    if (!items)
        return std::unexpected(items.error());

    std::vector<sol::table> out;
    out.reserve(items->size());
    for (std::size_t i = 0; i < items->size(); ++i)
    {
        const sol::object& o = (*items)[i];
        if (o.get_type() != sol::type::table)
            return std::unexpected(std::format("{}[{}]: expected table, got {}",
                                               key, i + 1, typeName(o.get_type())));
        out.push_back(o.as<sol::table>());
    }
    return out;
}

// ---- Функции и скрипты ----------------------------------------------------------------

// Обязательная функция
inline Result<sol::protected_function>
requireFunction(const sol::table& t, const char* key)
{
    sol::object o = t[key];
    if (o.get_type() != sol::type::function)
        return std::unexpected(std::format("missing or invalid '{}' function", key));
    return o.as<sol::protected_function>();
}

// Необязательная функция: нет поля -> nullopt; поле другого типа -> ошибка
inline Result<std::optional<sol::protected_function>>
readFunction(const sol::table& t, const char* key)
{
    sol::object o = t[key];
    if (isNil(o))
        return std::nullopt;

    if (o.get_type() != sol::type::function)
        return std::unexpected(std::format("{}: expected function, got {}", key, typeName(o.get_type())));

    return std::optional<sol::protected_function>{ o.as<sol::protected_function>() };
}

// Вызов с перехватом ошибки Lua; возвращает первое возвращаемое значение
template<typename... Args>
Result<sol::object> call(const sol::protected_function& f, Args&&... args)
{
    sol::protected_function_result r = f(std::forward<Args>(args)...);
    if (!r.valid())
    {
        sol::error e = r;
        return std::unexpected(std::string(e.what()));
    }
    return r.get<sol::object>();
}

// Вызов + приведение результата к типу (ready() -> bool, value() -> double)
template<Scalar T, typename... Args>
Result<T> callAs(const sol::protected_function& f, std::string_view name, Args&&... args)
{
    auto r = call(f, std::forward<Args>(args)...);
    if (!r)
        return std::unexpected(std::format("{}: {}", name, r.error()));
    return convert<T>(*r, name);
}

// Выполнить файл: он должен вернуть таблицу
inline Result<sol::table> loadTable(sol::state& lua, const std::string& path)
{
    sol::protected_function_result r = lua.safe_script_file(path, sol::script_pass_on_error);
    if (!r.valid())
    {
        sol::error e = r;
        return std::unexpected(std::format("'{}': {}", path, e.what()));
    }
    if (r.get_type() != sol::type::table)
        return std::unexpected(std::format("'{}': script must return a table", path));
    return r.get<sol::table>();
}

} // namespace Core::Trading::LuaParse

#endif // LUAPARSE_HPP