#ifndef INDICATORINFO_HPP
#define INDICATORINFO_HPP
#include "RegistrationToolsTypes.hpp"
#include "Trading/Common/IndicatorMetadata.hpp"
#include "Trading/Common/IndicatorDisplay.hpp"

namespace Core::Tools::Types
{

// Объединяет информацию из meta и display таблиц для работы из UI
struct IndicatorInfo
{
    Q_GADGET
    QML_VALUE_TYPE(tIndicatorInfo)

    Q_PROPERTY(QString path READ getPath)
    Q_PROPERTY(QString name READ name)
    Q_PROPERTY(QString description READ description)

    Q_PROPERTY(QVariantMap meta READ metaMap)
    Q_PROPERTY(QVariantMap display READ displayMap)

public:

    QString path;
    Core::Trading::IndicatorMetadata meta;
    Core::Trading::IndicatorDisplay display;

    QString getPath() const
    {
        return path;
    }

    QString name() const
    {
        return QString::fromStdString(meta.name);
    }

    QString description() const
    {
        return QString::fromStdString(meta.description);
    }

    QVariantMap metaMap() const
    {
        return {
            {"name", name()},
            {"description", description()},
            {"tf", QString::fromStdString(meta.tf)},
            {"instrument", QString::fromStdString(meta.instrument)},
            {"target", latin1(Core::Trading::indicatorTargetToString(meta.target))},
            {"apiVersion", meta.apiVersion},
            {"period", meta.period},
            {"outputs", meta.outputs}
        };
    }

    QVariantMap displayMap() const
    {
        QVariantList levels;
        for (double level : display.levels)
            levels.append(level);

        QVariantList bands;
        for (const auto &band : display.bands)
        {
            bands.append(QVariantMap{
                {"from", band.range.from},
                {"to", band.range.to},
                {"color", colorName(band.color)}
            });
        }

        QVariantList lines;
        for (const auto &line : display.lines)
        {
            lines.append(QVariantMap{
                {"name", QString::fromStdString(line.name)},
                {"color", colorName(line.color)},
                {"colorNeg", colorName(line.colorNeg)},
                {"width", line.width},
                {"style", latin1(Core::Trading::lineStyleToString(line.style))}
            });
        }

        QVariantMap map{
            {"height", display.height},
            {"precision", display.precision},
            {"symmetric", display.symmetric},
            {"levels", levels},
            {"bands", bands},
            {"lines", lines}
        };

        // необязательные поля: если не заданы, в QML будет undefined
        if (display.baseline)
            map.insert("baseline", *display.baseline);
        if (display.scale)
            map.insert("scale", QVariantMap{{"from", display.scale->from},
                                            {"to", display.scale->to}});
        return map;
    }

    bool operator==(const IndicatorInfo &other) const = default;

private:

    static QString latin1(std::string_view view)
    {
        return QString::fromLatin1(view.data(), static_cast<qsizetype>(view.size()));
    }

    static QString colorName(Core::Trading::Rgba color)
    {
        return QString::fromStdString(Core::Trading::toString(color)); // #aarrggbb
    }

};

using Indicators = QList<IndicatorInfo>;

}

#endif // INDICATORINFO_HPP
