#pragma once

#include <QWidget>
#include <functional>
#include <memory>

class QHBoxLayout;
class QToolButton;
class QSlider;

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
        int effect = -1;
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
    void AddMask();
    void AssignMask();
    void RemoveEffect();
    void ShowOpacity(Selection s, const QPoint& globalPos);

    Selection Locate(QTreeWidgetItem* item) const;
    Selection Selected() const;
    void Apply(Material& mat);              // push the top material layer
    void Rebuild(Selection select);
    void Changed(Selection select);

    QHBoxLayout* BuildToolbar();
    void UpdateToolbar();
    void DeleteSelected();

    QToolButton* m_AddChannel = nullptr;
    QToolButton* m_AddSub = nullptr;
    //QToolButton* m_Color = nullptr;
    //QToolButton* m_Image = nullptr;
    QToolButton* m_Delete = nullptr;

    GLWidget* m_Viewport;
    QTreeWidget* m_Tree;
    std::weak_ptr<Material> m_Material;
};