#ifndef INDICATORPARAMS_HPP
#define INDICATORPARAMS_HPP

#include <string>
#include <map>
#include <variant>
#include <QVariantList>
#include <sol/sol.hpp>

namespace Core::Trading
{

using ParamValue = std::variant<int, double, bool, std::string>;
using IndicatorParams = std::map<std::string, ParamValue>;

inline std::optional<ParamValue> toParamValue(const QVariant& v)
{
    if (!v.isValid() || v.isNull())
        return std::nullopt;

    switch (v.typeId())
    {
    case QMetaType::Bool:
        return v.toBool();
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::Short:
    case QMetaType::UShort:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return v.toInt();
    case QMetaType::Double:
    case QMetaType::Float:
        return v.toDouble();
    case QMetaType::QString:
        return v.toString().toStdString();
    default:
        break;
    }

    if (v.canConvert<QString>())
        return v.toString().toStdString();

    return std::nullopt;
}

inline IndicatorParams fromKeyValueObjects(const QVariantList& list)
{
    IndicatorParams result;

    for (const QVariant& item : list)
    {
        if (item.typeId() != QMetaType::QVariantMap)
            continue;

        const QVariantMap obj = item.toMap();
        const QString key = obj.value(QStringLiteral("key")).toString();

        if (key.isEmpty())
            continue;

        if (auto val = toParamValue(obj.value(QStringLiteral("value"))))
            result.insert_or_assign(key.toStdString(), std::move(*val));

    }
    return result;
}

inline IndicatorParams toParams(const sol::table& table)
{
    IndicatorParams params;

    for (const auto& [k, v] : table)
    {
        if (k.get_type() != sol::type::string)
            continue;

        const auto key = k.as<std::string>();

        switch (v.get_type())
        {
        case sol::type::boolean:
            params[key] = v.as<bool>();
            break;
        case sol::type::string:
            params[key] = v.as<std::string>();
            break;
        case sol::type::number:
        {
            const double d = v.as<double>();
            if (d == std::floor(d))
                params[key] = static_cast<int>(d);
            else
                params[key] = d;
            break;
        }
        default:
            break;   // таблицы и функции не поддерживаются
        }
    }

    return params;
}

}

#endif // INDICATORPARAMS_HPP
