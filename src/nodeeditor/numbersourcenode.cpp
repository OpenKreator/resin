#include "NumberSourceNode.h"
#include "data/NumberData.h"
#include "NodeWidgetStyle.h"

#include <QLineEdit>
#include <QDoubleValidator>

NumberSourceNode::NumberSourceNode()
    : m_numberData(std::make_shared<NumberData>(1.0))
{
}

NumberSourceNode::~NumberSourceNode()
{
    delete m_floatBox;
}

/// This is the name that is found in the context
QString NumberSourceNode::name() const
{
    return QStringLiteral("Number Source");
}

/// This is the name that is found on the node
QString NumberSourceNode::caption() const
{
    return QStringLiteral("Number");
}

unsigned int NumberSourceNode::nPorts(QtNodes::PortType portType) const
{
    if (portType == QtNodes::PortType::In)
        return 0;

    return 1;
}

QtNodes::NodeDataType NumberSourceNode::dataType(
    QtNodes::PortType portType,
    QtNodes::PortIndex portIndex) const
{
    Q_UNUSED(portIndex);

    if (portType == QtNodes::PortType::Out)
        return NumberData{}.type();

    return {};
}

void NumberSourceNode::setInData(
    std::shared_ptr<QtNodes::NodeData> data,
    QtNodes::PortIndex portIndex)
{
    Q_UNUSED(data);
    Q_UNUSED(portIndex);
}

std::shared_ptr<QtNodes::NodeData> NumberSourceNode::outData(
    QtNodes::PortIndex port)
{
    if (port == 0)
        return m_numberData;

    return nullptr;
}

/// The embedded widget inside the node
/// This will be changed in the future for differnt input types:
/// Color, Float, Image, Data, Etc
QWidget *NumberSourceNode::embeddedWidget()
{
    if (!m_floatBox)
    {
        m_floatBox = new QLineEdit();
        m_floatBox->setStyleSheet(nodeWidgetStyleSheet());

        auto *validator = new QDoubleValidator(
            -1000000.0,
            1000000.0,
            3,
            m_floatBox
            );

        validator->setNotation(QDoubleValidator::StandardNotation);

        m_floatBox->setValidator(validator);
        m_floatBox->setText(QString::number(m_numberData->value()));
        m_floatBox->setFixedWidth(90);
        m_floatBox->setAlignment(Qt::AlignRight);

        connect(
            m_floatBox,
            &QLineEdit::editingFinished,
            this,
            [this]()
            {
                bool ok = false;

                double value = m_floatBox->text().toDouble(&ok);

                if (!ok)
                    return;

                m_numberData = std::make_shared<NumberData>(value);

                Q_EMIT dataUpdated(0);
            }
            );
    }

    return m_floatBox;
}