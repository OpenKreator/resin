#include "materialpanel.h"

#include <QComboBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QImageReader>
#include <QLabel>
#include <QSignalBlocker>
#include <QVBoxLayout>

MaterialPanel::MaterialPanel(GLWidget*, QWidget* parent) : QWidget(parent)
{
    auto* form = new QFormLayout(this);
    m_List = new QComboBox;
    form->addRow("Material", m_List);
    connect(m_List, &QComboBox::currentIndexChanged, this, [this] {
        Refresh();
        if (onMaterialChanged) onMaterialChanged();
    });

    const char* names[Channels] = { "Base Color", "Normal", "Metallic", "Roughness" };
    for (size_t i = 0; i < Channels; ++i)
    {
        auto* box = new QVBoxLayout;
        m_Images[i] = new QLabel;
        m_Images[i]->setFixedSize(96, 96);
        m_Captions[i] = new QLabel;
        box->addWidget(m_Images[i]);
        box->addWidget(m_Captions[i]);
        form->addRow(names[i], box);
    }
    Refresh();
}

void MaterialPanel::SetMaterials(const std::vector<std::shared_ptr<Material>>& materials)
{
    {
        const QSignalBlocker block(m_List);
        const int previous = m_List->currentIndex();
        m_List->clear();
        m_Materials.assign(materials.begin(), materials.end());
        for (const auto& m : materials)
            m_List->addItem(m->name.empty() ? QString("Unnamed") : QString::fromStdString(m->name));
        if (previous >= 0 && previous < m_List->count())
            m_List->setCurrentIndex(previous);
    }
    Refresh();
    if (onMaterialChanged) onMaterialChanged();
}

std::shared_ptr<Material> MaterialPanel::Current() const
{
    const int i = m_List->currentIndex();
    if (i < 0 || i >= static_cast<int>(m_Materials.size()))
        return nullptr;
    return m_Materials[i].lock();
}

void MaterialPanel::Refresh()
{
    const auto mat = Current();
    for (size_t i = 0; i < Channels; ++i)
    {
        m_Images[i]->clear();
        m_Captions[i]->clear();
        if (!mat) continue;

        const auto type = static_cast<TextureType>(i);
        // nullptr if the top material layer has no such channel, or it's unset
        const SubLayer* top = mat->layers.front().Top(i);
        const QString path = top ? QString::fromStdString(top->path) : QString();
        QPixmap pixmap(96, 96);

        if (!path.isEmpty())
        {
            QImageReader reader(path);
            reader.setScaledSize(QSize(96, 96));
            pixmap = QPixmap::fromImage(reader.read());
            m_Captions[i]->setText(QFileInfo(path).fileName());
        }
        else
        {
            // No image in the layer: show the flat value the shader uses
            const auto& c = mat->baseColor;
            QColor color(128, 128, 255);                        // flat normal
            if (type == TextureType::BaseColor)
                color = QColor::fromRgbF(c.r, c.g, c.b);
            else if (type == TextureType::Metallic)
                color = QColor::fromRgbF(mat->metallic, mat->metallic, mat->metallic);
            else if (type == TextureType::Roughness)
                color = QColor::fromRgbF(mat->roughness, mat->roughness, mat->roughness);

            const bool imported = mat->GetTexture(type) != nullptr;
            pixmap.fill(imported ? QColor("#444444") : color);
            m_Captions[i]->setText(imported ? "Imported map"
                                   : top && top->hasColor ? "Fill color" : "Default");
        }
        m_Images[i]->setPixmap(pixmap);
    }
}