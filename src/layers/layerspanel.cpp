#include "layerspanel.h"
#include "resin/rendering/materialpreview.h"

#include <QColorDialog>
#include <QFileDialog>
#include <QImageReader>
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

// Same order as TextureType
static const char* const ChannelNames[] = { "Base Color", "Normal", "Metallic", "Roughness" };

namespace
{
constexpr int VisibleRole = Qt::UserRole + 1;
constexpr int EyeWidth = 28, ArrowWidth = 24, Indent = 16;

bool ParentsVisible(const QModelIndex& index)
{
    for (auto p = index.parent(); p.isValid(); p = p.parent())
        if (!p.data(VisibleRole).toBool())
            return false;
    return true;
}

// Draws: eye on the far left, indented content, expand arrow on the far right
class LayerDelegate : public QStyledItemDelegate
{
public:
    explicit LayerDelegate(QTreeWidget* tree) : QStyledItemDelegate(tree), m_Tree(tree) {}
    std::function<void(const QModelIndex&)> onEyeClicked;

    void paint(QPainter* p, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        // Selection/hover background across the whole row
        m_Tree->style()->drawPrimitive(QStyle::PE_PanelItemViewItem, &option, p, m_Tree);

        const bool visible = ParentsVisible(index) && index.data(VisibleRole).toBool();
        const QColor ink = option.palette.color(QPalette::Text);

        p->save();
        p->setOpacity(visible ? 1.0 : 0.4);
        QStyledItemDelegate::paint(p, Content(option, index), index);

        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(ink, 1.5));
        const QPointF eye(option.rect.left() + EyeWidth / 2.0, option.rect.center().y());
        p->drawEllipse(eye, 8, 5);
        p->setBrush(ink);
        p->drawEllipse(eye, 2, 2);
        if (!visible)
            p->drawLine(eye + QPointF(-8, 7), eye + QPointF(8, -7));

        if (index.model()->hasChildren(index))
        {
            const QPointF a(option.rect.right() - ArrowWidth / 2.0, option.rect.center().y());
            const bool open = m_Tree->isExpanded(index);
            const QPointF down[] = { a + QPointF(-4, -2), a + QPointF(0, 2), a + QPointF(4, -2) };
            const QPointF side[] = { a + QPointF(2, -4), a + QPointF(-2, 0), a + QPointF(2, 4) };
            p->drawPolyline(open ? down : side, 3);
        }
        p->restore();
    }

    bool editorEvent(QEvent* event, QAbstractItemModel* model,
                     const QStyleOptionViewItem& option, const QModelIndex& index) override
    {
        const auto kind = event->type();
        if (kind == QEvent::MouseButtonPress || kind == QEvent::MouseButtonDblClick)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            const int x = mouse->position().toPoint().x();
            const bool onEye = x < option.rect.left() + EyeWidth;
            const bool onArrow = x > option.rect.right() - ArrowWidth && model->hasChildren(index);
            if (mouse->button() == Qt::LeftButton && (onEye || onArrow))
            {
                if (!onEye)
                    m_Tree->setExpanded(index, !m_Tree->isExpanded(index));
                else if (ParentsVisible(index))
                    onEyeClicked(index);    // locked while a parent is off
            }
        }
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const override
    {
        QStyledItemDelegate::updateEditorGeometry(editor, Content(option, index), index);
    }

private:
    static QStyleOptionViewItem Content(QStyleOptionViewItem option, const QModelIndex& index)
    {
        int depth = 0;
        for (auto parent = index.parent(); parent.isValid(); parent = parent.parent())
            ++depth;
        option.rect.adjust(EyeWidth + depth * Indent, 0, -ArrowWidth, 0);
        return option;
    }

    QTreeWidget* m_Tree;
};
}

LayersPanel::LayersPanel(GLWidget* viewport, QWidget* parent)
    : QWidget(parent), m_Viewport(viewport)
{
    auto* root = new QVBoxLayout(this);

    m_Tree = new QTreeWidget;          // double-click = rename
    m_Tree->setHeaderHidden(true);
    m_Tree->setIconSize(QSize(32, 32));
    m_Tree->setStyleSheet(R"(
QTreeWidget {
    background: #1e1e1e;
    border: 1px solid #3a3a3a;   /* "none" removes the outline */
    border-radius: 4px;
    padding: 2px;                /* gap between outline and rows */
}
    QTreeView::item {
        padding-top: 4px;       /* row height */
        padding-bottom: 4px;
        padding-left: 6px;      /* gap between arrow and preview */
    }
)");
    m_Tree->setExpandsOnDoubleClick(false);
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

        if (s.channel < 0)              // material layer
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
    if (item) m_Tree->setCurrentItem(item);
}