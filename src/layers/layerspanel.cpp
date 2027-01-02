#include "layerspanel.h"
#include "../Include/resin/rendering/layercompositor.h"
#include <QSlider>
#include "layerdelegate.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QImageReader>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QTimer>
#include <functional>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <string>
#include <vector>
#include <QWidgetAction>

#include "layericons.h"
#include <QHBoxLayout>
#include <QToolButton>

using LayerStyle::VisibleRole;

// Same order as TextureType
static const char* const ChannelNames[] = { "Base Color", "Normal", "Metallic", "Roughness" };

LayersPanel::LayersPanel(GLWidget* viewport, QWidget* parent)
    : QWidget(parent), m_Viewport(viewport)
{
    auto* root = new QVBoxLayout(this);

    m_Tree = new QTreeWidget;          // double-click = rename
    m_Tree->setHeaderHidden(true);
    m_Tree->setIconSize(QSize(32, 32));
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    setStyleSheet(LayerStyle::Panel);
    m_Tree->viewport()->setAttribute(Qt::WA_Hover);   // row highlight on mouse-over
    m_Tree->setExpandsOnDoubleClick(false);

    // Tool bar
    auto* bar = new QWidget;
    bar->setObjectName("LayersBar");
    bar->setLayout(BuildToolbar());
    root->addWidget(bar);
    connect(m_Tree, &QTreeWidget::currentItemChanged, this, [this] { UpdateToolbar(); });

    root->addWidget(m_Tree, 1);

    // The delegate handles arrows and indentation itself
    m_Tree->setRootIsDecorated(false);
    m_Tree->setIndentation(0);
    auto* delegate = new LayerDelegate(m_Tree);
    delegate->onEyeClicked = [this](const QModelIndex& index) {
        const Selection s = Locate(m_Tree->itemFromIndex(index));
        // Deferred: toggling rebuilds the tree, which is still handling this click
        QTimer::singleShot(0, this, [this, s] { ToggleVisible(s); });
    };
    delegate->onOpacityClicked = [this](const QModelIndex& index, const QPoint& pos) {
        const Selection s = Locate(m_Tree->itemFromIndex(index));
        QTimer::singleShot(0, this, [this, s, pos] { ShowOpacity(s, pos); });
    };
    m_Tree->setItemDelegate(delegate);

    connect(m_Tree, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem* item) { StoreExpanded(item, true); });
    connect(m_Tree, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem* item) { StoreExpanded(item, false); });

    // All layer actions live in the right-click menu
    m_Tree->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_Tree, &QWidget::customContextMenuRequested, this,
            [this](const QPoint& pos) { ShowMenu(pos); });

    // Renaming (material layers and sublayers)
    connect(m_Tree, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem* item) {
        auto mat = m_Material.lock();
        if (!mat) return;
        const Selection s = Locate(item);
        const std::string name = item->text(0).toStdString();
        if (s.channel < 0)
            mat->layers[s.layer].name = name;
        else if (s.sub >= 0)
            mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].name = name;
    });
}

void LayersPanel::SetMaterial(const std::shared_ptr<Material>& material)
{
    m_Material = material;
    setEnabled(material != nullptr);
    Rebuild({ 0, 0 });
}

