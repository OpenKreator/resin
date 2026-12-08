#pragma once

#include <QtNodes/NodeDelegateModel>
#include <QPointer>

class QLabel;
class NumberData;

class DisplayNode : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    DisplayNode() = default;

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
    QString m_displayText = "Waiting for input...";
    QPointer<QLabel> m_label;
};