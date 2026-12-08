#include "MultiplyNode.h"
#include "data/NumberData.h"
#include "NodeWidgetStyle.h"

#include <QWidget>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <qlabel.h>
#include <qstackedwidget.h>

MultiplyNode::MultiplyNode()
{
    /// Compute once so downstream nodes get a value even with nothing connected.
    updateResult();
}

QString MultiplyNode::name() const
{
    return QStringLiteral("Multiply");
}

QString MultiplyNode::caption() const
{
    return QStringLiteral("Multiply");
}

unsigned int MultiplyNode::nPorts(QtNodes::PortType portType) const
{
    if (portType == QtNodes::PortType::In)
        return 2;

    return 1;
}

QtNodes::NodeDataType MultiplyNode::dataType(
    QtNodes::PortType portType,
    QtNodes::PortIndex portIndex) const
{
    Q_UNUSED(portType);
    Q_UNUSED(portIndex);

    return NumberData{}.type();
}

/// This function checks to see if we have an input connected
/// If input is connectred we return it otherwise we use our fall back
double MultiplyNode::valueOf(const std::shared_ptr<NumberData> &input, double fallback)
{
    return input ? input->value() : fallback;
}

void MultiplyNode::setInData(std::shared_ptr<QtNodes::NodeData> data, QtNodes::PortIndex portIndex){
    auto number = std::dynamic_pointer_cast<NumberData>(data);

    if (portIndex == 0)
        m_inputA = number;
    else if (portIndex == 1)
        m_inputB = number;
    else
        return;

    updateWidgetVisibility();
    updateResult();
}

std::shared_ptr<QtNodes::NodeData> MultiplyNode::outData(QtNodes::PortIndex port)
{
    if (port == 0)
        return m_result;

    return nullptr;
}

QWidget *MultiplyNode::embeddedWidget()
{
    if (!m_widget)
    {
        m_widget = new QWidget();
        m_widget->setStyleSheet(nodeWidgetStyleSheet());

        // One slot per input: page 0 = editable default, page 1 = plain label.
        auto makeSlot = [this](const QString &name, double &target)
        {
            auto *stack = new QStackedWidget(m_widget);

            auto *spin = new QDoubleSpinBox(stack);
            spin->setRange(-1000000.0, 1000000.0);
            spin->setDecimals(2);
            spin->setValue(target);
            spin->setPrefix(name + "  ");
            spin->setButtonSymbols(QAbstractSpinBox::NoButtons);
            spin->setFixedSize(100, 24);

            connect(spin, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
                    [this, &target](double v)
                    {
                        target = v;
                        updateResult();
                    });

            auto *label = new QLabel(stack);

            stack->addWidget(spin);    // index 0
            stack->addWidget(label);   // index 1
            return stack;
        };

        auto *layout = new QVBoxLayout(m_widget);
        layout->setContentsMargins(4, 2, 4, 2);
        layout->setSpacing(2);

        m_stackA = makeSlot("A", m_defaultA);
        m_stackB = makeSlot("B", m_defaultB);
        layout->addWidget(m_stackA);
        layout->addWidget(m_stackB);

        m_widget->ensurePolished();

        m_widget->setLayout(layout);
        m_widget->adjustSize();
        m_widget->setFixedSize(m_widget->sizeHint());

        updateWidgetVisibility();
    }

    return m_widget;
}

void MultiplyNode::updateWidgetVisibility()
{
    if (!m_stackA || !m_stackB)
        return;

    m_stackA->setCurrentIndex(m_inputA ? 1 : 0);
    m_stackB->setCurrentIndex(m_inputB ? 1 : 0);
}


void MultiplyNode::updateResult()
{
    const double a = valueOf(m_inputA, m_defaultA);
    const double b = valueOf(m_inputB, m_defaultB);

    m_result = std::make_shared<NumberData>(a * b);

    Q_EMIT dataUpdated(0);
}