void LayersPanel::ShowMenu(const QPoint& pos)
{
    auto mat = m_Material.lock();
    if (!mat) return;

    QMenu menu(this);
    auto* item = m_Tree->itemAt(pos);
    if (!item)                          // empty space
    {
        menu.addAction("Add Material Layer", this, [this] { AddMaterialLayer(); });
    }
    else
    {
        m_Tree->setCurrentItem(item);   // actions apply to what was clicked
        const Selection s = Selected();

        // Look the item up again when triggered, rather than holding the pointer
        auto rename = [this] {
            if (auto* current = m_Tree->currentItem())
                m_Tree->editItem(current);
        };

        if (s.effect >= 0)
        {
            menu.addAction("Assign Image...", this, [this] { AssignMask(); });
            menu.addAction("Delete", this, [this] { RemoveEffect(); });
        }
        else if (s.channel < 0)              // material layer
        {
            // Only offer the channels this layer doesn't have yet
            for (size_t i = 0; i < TextureTypeCount; ++i)
                if (!mat->layers[s.layer].channels[i])
                    menu.addAction(QString("Add %1").arg(ChannelNames[i]), this,
                                   [this, i] { AddChannel(static_cast<int>(i)); });
            menu.addSeparator();
            menu.addAction("Add Material Layer", this, [this] { AddMaterialLayer(); });
            menu.addAction("Rename", this, rename);
            QAction* remove = menu.addAction("Delete", this, [this] { RemoveMaterialLayer(); });
            remove->setEnabled(mat->layers.size() > 1);
        }
        else                            // channel or sublayer
        {
            menu.addAction("Add Sublayer", this, [this] { AddSubLayer(); });
            menu.addSeparator();
            QAction* color = menu.addAction("Change Color...", this, [this] { SetColor(); });
            color->setEnabled(static_cast<TextureType>(s.channel) != TextureType::Normal);
            menu.addAction("Assign Image...", this, [this] { ReplaceImage(); });

            if (s.sub >= 0)
            {
                menu.addSeparator();
                menu.addAction("Add Mask", this, [this] { AddMask(); });
                menu.addAction("Rename", this, rename);
                menu.addAction("Delete", this, [this] { RemoveSubLayer(); });
            }
            else
            {
                menu.addSeparator();
                menu.addAction("Delete", this, [this] { RemoveChannel(); });
            }
        }
    }
    menu.exec(m_Tree->viewport()->mapToGlobal(pos));
}

LayersPanel::Selection LayersPanel::Locate(QTreeWidgetItem* item) const
{
    std::vector<QTreeWidgetItem*> path; // root -> item
    for (; item; item = item->parent())
        path.insert(path.begin(), item);

    Selection s;
    if (path.size() > 0) s.layer = m_Tree->indexOfTopLevelItem(path[0]);
    if (path.size() > 1) s.channel = path[1]->data(0, Qt::UserRole).toInt();
    if (path.size() > 2) s.sub = path[1]->indexOfChild(path[2]);
    if (path.size() > 3) s.effect = path[2]->indexOfChild(path[3]);
    return s;
}

LayersPanel::Selection LayersPanel::Selected() const
{
    return Locate(m_Tree->currentItem());
}

void LayersPanel::ToggleVisible(Selection s)
{
    auto mat = m_Material.lock();
    if (!mat || s.layer < 0 || s.layer >= static_cast<int>(mat->layers.size())) return;

    MaterialLayer& layer = mat->layers[s.layer];
    bool* visible = &layer.visible;
    if (s.channel >= 0)
    {
        ChannelLayer& channel = *layer.channels[s.channel];
        visible = s.sub >= 0 ? &channel.subLayers[s.sub].visible : &channel.visible;
    }
    if (s.effect >= 0)
        visible = &layer.channels[s.channel]->subLayers[s.sub].effects[s.effect].visible;
    *visible = !*visible;
    Apply(*mat);
    Changed(s);
}

void LayersPanel::StoreExpanded(QTreeWidgetItem* item, bool expanded)
{
    auto mat = m_Material.lock();
    if (!mat) return;

    const Selection s = Locate(item);
    if (s.channel < 0)
        mat->layers[s.layer].expanded = expanded;
    else if (s.sub < 0)
        mat->layers[s.layer].channels[s.channel]->expanded = expanded;
}

void LayersPanel::AddMaterialLayer()
{
    auto mat = m_Material.lock();
    if (!mat) return;

    MaterialLayer layer;
    layer.name += " " + std::to_string(mat->layers.size() + 1);
    mat->layers.push_back(layer);       // new one goes underneath
    Changed({ static_cast<int>(mat->layers.size()) - 1 });   // top is unchanged
}

