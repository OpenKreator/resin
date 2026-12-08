#pragma once

#include <QtNodes/NodeDelegateModel>
#include <QPointer>

/// Type of output box we use (Using line edit for float right now)
class QLineEdit;

class NumberSourceNode : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    NumberSourceNode();
    ~NumberSourceNode() override;

    QString name() const override;
    QString caption() const override;

    unsigned int nPorts(QtNodes::PortType portType) const override;

    QtNodes::NodeDataType dataType(
        QtNodes::PortType portType,
        QtNodes::PortIndex portIndex) const override;

    void setInData(
        std::shared_ptr<QtNodes::NodeData> data,
        QtNodes::PortIndex portIndex) override;

    std::shared_ptr<QtNodes::NodeData> outData(
        QtNodes::PortIndex port) override;

    QWidget *embeddedWidget() override;

private:
    std::shared_ptr<class NumberData> m_numberData;
    QPointer<QLineEdit> m_floatBox;
};