#pragma once

#include <QWidget>
#include <array>
#include <functional>
#include <memory>
#include <vector>

#include "resin/rendering/glwidget.h"   // GLWidget, Material, TextureType

class QComboBox;
class QLabel;

// Read-only preview of each layer in the selected material
class MaterialPanel : public QWidget
{
public:
    explicit MaterialPanel(GLWidget* viewport, QWidget* parent = nullptr);
    void SetMaterials(const std::vector<std::shared_ptr<Material>>& materials);
    std::shared_ptr<Material> Current() const;
    void Refresh();
    std::function<void()> onMaterialChanged;

private:
    static constexpr size_t Channels = static_cast<size_t>(TextureType::Count);

    QComboBox* m_List;
    std::array<QLabel*, Channels> m_Images{};
    std::array<QLabel*, Channels> m_Captions{};
    std::vector<std::weak_ptr<Material>> m_Materials;   // the models own them
};