void LayersPanel::RemoveMaterialLayer()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.layer < 0 || mat->layers.size() <= 1) return;

    mat->layers.erase(mat->layers.begin() + s.layer);
    Apply(*mat);
    Changed({ 0 });
}

void LayersPanel::AddChannel(int channel)
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.layer < 0) return;

    mat->layers[s.layer].channels[channel].emplace();   // empty, so nothing to apply yet
    Changed({ s.layer, channel });
}

void LayersPanel::RemoveChannel()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.channel < 0) return;

    mat->layers[s.layer].channels[s.channel].reset();
    Apply(*mat);
    Changed({ s.layer });
}

void LayersPanel::AddSubLayer()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.channel < 0) return;

    auto& subs = mat->layers[s.layer].channels[s.channel]->subLayers;
    subs.insert(subs.begin(), SubLayer{});   // empty, so nothing to apply yet
    Changed({ s.layer, s.channel, 0 });
}

void LayersPanel::RemoveSubLayer()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.sub < 0) return;

    auto& subs = mat->layers[s.layer].channels[s.channel]->subLayers;
    subs.erase(subs.begin() + s.sub);
    Apply(*mat);
    Changed({ s.layer, s.channel });
}

void LayersPanel::ReplaceImage()
{
    auto mat = m_Material.lock();
    Selection s = Selected();
    if (!mat || s.channel < 0) return;

    const QString path = QFileDialog::getOpenFileName(this, "Choose Image", "",
                                                      "Images (*.png *.jpg *.jpeg *.tga *.bmp)");
    if (path.isEmpty() || !QImageReader(path).canRead()) return;

    auto& subs = mat->layers[s.layer].channels[s.channel]->subLayers;
    if (subs.empty()) subs.push_back({});
    if (s.sub < 0) s.sub = 0;           // channel selected: use its top sublayer

    SubLayer& target = subs[s.sub];
    target.path = path.toStdString();
    target.hasColor = false;
    if (target.name == "Fill Color") target.name = "Image Texture";
    Apply(*mat);
    Changed(s);
}

void LayersPanel::SetColor()
{
    auto mat = m_Material.lock();
    Selection s = Selected();
    if (!mat || s.channel < 0) return;

    const auto type = static_cast<TextureType>(s.channel);
    if (type == TextureType::Normal) return;

    const auto& c = mat->baseColor;
    QColor initial = QColor::fromRgbF(c.r, c.g, c.b);
    if (type != TextureType::BaseColor)
    {
        const float v = type == TextureType::Metallic ? mat->metallic : mat->roughness;
        initial = QColor::fromRgbF(v, v, v);
    }

    QColor picked = QColorDialog::getColor(initial, this, "Fill Color");
    if (!picked.isValid()) return;
    if (type != TextureType::BaseColor)     // scalar inputs are greyscale
    {
        const int grey = qGray(picked.rgb());
        picked = QColor(grey, grey, grey);
    }

    auto& subs = mat->layers[s.layer].channels[s.channel]->subLayers;
    if (subs.empty()) subs.push_back({});
    if (s.sub < 0) s.sub = 0;

    SubLayer& target = subs[s.sub];
    target.path.clear();
    target.hasColor = true;
    target.color = glm::vec3(picked.redF(), picked.greenF(), picked.blueF());
    if (target.name == "Image Texture") target.name = "Fill Color";
    Apply(*mat);
    Changed(s);
}

