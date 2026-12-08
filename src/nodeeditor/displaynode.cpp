#include "DisplayNode.h"
#include "data/NumberData.h"
#include "NodeWidgetStyle.h"

#include <QLabel>

QString DisplayNode::name() const
{
    return QStringLiteral("Display");
}

QString DisplayNode::caption() const
{
    return QStringLiteral("Display");
}

unsigned int DisplayNode::nPorts(QtNodes::PortType portType) const
{
    if (portType == QtNodes::PortType::In)
        return 1;

    return 0;
}

QtNodes::NodeDataType DisplayNode::dataType(
    QtNodes::PortType portType,
    QtNodes::PortIndex portIndex) const
{
    Q_UNUSED(portType);
    Q_UNUSED(portIndex);

    return NumberData{}.type();
}

void DisplayNode::setInData(std::shared_ptr<QtNodes::NodeData> data, QtNodes::PortIndex portIndex) {
    if (portIndex != 0)
        return;

    auto number = std::dynamic_pointer_cast<NumberData>(data);

    if (number)
    {
        m_displayText = QString::number(number->value(), 'f', 3);
    }
    else
    {
        m_displayText = "Waiting for input...";
    }

    if (m_label)
        m_label->setText(m_displayText);
}

std::shared_ptr<QtNodes::NodeData> DisplayNode::outData(
    QtNodes::PortIndex port)
{
    Q_UNUSED(port);
    return nullptr;
}

QWidget *DisplayNode::embeddedWidget()
{
    if (!m_label)
    {
        m_label = new QLabel(m_displayText);
        m_label->setStyleSheet(nodeWidgetStyleSheet());
        m_label->setMinimumWidth(120);
        m_label->setAlignment(Qt::AlignCenter);
    }

    return m_label;
}