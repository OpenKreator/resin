#pragma once

#include <QtNodes/NodeDelegateModel>
#include <memory>
#include <QPointer>

class NumberData;
class QWidget;
class QDoubleSpinBox;
class QLabel;

class QStackedWidget;

class MultiplyNode : public QtNodes::NodeDelegateModel
{
    Q_OBJECT

public:
    MultiplyNode();

    QString name() const override;
    QString caption() const override;

    unsigned int nPorts(QtNodes::PortType portType) const override;

    QtNodes::NodeDataType dataType(QtNodes::PortType portType, QtNodes::PortIndex portIndex) const override;
    void setInData(std::shared_ptr<QtNodes::NodeData> data, QtNodes::PortIndex portIndex) override;
    std::shared_ptr<QtNodes::NodeData> outData(QtNodes::PortIndex port) override;
    QWidget *embeddedWidget() override;

private:
    void updateResult();
    void updateWidgetVisibility();

    static double valueOf(const std::shared_ptr<NumberData> &input, double fallback);

    double m_defaultA = 1.0;
    double m_defaultB = 1.0;

    std::shared_ptr<NumberData> m_inputA;
    std::shared_ptr<NumberData> m_inputB;
    std::shared_ptr<NumberData> m_result;

    QPointer<QWidget>        m_widget;
    QPointer<QStackedWidget> m_stackA;
    QPointer<QStackedWidget> m_stackB;
};