// Makes the material show its top material layer. Unset channels fall back
// to the imported values, so nothing leaks over from other layers.
void LayersPanel::Apply(Material& mat)
{
    if (!mat.imported)
        mat.imported = ImportedValues{ mat.baseColor, mat.metallic,
                                      mat.roughness, mat.textures };
    const ImportedValues& original = *mat.imported;

    mat.baseColor = original.baseColor;
    mat.metallic = original.metallic;
    mat.roughness = original.roughness;

    bool failed = false;
    for (size_t i = 0; i < TextureTypeCount; ++i)
    {
        const auto type = static_cast<TextureType>(i);
        const SubLayer* top = mat.Top(i);
        std::string& applied = mat.appliedPaths[i];

        // Opacity
        if (top && top->NeedsComposite())
        {
            const ChannelLayer* channel = nullptr;
            for (const auto& layer : mat.layers)
                if (layer.visible) { channel = &*layer.channels[i]; break; }

            const auto& map = original.textures[i];
            const QColor under = UnderColor(type, original.baseColor, original.metallic,
                                            original.roughness, map != nullptr);
            m_Viewport->SetMaterialImage(mat, type, CompositeChannel(*channel,
                                                                     map ? m_Viewport->ReadTexture(*map) : QImage(), under));

            if (type == TextureType::BaseColor) mat.baseColor = glm::vec4(glm::vec3(1.0f), original.baseColor.a);
            else if (type == TextureType::Metallic) mat.metallic = 1.0f;
            else if (type == TextureType::Roughness) mat.roughness = 1.0f;
            applied.clear();
            continue;
        }

        if (top && top->hasColor)
        {
            if (type == TextureType::BaseColor)
                mat.baseColor = glm::vec4(top->color, original.baseColor.a);
            else if (type == TextureType::Metallic)
                mat.metallic = top->color.r;
            else if (type == TextureType::Roughness)
                mat.roughness = top->color.r;
        }

        const std::string path = top ? top->path : std::string();
        if (!path.empty())
        {
            if (type == TextureType::BaseColor) mat.baseColor = glm::vec4(glm::vec3(1.0f), original.baseColor.a);
            else if (type == TextureType::Metallic) mat.metallic = 1.0f;
            else if (type == TextureType::Roughness) mat.roughness = 1.0f;
            if (path == applied) continue;          // already loaded
            if (m_Viewport->SetMaterialTexture(mat, type, path))
                applied = path;
            else
            {
                applied.clear();
                failed = true;
            }
            continue;
        }

        // No image: drop any map (the viewport handles the GL context)
        const auto wanted = top ? nullptr : original.textures[i];
        if (mat.GetTexture(type) != wanted)
        {
            m_Viewport->SetMaterialTexture(mat, type, std::string());
            mat.SetTexture(type, wanted);
        }
        applied.clear();
    }

    m_Viewport->update();
    if (failed)
        QMessageBox::warning(this, "Texture", "Could not load that image.");
}

void LayersPanel::Changed(Selection select)
{
    Rebuild(select);
    if (onLayersChanged) onLayersChanged();
}

static QIcon Thumbnail(const SubLayer* layer)
{
    QPixmap pixmap(32, 32);
    pixmap.fill(QColor("#444444"));      // grey square = not set
    if (layer && layer->hasColor)
        pixmap.fill(QColor::fromRgbF(layer->color.r, layer->color.g, layer->color.b));
    else if (layer && !layer->path.empty())
    {
        QImageReader reader(QString::fromStdString(layer->path));
        reader.setScaledSize(QSize(32, 32));
        pixmap = QPixmap::fromImage(reader.read());
    }
    return QIcon(pixmap);
}

