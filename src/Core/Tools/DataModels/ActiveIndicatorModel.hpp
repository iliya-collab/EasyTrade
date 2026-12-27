#ifndef ACTIVEINDICATORMODEL_HPP
#define ACTIVEINDICATORMODEL_HPP
#include <QAbstractListModel>
#include <qqmlintegration.h>
#include <qqmlregistration.h>

namespace Core::Tools
{

class ActiveIndicatorModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("ActiveIndicatorModel is created only on the side of C++")

public:

    explicit ActiveIndicatorModel();
};

}

#endif // ACTIVEINDICATORMODEL_HPP
