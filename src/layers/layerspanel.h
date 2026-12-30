#pragma once

#include <QWidget>
#include <functional>
#include <memory>

#include "resin/rendering/glwidget.h"   // GLWidget, Material, MaterialLayer

class QTreeWidget;
class QTreeWidgetItem;

// Material layers -> channels -> sublayers of the selected material
class LayersPanel : public QWidget
{
public:
    explicit LayersPanel(GLWidget* viewport, QWidget* parent = nullptr);
    void SetMaterial(const std::shared_ptr<Material>& material);
    std::function<void()> onLayersChanged;

private:
    struct Selection                        // -1 = none
    {
        int layer = -1;
        int channel = -1;
        int sub = -1;
    };

    void ShowMenu(const QPoint& pos);
    void ToggleVisible(Selection s);
    void StoreExpanded(QTreeWidgetItem* item, bool expanded);
    void AddMaterialLayer();
    void RemoveMaterialLayer();
    void AddChannel(int channel);
    void RemoveChannel();
    void AddSubLayer();
    void RemoveSubLayer();
    void ReplaceImage();
    void SetColor();

    Selection Locate(QTreeWidgetItem* item) const;
    Selection Selected() const;
    void Apply(Material& mat);              // push the top material layer
    void Rebuild(Selection select);
    void Changed(Selection select);

    GLWidget* m_Viewport;
    QTreeWidget* m_Tree;
    std::weak_ptr<Material> m_Material;
};