void LayersPanel::Rebuild(Selection select)
{
    const QSignalBlocker block(m_Tree);
    m_Tree->clear();
    auto mat = m_Material.lock();
    if (!mat) return;

    for (const MaterialLayer& layer : mat->layers)
    {
        auto* layerItem = new QTreeWidgetItem(m_Tree, QStringList{ QString::fromStdString(layer.name) });
        layerItem->setFlags(layerItem->flags() | Qt::ItemIsEditable);
        layerItem->setData(0, VisibleRole, layer.visible);
        layerItem->setIcon(0, QIcon(QPixmap::fromImage(m_Viewport->RenderPreview(layer, *mat))));

        for (size_t i = 0; i < TextureTypeCount; ++i)
        {
            const auto& channel = layer.channels[i];
            if (!channel) continue;

            auto* channelItem = new QTreeWidgetItem(layerItem, QStringList{ ChannelNames[i] });
            channelItem->setData(0, Qt::UserRole, static_cast<int>(i));
            channelItem->setData(0, VisibleRole, channel->visible);
            channelItem->setIcon(0, Thumbnail(channel->Top()));

            for (const SubLayer& sub : channel->subLayers)
            {
                auto* subItem = new QTreeWidgetItem(channelItem, QStringList{ QString::fromStdString(sub.name) });
                subItem->setIcon(0, Thumbnail(&sub));
                subItem->setFlags(subItem->flags() | Qt::ItemIsEditable);
                subItem->setData(0, VisibleRole, sub.visible);
                subItem->setData(0, LayerStyle::OpacityRole, qRound(sub.opacity * 100));

                for (const LayerEffect& effect : sub.effects)
                {
                    auto* effectItem = new QTreeWidgetItem(subItem, QStringList{ QString::fromStdString(effect.name) });
                    SubLayer preview;
                    preview.path = effect.path;
                    effectItem->setIcon(0, Thumbnail(&preview));
                    effectItem->setData(0, VisibleRole, effect.visible);
                }
                subItem->setExpanded(true);
            }
            channelItem->setExpanded(channel->expanded);
        }
        layerItem->setExpanded(layer.expanded);
    }

    auto* item = m_Tree->topLevelItem(select.layer);
    if (item && select.channel >= 0)
        for (int i = 0; i < item->childCount(); ++i)
            if (item->child(i)->data(0, Qt::UserRole).toInt() == select.channel)
            {
                item = item->child(i);
                break;
            }
    if (item && select.sub >= 0 && select.sub < item->childCount()) item = item->child(select.sub);
    if (item && select.effect >= 0 && select.effect < item->childCount())
        item = item->child(select.effect);
    if (item) m_Tree->setCurrentItem(item);

    UpdateToolbar();
}

QHBoxLayout* LayersPanel::BuildToolbar()
{
    auto* bar = new QHBoxLayout;
    bar->setContentsMargins(8, 8, 4, 8);
    bar->setSpacing(6);
    bar->addWidget(new QLabel("", this));
    bar->addStretch();                  // buttons sit on the right

    auto make = [this, bar](LayerIcon icon, const QString& tip) {
        auto* button = new QToolButton(this);
        button->setIcon(MakeLayerIcon(icon));
        button->setIconSize(QSize(14, 14));
        button->setToolTip(tip);
        button->setAutoRaise(true);
        bar->addWidget(button);
        return button;
    };

    auto* addLayer = make(LayerIcon::AddLayer, "Add Material Layer");
    m_AddChannel = make(LayerIcon::AddChannel, "Add Channel");
    m_AddSub = make(LayerIcon::AddSubLayer, "Add Sublayer");
    //m_Color = make(LayerIcon::Color, "Change Color");
    //m_Image = make(LayerIcon::Image, "Assign Image");
    m_Delete = make(LayerIcon::Delete, "Delete");

    connect(addLayer, &QToolButton::clicked, this, [this] { AddMaterialLayer(); });
    connect(m_AddSub, &QToolButton::clicked, this, [this] { AddSubLayer(); });
    //connect(m_Color, &QToolButton::clicked, this, [this] { SetColor(); });
    //connect(m_Image, &QToolButton::clicked, this, [this] { ReplaceImage(); });
    connect(m_Delete, &QToolButton::clicked, this, [this] { DeleteSelected(); });

    // Lists only the channels the selected material layer is missing
    auto* menu = new QMenu(m_AddChannel);
    connect(menu, &QMenu::aboutToShow, this, [this, menu] {
        menu->clear();
        auto mat = m_Material.lock();
        const Selection s = Selected();
        if (!mat || s.layer < 0) return;
        for (size_t i = 0; i < TextureTypeCount; ++i)
            if (!mat->layers[s.layer].channels[i])
                menu->addAction(ChannelNames[i], this,
                                [this, i] { AddChannel(static_cast<int>(i)); });
    });
    m_AddChannel->setMenu(menu);
    m_AddChannel->setPopupMode(QToolButton::InstantPopup);
    m_AddChannel->setStyleSheet("QToolButton::menu-indicator { image: none; }");

    return bar;
}


void LayersPanel::UpdateToolbar()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    const bool onLayer = mat && s.layer >= 0;
    const bool onChannel = onLayer && s.channel >= 0;

    bool missing = false;
    if (onLayer)
        for (const auto& channel : mat->layers[s.layer].channels)
            missing = missing || !channel;

    m_AddChannel->setEnabled(missing);
    m_AddSub->setEnabled(onChannel);
    //m_Image->setEnabled(onChannel);
    //m_Color->setEnabled(onChannel && static_cast<TextureType>(s.channel) != TextureType::Normal);
    m_Delete->setEnabled(onChannel || (onLayer && mat->layers.size() > 1));
}

void LayersPanel::ShowOpacity(Selection s, const QPoint& globalPos)
{
    auto mat = m_Material.lock();
    if (!mat || s.sub < 0) return;
    const float opacity = mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].opacity;

    QMenu menu(this);
    auto* box = new QWidget;
    auto* row = new QHBoxLayout(box);
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 100);
    slider->setValue(qRound(opacity * 100));
    slider->setTracking(false);         // recomposite on release
    slider->setFixedWidth(120);
    auto* label = new QLabel(QString::number(slider->value()));
    label->setFixedWidth(24);
    row->addWidget(slider);
    row->addWidget(label);

    auto* action = new QWidgetAction(&menu);
    action->setDefaultWidget(box);      // the menu takes ownership
    menu.addAction(action);

    connect(slider, &QSlider::sliderMoved, label, [label](int v) { label->setText(QString::number(v)); });
    connect(slider, &QSlider::valueChanged, this, [this, mat, s, label](int v) {
        label->setText(QString::number(v));
        mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].opacity = v / 100.0f;
        Apply(*mat);
        Changed(s);
    });
    menu.exec(globalPos);
}

void LayersPanel::DeleteSelected()
{
    const Selection s = Selected();
    if (s.effect >= 0) RemoveEffect();
    else if (s.sub >= 0) RemoveSubLayer();
    else if (s.channel >= 0) RemoveChannel();
    else if (s.layer >= 0) RemoveMaterialLayer();
}

void LayersPanel::AddMask()
{
    auto mat = m_Material.lock();
    Selection s = Selected();
    if (!mat || s.sub < 0) return;

    auto& effects = mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].effects;
    effects.push_back({});
    s.effect = static_cast<int>(effects.size()) - 1;
    Changed(s);
    AssignMask();                      // pick the image right away
}

void LayersPanel::AssignMask()
{
    auto mat = m_Material.lock();
    const Selection s = Selected();
    if (!mat || s.effect < 0) return;

    const QString path = QFileDialog::getOpenFileName(this, "Choose Mask", "",
                                                      "Images (*.png *.jpg *.jpeg *.tga *.bmp)");
    if (path.isEmpty() || !QImageReader(path).canRead()) return;

    mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].effects[s.effect].path = path.toStdString();
    Apply(*mat);
    Changed(s);
}

void LayersPanel::RemoveEffect()
{
    auto mat = m_Material.lock();
    Selection s = Selected();
    if (!mat || s.effect < 0) return;

    auto& effects = mat->layers[s.layer].channels[s.channel]->subLayers[s.sub].effects;
    effects.erase(effects.begin() + s.effect);
    s.effect = -1;
    Apply(*mat);
    Changed(s);
}