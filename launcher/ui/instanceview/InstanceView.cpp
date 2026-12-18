// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceView.h"

#include <QAccessible>
#include <QApplication>
#include <QCache>
#include <QCursor>
#include <QDrag>
#include <QEvent>
#include <QFont>
#include <QLinearGradient>
#include <QListView>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPersistentModelIndex>
#include <QRadialGradient>
#include <QRegion>
#include <QScrollBar>
#include <QtMath>

#include "VisualGroup.h"
#include "ui/themes/CatPainter.h"
#include "ui/themes/ThemeManager.h"

#include <Application.h>
#include <InstanceList.h>

template <typename T>
bool listsIntersect(const QList<T>& l1, const QList<T> t2)
{
    for (auto& item : l1) {
        if (t2.contains(item)) {
            return true;
        }
    }
    return false;
}

InstanceView::InstanceView(QWidget* parent) : QAbstractItemView(parent)
{
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setAcceptDrops(true);
    setAutoScroll(true);
    viewport()->setAttribute(Qt::WA_Hover, true);

    m_hoverAnimTimer = new QTimer(this);
    m_hoverAnimTimer->setInterval(16);
    connect(m_hoverAnimTimer, &QTimer::timeout, this, &InstanceView::tickHoverAnimation);

    setPaintCat(APPLICATION->settings()->get("TheCat").toBool());
    connect(verticalScrollBar(), &QScrollBar::valueChanged, viewport(), QOverload<>::of(&QWidget::update));
    connect(horizontalScrollBar(), &QScrollBar::valueChanged, viewport(), QOverload<>::of(&QWidget::update));
}

InstanceView::~InstanceView()
{
    if (m_hoverAnimTimer) {
        m_hoverAnimTimer->stop();
    }
    qDeleteAll(m_groups);
    m_groups.clear();
    if (m_cat) {
        m_cat->deleteLater();
    }
}

qreal InstanceView::cardHoverProgress(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return 0.0;
    }
    return m_cardHoverAlpha.value(QPersistentModelIndex(index), 0.0);
}

QPointF InstanceView::cardHoverCursorPos(const QModelIndex& index) const
{
    if (!index.isValid()) {
        return m_hoverCursorPos;
    }
    const QPersistentModelIndex key(index);
    auto it = m_cardCursorPos.constFind(key);
    if (it != m_cardCursorPos.cend()) {
        return it.value();
    }
    return m_hoverCursorPos;
}

void InstanceView::startHoverAnimation()
{
    if (!m_hoverAnimTimer) {
        return;
    }
    if (!m_hoverAnimTimer->isActive()) {
        m_hoverFrameClock.restart();
        m_hoverAnimTimer->start();
    }
}

void InstanceView::pruneInvalidHoverEntries()
{
    if (!m_hoveredIndex.isValid()) {
        m_hoveredIndex = QPersistentModelIndex();
    }
    auto it = m_cardHoverAlpha.begin();
    while (it != m_cardHoverAlpha.end()) {
        if (!it.key().isValid()) {
            m_cardCursorPos.remove(it.key());
            it = m_cardHoverAlpha.erase(it);
        } else {
            ++it;
        }
    }
}

void InstanceView::clearCardHoverState(bool immediate)
{
    m_hoveredIndex = QPersistentModelIndex();
    m_welcomeHovered = false;

    if (immediate) {
        if (m_hoverAnimTimer) {
            m_hoverAnimTimer->stop();
        }
        QRegion dirty;
        if (model()) {
            for (auto it = m_cardHoverAlpha.cbegin(); it != m_cardHoverAlpha.cend(); ++it) {
                if (it.key().isValid()) {
                    const QRect r = visualRect(it.key());
                    if (!r.isEmpty()) {
                        dirty += r.adjusted(-4, -4, 4, 4);
                    }
                }
            }
        }
        if (m_welcomeHoverAlpha > 0.005 && !m_lastWelcomeRect.isEmpty()) {
            dirty += m_lastWelcomeRect.adjusted(-6, -6, 6, 6);
        }
        m_cardHoverAlpha.clear();
        m_cardCursorPos.clear();
        m_welcomeHoverAlpha = 0.0;
        if (!dirty.isEmpty() && viewport() && viewport()->isVisible()) {
            const QRegion clipped = dirty.intersected(viewport()->rect());
            if (!clipped.isEmpty()) {
                viewport()->update(clipped);
            }
        }
        return;
    }

    if (!m_cardHoverAlpha.isEmpty() || m_welcomeHoverAlpha > 0.005) {
        startHoverAnimation();
    }
}

void InstanceView::updateCardHoverState(const QPoint& viewportPos)
{
    if (!model() || !viewport() || !viewport()->isVisible() || QApplication::activePopupWidget() != nullptr) {
        clearCardHoverState(false);
        return;
    }

    if (!viewport()->rect().contains(viewportPos)) {
        clearCardHoverState(false);
        return;
    }

    const QPointF cursorF(viewportPos);

    // Empty-state "Welcome!" Liquid Glass card hover tracking
    if (model()->rowCount() == 0) {
        m_hoveredIndex = QPersistentModelIndex();
        const bool insideWelcome = !m_lastWelcomeRect.isEmpty() && m_lastWelcomeRect.contains(viewportPos);
        if (insideWelcome) {
            const bool moved = !m_welcomeHovered || (cursorF - m_lastWelcomeCursorPos).manhattanLength() >= 2.0;
            m_hoverCursorPos = cursorF;
            if (!m_welcomeHovered) {
                m_welcomeHovered = true;
                startHoverAnimation();
            }
            if (moved) {
                m_lastWelcomeCursorPos = cursorF;
                viewport()->update(m_lastWelcomeRect.adjusted(-6, -6, 6, 6).intersected(viewport()->rect()));
            }
        } else if (m_welcomeHovered) {
            m_welcomeHovered = false;
            startHoverAnimation();
        }
        return;
    }

    m_welcomeHovered = false;
    const QModelIndex idx = indexAt(viewportPos);
    if (idx.isValid() && (idx.flags() & Qt::ItemIsEnabled)) {
        const QPersistentModelIndex pIdx(idx);
        const bool cardChanged = (m_hoveredIndex != pIdx);
        if (cardChanged) {
            m_hoveredIndex = pIdx;
            if (!m_cardHoverAlpha.contains(pIdx)) {
                m_cardHoverAlpha.insert(pIdx, 0.0);
            }
            m_cardCursorPos.insert(pIdx, cursorF);
            m_hoverCursorPos = cursorF;
            startHoverAnimation();
            const QRect r = visualRect(idx);
            if (!r.isEmpty()) {
                viewport()->update(r.adjusted(-4, -4, 4, 4).intersected(viewport()->rect()));
            }
        } else {
            const QPointF prevPos = m_cardCursorPos.value(pIdx, cursorF);
            if ((cursorF - prevPos).manhattanLength() >= 2.0) {
                m_cardCursorPos.insert(pIdx, cursorF);
                m_hoverCursorPos = cursorF;
                const QRect r = visualRect(idx);
                if (!r.isEmpty()) {
                    viewport()->update(r.adjusted(-4, -4, 4, 4).intersected(viewport()->rect()));
                }
            }
        }
    } else if (m_hoveredIndex.isValid()) {
        m_hoveredIndex = QPersistentModelIndex();
        startHoverAnimation();
    }
}

void InstanceView::tickHoverAnimation()
{
    if (!viewport() || !viewport()->isVisible()) {
        clearCardHoverState(true);
        return;
    }

    const qreal dt = m_hoverFrameClock.isValid() ? qBound<qreal>(0.004, m_hoverFrameClock.restart() / 1000.0, 0.050) : 0.016;
    constexpr qreal kFadeInSec = 0.135;
    constexpr qreal kFadeOutSec = 0.190;

    QRegion dirtyRegion;
    bool anyActive = false;

    // 1. Empty-state Welcome card hover fade
    const qreal welcomeTarget = (model() && model()->rowCount() == 0 && m_welcomeHovered) ? 1.0 : 0.0;
    const qreal prevWelcome = m_welcomeHoverAlpha;
    if (welcomeTarget > m_welcomeHoverAlpha) {
        m_welcomeHoverAlpha = qMin<qreal>(1.0, m_welcomeHoverAlpha + dt / kFadeInSec);
    } else if (welcomeTarget < m_welcomeHoverAlpha) {
        m_welcomeHoverAlpha = qMax<qreal>(0.0, m_welcomeHoverAlpha - dt / kFadeOutSec);
    }
    if (qAbs(m_welcomeHoverAlpha - prevWelcome) > 0.0005 && !m_lastWelcomeRect.isEmpty()) {
        dirtyRegion += m_lastWelcomeRect.adjusted(-6, -6, 6, 6);
    }
    if (qAbs(m_welcomeHoverAlpha - welcomeTarget) > 0.001) {
        anyActive = true;
    } else {
        m_welcomeHoverAlpha = welcomeTarget;
    }

    // 2. Per-card liquid hover fade (strictly localized dirty rects)
    if (!model() || model()->rowCount() == 0) {
        m_cardHoverAlpha.clear();
        m_cardCursorPos.clear();
        m_hoveredIndex = QPersistentModelIndex();
    } else {
        auto it = m_cardHoverAlpha.begin();
        while (it != m_cardHoverAlpha.end()) {
            const QPersistentModelIndex key = it.key();
            if (!key.isValid() || isIndexHidden(key)) {
                m_cardCursorPos.remove(key);
                it = m_cardHoverAlpha.erase(it);
                continue;
            }
            const bool isHovered = (key == m_hoveredIndex);
            const qreal target = isHovered ? 1.0 : 0.0;
            const qreal prevVal = it.value();
            qreal nextVal = prevVal;
            if (isHovered) {
                nextVal = qMin<qreal>(1.0, prevVal + dt / kFadeInSec);
            } else {
                nextVal = qMax<qreal>(0.0, prevVal - dt / kFadeOutSec);
            }

            if (qAbs(nextVal - prevVal) > 0.0005) {
                const QRect r = visualRect(key);
                if (!r.isEmpty()) {
                    dirtyRegion += r.adjusted(-4, -4, 4, 4);
                }
            }

            if (!isHovered && nextVal <= 0.001) {
                m_cardCursorPos.remove(key);
                it = m_cardHoverAlpha.erase(it);
            } else {
                it.value() = nextVal;
                if (qAbs(nextVal - target) > 0.001) {
                    anyActive = true;
                }
                ++it;
            }
        }
    }

    if (!dirtyRegion.isEmpty()) {
        const QRegion clipped = dirtyRegion.intersected(viewport()->rect());
        if (!clipped.isEmpty()) {
            viewport()->update(clipped);
        }
    }

    if (!anyActive && m_hoverAnimTimer) {
        m_hoverAnimTimer->stop();
    }
}

bool InstanceView::viewportEvent(QEvent* event)
{
    if (event) {
        switch (event->type()) {
            case QEvent::HoverEnter:
            case QEvent::HoverMove:
                updateCardHoverState(viewport()->mapFromGlobal(QCursor::pos()));
                break;
            case QEvent::HoverLeave:
            case QEvent::Leave:
                clearCardHoverState(false);
                break;
            case QEvent::Hide:
                clearCardHoverState(true);
                break;
            default:
                break;
        }
    }
    return QAbstractItemView::viewportEvent(event);
}

void InstanceView::changeEvent(QEvent* event)
{
    if (event && event->type() == QEvent::ActivationChange && !isActiveWindow()) {
        clearCardHoverState(false);
    }
    QAbstractItemView::changeEvent(event);
}

void InstanceView::setModel(QAbstractItemModel* model)
{
    QAbstractItemView::setModel(model);
    connect(model, &QAbstractItemModel::modelReset, this, &InstanceView::modelReset);
    connect(model, &QAbstractItemModel::rowsRemoved, this, &InstanceView::rowsRemoved);
}

void InstanceView::dataChanged([[maybe_unused]] const QModelIndex& topLeft,
                               [[maybe_unused]] const QModelIndex& bottomRight,
                               [[maybe_unused]] const QList<int>& roles)
{
    scheduleDelayedItemsLayout();
}
void InstanceView::rowsInserted([[maybe_unused]] const QModelIndex& parent, [[maybe_unused]] int start, [[maybe_unused]] int end)
{
    scheduleDelayedItemsLayout();
}

void InstanceView::rowsAboutToBeRemoved([[maybe_unused]] const QModelIndex& parent, [[maybe_unused]] int start, [[maybe_unused]] int end)
{
    scheduleDelayedItemsLayout();
}

void InstanceView::modelReset()
{
    clearCardHoverState(true);
    scheduleDelayedItemsLayout();
}

void InstanceView::rowsRemoved()
{
    pruneInvalidHoverEntries();
    scheduleDelayedItemsLayout();
}

void InstanceView::currentChanged(const QModelIndex& current, const QModelIndex& previous)
{
    QAbstractItemView::currentChanged(current, previous);
#ifndef QT_NO_ACCESSIBILITY
    if (QAccessible::isActive() && current.isValid()) {
        QAccessibleEvent event(this, QAccessible::Focus);
        event.setChild(current.row());
        QAccessible::updateAccessibility(&event);
    }
#endif /* !QT_NO_ACCESSIBILITY */
}

class LocaleString : public QString {
   public:
    LocaleString(const char* s) : QString(s) {}
    LocaleString(const QString& s) : QString(s) {}
};

inline bool operator<(const LocaleString& lhs, const LocaleString& rhs)
{
    return (QString::localeAwareCompare(lhs, rhs) < 0);
}

void InstanceView::updateScrollbar()
{
    int previousScroll = verticalScrollBar()->value();
    if (m_groups.isEmpty()) {
        verticalScrollBar()->setRange(0, 0);
    } else {
        int totalHeight = 0;
        // top margin
        totalHeight += m_categoryMargin;
        int itemScroll = 0;
        for (auto category : m_groups) {
            category->m_verticalPosition = totalHeight;
            totalHeight += category->totalHeight() + m_categoryMargin;
            if (!itemScroll && category->contentHeight() != 0 && category->numRows() > 0) {
                itemScroll = category->contentHeight() / category->numRows();
            }
        }
        // do not divide by zero
        if (itemScroll == 0)
            itemScroll = 96;

        totalHeight += m_bottomMargin;
        const int viewHeight = viewport() ? viewport()->height() : height();
        verticalScrollBar()->setSingleStep(itemScroll);
        const int rowsPerPage = qMax(viewHeight / itemScroll, 1);
        verticalScrollBar()->setPageStep(rowsPerPage * itemScroll);

        verticalScrollBar()->setRange(0, qMax(0, totalHeight - viewHeight));
    }

    verticalScrollBar()->setValue(qMin(previousScroll, verticalScrollBar()->maximum()));
}

void InstanceView::updateGeometries()
{
    m_geometryCache.clear();
    if (!model()) {
        return;
    }

    m_currentItemsPerRow = calculateItemsPerRow();

    QMap<LocaleString, VisualGroup*> cats;

    for (int i = 0; i < model()->rowCount(); ++i) {
        const QString groupName = model()->index(i, 0).data(InstanceViewRoles::GroupRole).toString();
        if (!cats.contains(groupName)) {
            VisualGroup* old = this->category(groupName);
            if (old) {
                auto cat = new VisualGroup(old);
                cats.insert(groupName, cat);
                cat->update();
            } else {
                auto cat = new VisualGroup(groupName, this);
                if (m_fVisibility) {
                    cat->collapsed = m_fVisibility(groupName);
                }
                cats.insert(groupName, cat);
                cat->update();
            }
        }
    }

    qDeleteAll(m_groups);
    m_groups = cats.values();
    updateScrollbar();
    viewport()->update();
}

bool InstanceView::isIndexHidden(const QModelIndex& index) const
{
    VisualGroup* cat = category(index);
    if (cat) {
        return cat->collapsed;
    } else {
        return false;
    }
}

VisualGroup* InstanceView::category(const QModelIndex& index) const
{
    return category(index.data(InstanceViewRoles::GroupRole).toString());
}

VisualGroup* InstanceView::category(const QString& cat) const
{
    for (auto group : m_groups) {
        if (group->text == cat) {
            return group;
        }
    }
    return nullptr;
}

VisualGroup* InstanceView::categoryAt(const QPoint& pos, VisualGroup::HitResults& result) const
{
    for (auto group : m_groups) {
        result = group->hitScan(pos);
        if (result != VisualGroup::NoHit) {
            return group;
        }
    }
    result = VisualGroup::NoHit;
    return nullptr;
}

QString InstanceView::groupNameAt(const QPoint& point)
{
    executeDelayedItemsLayout();

    VisualGroup::HitResults hitResult;
    auto group = categoryAt(point + offset(), hitResult);
    if (group && (hitResult & (VisualGroup::HeaderHit | VisualGroup::BodyHit))) {
        return group->text;
    }
    return QString();
}

int InstanceView::calculateItemsPerRow() const
{
    return qMax(1, qFloor((qreal)(contentWidth() + m_spacing) / (qreal)(itemWidth() + m_spacing)));
}

int InstanceView::contentWidth() const
{
    const int w = viewport() ? viewport()->width() : width();
    return qMax(1, w - m_leftMargin - m_rightMargin);
}

int InstanceView::itemWidth() const
{
    return m_itemWidth;
}

void InstanceView::mousePressEvent(QMouseEvent* event)
{
    executeDelayedItemsLayout();

    QPoint visualPos = event->pos();
    QPoint geometryPos = event->pos() + offset();

    QPersistentModelIndex index = indexAt(visualPos);

    m_pressedIndex = index;
    m_pressedAlreadySelected = selectionModel()->isSelected(m_pressedIndex);
    m_pressedPosition = geometryPos;

    if (event->button() == Qt::LeftButton) {
        VisualGroup::HitResults hitResult;
        m_pressedCategory = categoryAt(geometryPos, hitResult);
        if (m_pressedCategory && hitResult & VisualGroup::CheckboxHit) {
            setState(m_pressedCategory->collapsed ? ExpandingState : CollapsingState);
            event->accept();
            return;
        }
    }

    if (index.isValid() && (index.flags() & Qt::ItemIsEnabled)) {
        if (index != currentIndex()) {
            m_currentCursorColumn = -1;
        }
        bool autoScroll = hasAutoScroll();
        setAutoScroll(false);
        selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);

        setAutoScroll(autoScroll);
        QRect rect(visualPos, visualPos);
        setSelection(rect, QItemSelectionModel::ClearAndSelect);

        emit pressed(index);
    } else {
        selectionModel()->select(QModelIndex(), QItemSelectionModel::Select);
    }
}

void InstanceView::mouseMoveEvent(QMouseEvent* event)
{
    executeDelayedItemsLayout();

    QPoint topLeft;
    QPoint visualPos = event->pos();
    QPoint geometryPos = event->pos() + offset();

    if (state() == ExpandingState || state() == CollapsingState) {
        return;
    }

    if (state() == DraggingState) {
        topLeft = m_pressedPosition - offset();
        if ((topLeft - event->pos()).manhattanLength() > QApplication::startDragDistance()) {
            m_pressedIndex = QModelIndex();
            startDrag(model()->supportedDragActions());
            setState(NoState);
            stopAutoScroll();
        }
        return;
    }

    if (selectionMode() != SingleSelection) {
        topLeft = m_pressedPosition - offset();
    } else {
        topLeft = geometryPos;
    }

    if (m_pressedIndex.isValid() && (state() != DragSelectingState) && (event->buttons() != Qt::NoButton) && !selectedIndexes().isEmpty()) {
        setState(DraggingState);
        return;
    }

    if ((event->buttons() & Qt::LeftButton) && selectionModel()) {
        setState(DragSelectingState);

        setSelection(QRect(visualPos, visualPos), QItemSelectionModel::ClearAndSelect);
        QModelIndex index = indexAt(visualPos);

        if (index.isValid() && (index != selectionModel()->currentIndex()) && (index.flags() & Qt::ItemIsEnabled)) {
            selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
        }
    }
}

void InstanceView::mouseReleaseEvent(QMouseEvent* event)
{
    executeDelayedItemsLayout();

    QPoint visualPos = event->pos();
    QPoint geometryPos = event->pos() + offset();
    QPersistentModelIndex index = indexAt(visualPos);

    VisualGroup::HitResults hitResult;

    if (event->button() == Qt::LeftButton && m_pressedCategory != nullptr && m_pressedCategory == categoryAt(geometryPos, hitResult)) {
        if (state() == ExpandingState) {
            m_pressedCategory->collapsed = false;
            emit groupStateChanged(m_pressedCategory->text, false);

            updateGeometries();
            viewport()->update();
            event->accept();
            m_pressedCategory = nullptr;
            setState(NoState);
            return;
        } else if (state() == CollapsingState) {
            m_pressedCategory->collapsed = true;
            emit groupStateChanged(m_pressedCategory->text, true);

            updateGeometries();
            viewport()->update();
            event->accept();
            m_pressedCategory = nullptr;
            setState(NoState);
            return;
        }
    }

    m_ctrlDragSelectionFlag = QItemSelectionModel::NoUpdate;

    setState(NoState);

    if (index == m_pressedIndex && index.isValid()) {
        if (event->button() == Qt::LeftButton) {
            emit clicked(index);
        }
        QStyleOptionViewItem option;
        initViewItemOption(&option);
        if (m_pressedAlreadySelected) {
            option.state |= QStyle::State_Selected;
        }
        if ((model()->flags(index) & Qt::ItemIsEnabled) &&
            style()->styleHint(QStyle::SH_ItemView_ActivateItemOnSingleClick, &option, this)) {
            emit activated(index);
        }
    }
}

void InstanceView::mouseDoubleClickEvent(QMouseEvent* event)
{
    executeDelayedItemsLayout();

    QModelIndex index = indexAt(event->pos());
    if (!index.isValid() || !(index.flags() & Qt::ItemIsEnabled) || (m_pressedIndex != index)) {
        QMouseEvent me(QEvent::MouseButtonPress, event->position(), event->scenePosition(), event->globalPosition(), event->button(),
                       event->buttons(), event->modifiers());
        mousePressEvent(&me);
        return;
    }
    QPersistentModelIndex persistent = index;
    emit doubleClicked(persistent);

    QStyleOptionViewItem option;
    initViewItemOption(&option);
    if ((model()->flags(index) & Qt::ItemIsEnabled) && !style()->styleHint(QStyle::SH_ItemView_ActivateItemOnSingleClick, &option, this)) {
        emit activated(index);
    }
}

void InstanceView::setPaintCat(bool visible)
{
    if (m_cat) {
        disconnect(m_cat, &CatPainter::updateFrame, this, nullptr);
        delete m_cat;
        m_cat = nullptr;
    }
    if (visible) {
        m_cat = new CatPainter(APPLICATION->themeManager()->getCatPack(), this);
        connect(m_cat, &CatPainter::updateFrame, this, [this] { viewport()->update(); });
    }
}

void InstanceView::paintEvent(QPaintEvent* event)
{
    executeDelayedItemsLayout();

    if (!model()) {
        return;
    }

    const QRect dirtyPaintRect = event ? event->rect() : viewport()->rect();
    QPainter painter(this->viewport());

    if (m_cat) {
        m_cat->paint(&painter, this->viewport()->rect());
    }

    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.widget = this;

    if (model()->rowCount() == 0) {
        painter.save();
        QString emptyString = tr("Welcome!") + "\n" + tr("Click \"Add Instance\" to get started.");

        painter.setRenderHint(QPainter::Antialiasing, true);
        QFont font("sans", 20);
        font.setBold(true);

        QRect bounds = viewport()->geometry();
        bounds.moveTop(0);
        auto innerBounds = bounds;
        innerBounds.adjust(24, 24, -24, -24);

        painter.setFont(font);
        auto fontMetrics = painter.fontMetrics();
        auto textRect = fontMetrics.boundingRect(innerBounds, Qt::AlignHCenter | Qt::TextWordWrap, emptyString);
        textRect.moveCenter(bounds.center());

        auto wrapRect = textRect.adjusted(-28, -20, 28, 20);
        m_lastWelcomeRect = wrapRect;

        if (!dirtyPaintRect.intersects(wrapRect.adjusted(-6, -6, 6, 6))) {
            painter.restore();
            return;
        }

        const QRectF glassRect(wrapRect);
        const qreal h = qBound<qreal>(0.0, m_welcomeHoverAlpha, 1.0);
        const qreal eh = 1.0 - (1.0 - h) * (1.0 - h);

        // Subtle emerald outer glow (intensifies smoothly on hover)
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor(46, 204, 113, qRound(68 + 34 * eh)), 3.0));
        painter.drawRoundedRect(glassRect, 17.0, 17.0);

        // Clip and blit cached frosted blur behind Welcome card
        QPainterPath clipPath;
        clipPath.addRoundedRect(glassRect, 16.0, 16.0);
        painter.save();
        painter.setClipPath(clipPath);

        if (QWidget* win = window()) {
            const QVariant v = win->property("auraGlassPixmap");
            if (v.isValid()) {
                const QPixmap blurredBg = v.value<QPixmap>();
                if (!blurredBg.isNull()) {
                    const QPoint offset = viewport()->mapTo(win, QPoint(0, 0));
                    painter.drawPixmap(glassRect, blurredBg, glassRect.translated(offset));
                }
            }
        }

        // Liquid dark-glass tint + curved upper meniscus sheen + bottom aurora bounce
        QLinearGradient bg(glassRect.topLeft(), glassRect.bottomLeft());
        bg.setColorAt(0.0, QColor(18, 34, 46, 144));
        bg.setColorAt(0.5, QColor(11, 21, 30, 164));
        bg.setColorAt(1.0, QColor(8, 16, 24, 186));
        painter.fillRect(glassRect, bg);

        const qreal sheenH = qMin(glassRect.height() * 0.45, 56.0);
        QLinearGradient sheen(glassRect.topLeft(), QPointF(glassRect.left(), glassRect.top() + sheenH));
        sheen.setColorAt(0.0, QColor(255, 255, 255, qRound(38 + 16 * eh)));
        sheen.setColorAt(0.45, QColor(220, 255, 242, qRound(12 + 8 * eh)));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.fillRect(QRectF(glassRect.left(), glassRect.top(), glassRect.width(), sheenH), sheen);

        const qreal bounceH = 20.0;
        QLinearGradient bounce(QPointF(glassRect.left(), glassRect.bottom() - bounceH), glassRect.bottomLeft());
        bounce.setColorAt(0.0, QColor(110, 248, 180, 0));
        bounce.setColorAt(1.0, QColor(110, 248, 180, qRound(18 + 16 * eh)));
        painter.fillRect(QRectF(glassRect.left(), glassRect.bottom() - bounceH, glassRect.width(), bounceH), bounce);

        // Live interactive caustic light gliding inside the Welcome glass card
        if (eh > 0.01) {
            QRadialGradient caustic(m_hoverCursorPos, 130.0);
            caustic.setColorAt(0.0, QColor(235, 255, 248, qRound(52 * eh)));
            caustic.setColorAt(0.42, QColor(120, 250, 195, qRound(22 * eh)));
            caustic.setColorAt(1.0, QColor(120, 250, 195, 0));
            painter.fillRect(glassRect, caustic);
        }
        painter.restore();

        // Dual-pass directional specular rim + cursor-reactive rim light catch
        painter.setBrush(Qt::NoBrush);
        QLinearGradient outerRim(glassRect.topLeft(), glassRect.bottomRight());
        outerRim.setColorAt(0.0, QColor(225, 255, 244, qRound(185 + 45 * eh)));
        outerRim.setColorAt(0.5, QColor(110, 248, 180, qRound(140 + 40 * eh)));
        outerRim.setColorAt(1.0, QColor(185, 255, 224, qRound(155 + 35 * eh)));
        painter.setPen(QPen(QBrush(outerRim), 1.5));
        painter.drawRoundedRect(glassRect, 16.0, 16.0);

        painter.setPen(QPen(QColor(255, 255, 255, qRound(42 + 18 * eh)), 1.0));
        painter.drawRoundedRect(glassRect.adjusted(1.5, 1.5, -1.5, -1.5), 14.5, 14.5);

        if (eh > 0.01) {
            QRadialGradient rimCatch(m_hoverCursorPos, 120.0);
            rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(225 * eh)));
            rimCatch.setColorAt(0.48, QColor(155, 255, 218, qRound(115 * eh)));
            rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
            painter.setPen(QPen(QBrush(rimCatch), 1.65));
            painter.drawRoundedRect(glassRect, 16.0, 16.0);
        }

        painter.setPen(QColor(236, 248, 242));
        painter.drawText(textRect, Qt::AlignHCenter | Qt::TextWordWrap, emptyString);

        painter.restore();
        return;
    }

    int wpWidth = viewport()->width();
    option.rect.setWidth(wpWidth);
    for (auto* category : m_groups) {
        int y = category->verticalPosition();
        y -= verticalOffset();
        QRect backup = option.rect;
        int height = category->totalHeight();
        option.rect.setTop(y);
        option.rect.setHeight(height);
        option.rect.setLeft(m_leftMargin);
        option.rect.setRight(wpWidth - m_rightMargin);
        if (option.rect.intersects(dirtyPaintRect)) {
            category->drawHeader(&painter, option);
        }
        option.rect = backup;
    }

    const QStyle::State baseState = option.state;

    for (int i = 0; i < model()->rowCount(); ++i) {
        const QModelIndex index = model()->index(i, 0);
        if (isIndexHidden(index)) {
            continue;
        }
        option.rect = visualRect(index);
        if (!option.rect.intersects(dirtyPaintRect)) {
            continue;
        }

        Qt::ItemFlags flags = index.flags();
        option.features |= QStyleOptionViewItem::WrapText;
        option.state = baseState;

        if ((flags & Qt::ItemIsSelectable) && selectionModel()->isSelected(index)) {
            option.state |= QStyle::State_Selected;
        } else {
            option.state &= ~QStyle::State_Selected;
        }
        if (index == currentIndex()) {
            option.state |= QStyle::State_HasFocus;
        } else {
            option.state &= ~QStyle::State_HasFocus;
        }
        if (!(flags & Qt::ItemIsEnabled)) {
            option.state &= ~QStyle::State_Enabled;
        }
        if (index == m_hoveredIndex || cardHoverProgress(index) > 0.01) {
            option.state |= QStyle::State_MouseOver;
        } else {
            option.state &= ~QStyle::State_MouseOver;
        }
        itemDelegate()->paint(&painter, option, index);
    }
}

void InstanceView::resizeEvent([[maybe_unused]] QResizeEvent* event)
{
    int newItemsPerRow = calculateItemsPerRow();
    if (newItemsPerRow != m_currentItemsPerRow) {
        m_currentCursorColumn = -1;
        m_currentItemsPerRow = newItemsPerRow;
        updateGeometries();
    } else {
        updateScrollbar();
    }
}

void InstanceView::dragEnterEvent(QDragEnterEvent* event)
{
    executeDelayedItemsLayout();

    if (!isDragEventAccepted(event)) {
        return;
    }
    m_lastDragPosition = event->position().toPoint() + offset();
    viewport()->update();
    event->accept();
}

void InstanceView::dragMoveEvent(QDragMoveEvent* event)
{
    executeDelayedItemsLayout();

    if (!isDragEventAccepted(event)) {
        return;
    }
    m_lastDragPosition = event->position().toPoint() + offset();
    viewport()->update();
    event->accept();
}

void InstanceView::dragLeaveEvent([[maybe_unused]] QDragLeaveEvent* event)
{
    executeDelayedItemsLayout();

    m_lastDragPosition = QPoint();
    viewport()->update();
}

void InstanceView::dropEvent(QDropEvent* event)
{
    executeDelayedItemsLayout();

    m_lastDragPosition = QPoint();

    stopAutoScroll();
    setState(NoState);

    auto mimedata = event->mimeData();

    if (event->source() == this) {
        if (event->possibleActions() & Qt::MoveAction) {
            std::pair<VisualGroup*, VisualGroup::HitResults> dropPos = rowDropPos(event->position().toPoint());
            const VisualGroup* group = dropPos.first;
            auto hitResult = dropPos.second;

            if (hitResult == VisualGroup::HitResult::NoHit) {
                viewport()->update();
                return;
            }
            auto instanceId = QString::fromUtf8(mimedata->data("application/x-instanceid"));
            auto instanceList = APPLICATION->instances();
            instanceList->setInstanceGroup(instanceId, group->text);
            event->setDropAction(Qt::MoveAction);
            event->accept();

            updateGeometries();
            viewport()->update();
        }
        return;
    }

    if (!mimedata) {
        return;
    }

    if (mimedata->hasUrls()) {
        auto urls = mimedata->urls();
        event->accept();
        emit droppedURLs(urls);
    }
}

void InstanceView::startDrag(Qt::DropActions supportedActions)
{
    clearCardHoverState(true);
    executeDelayedItemsLayout();

    QModelIndexList indexes = selectionModel()->selectedIndexes();
    if (indexes.count() == 0)
        return;

    QMimeData* mimeData = model()->mimeData(indexes);
    if (!mimeData) {
        return;
    }
    QRect rect;
    QPixmap pixmap = renderToPixmap(indexes, &rect);
    QDrag* drag = new QDrag(this);
    drag->setPixmap(pixmap);
    drag->setMimeData(mimeData);
    drag->setHotSpot(m_pressedPosition - rect.topLeft());
    Qt::DropAction defaultDropAction = Qt::IgnoreAction;
    if (this->defaultDropAction() != Qt::IgnoreAction && (supportedActions & this->defaultDropAction())) {
        defaultDropAction = this->defaultDropAction();
    }
    drag->exec(supportedActions, defaultDropAction);
}

QRect InstanceView::visualRect(const QModelIndex& index) const
{
    const_cast<InstanceView*>(this)->executeDelayedItemsLayout();

    return geometryRect(index).translated(-offset());
}

QRect InstanceView::geometryRect(const QModelIndex& index) const
{
    const_cast<InstanceView*>(this)->executeDelayedItemsLayout();

    if (!index.isValid() || isIndexHidden(index) || index.column() > 0) {
        return QRect();
    }

    int row = index.row();
    if (m_geometryCache.contains(row)) {
        return *m_geometryCache[row];
    }

    const VisualGroup* cat = category(index);
    if (!cat) {
        return QRect();
    }
    QPair<int, int> pos = cat->positionOf(index);
    int x = pos.first;

    QStyleOptionViewItem option;
    initViewItemOption(&option);

    constexpr int headerGap = 8;
    const QSize hint = itemDelegate()->sizeHint(option, index);
    const int uniformHeight = qMax(hint.height(), cat->rowHeightOf(index));

    QRect out;
    out.setTop(cat->verticalPosition() + cat->headerHeight() + headerGap + cat->rowTopOf(index));
    out.setLeft(m_leftMargin + x * (itemWidth() + m_spacing));
    out.setSize(QSize(itemWidth(), uniformHeight));
    m_geometryCache.insert(row, new QRect(out));
    return out;
}

QModelIndex InstanceView::indexAt(const QPoint& point) const
{
    const_cast<InstanceView*>(this)->executeDelayedItemsLayout();

    for (int i = 0; i < model()->rowCount(); ++i) {
        QModelIndex index = model()->index(i, 0);
        if (visualRect(index).contains(point)) {
            return index;
        }
    }
    return QModelIndex();
}

void InstanceView::setSelection(const QRect& rect, const QItemSelectionModel::SelectionFlags commands)
{
    executeDelayedItemsLayout();

    for (int i = 0; i < model()->rowCount(); ++i) {
        QModelIndex index = model()->index(i, 0);
        QRect itemRect = visualRect(index);
        if (itemRect.intersects(rect)) {
            selectionModel()->select(index, commands);
            viewport()->update(itemRect);
        }
    }
}

QPixmap InstanceView::renderToPixmap(const QModelIndexList& indices, QRect* r) const
{
    Q_ASSERT(r);
    auto paintPairs = draggablePaintPairs(indices, r);
    if (paintPairs.isEmpty()) {
        return QPixmap();
    }
    QPixmap pixmap(r->size());
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.state |= QStyle::State_Selected;
    for (int j = 0; j < paintPairs.count(); ++j) {
        option.rect = paintPairs.at(j).first.translated(-r->topLeft());
        const QModelIndex& current = paintPairs.at(j).second;
        itemDelegate()->paint(&painter, option, current);
    }
    return pixmap;
}

QList<std::pair<QRect, QModelIndex>> InstanceView::draggablePaintPairs(const QModelIndexList& indices, QRect* r) const
{
    Q_ASSERT(r);
    QRect& rect = *r;
    QList<std::pair<QRect, QModelIndex>> ret;
    for (int i = 0; i < indices.count(); ++i) {
        const QModelIndex& index = indices.at(i);
        const QRect current = geometryRect(index);
        ret += std::make_pair(current, index);
        rect |= current;
    }
    return ret;
}

bool InstanceView::isDragEventAccepted([[maybe_unused]] QDropEvent* event)
{
    return true;
}

std::pair<VisualGroup*, VisualGroup::HitResults> InstanceView::rowDropPos(const QPoint& pos)
{
    VisualGroup::HitResults hitResult;
    auto group = categoryAt(pos + offset(), hitResult);
    return std::make_pair(group, hitResult);
}

QPoint InstanceView::offset() const
{
    return QPoint(horizontalOffset(), verticalOffset());
}

QRegion InstanceView::visualRegionForSelection(const QItemSelection& selection) const
{
    QRegion region;
    for (auto& range : selection) {
        int start_row = range.top();
        int end_row = range.bottom();
        for (int row = start_row; row <= end_row; ++row) {
            int start_column = range.left();
            int end_column = range.right();
            for (int column = start_column; column <= end_column; ++column) {
                QModelIndex index = model()->index(row, column, rootIndex());
                region += visualRect(index);
            }
        }
    }
    return region;
}

QModelIndex InstanceView::moveCursor(QAbstractItemView::CursorAction cursorAction, Qt::KeyboardModifiers modifiers)
{
    auto current = currentIndex();
    if (!current.isValid()) {
        return current;
    }
    auto cat = category(current);
    int group_index = m_groups.indexOf(cat);
    if (group_index < 0)
        return current;

    QPair<int, int> pos = cat->positionOf(current);
    int column = pos.first;
    int row = pos.second;
    if (m_currentCursorColumn < 0) {
        m_currentCursorColumn = column;
    }
    switch (cursorAction) {
        case MoveUp: {
            if (row == 0) {
                int prevGroupIndex = group_index - 1;
                while (prevGroupIndex >= 0) {
                    auto prevGroup = m_groups[prevGroupIndex];
                    if (prevGroup->collapsed) {
                        prevGroupIndex--;
                        continue;
                    }
                    int newRow = prevGroup->numRows() - 1;
                    int newRowSize = prevGroup->rows[newRow].size();
                    int newColumn = m_currentCursorColumn;
                    if (m_currentCursorColumn >= newRowSize) {
                        newColumn = newRowSize - 1;
                    }
                    return prevGroup->rows[newRow][newColumn];
                }
            } else {
                int newRow = row - 1;
                int newRowSize = cat->rows[newRow].size();
                int newColumn = m_currentCursorColumn;
                if (m_currentCursorColumn >= newRowSize) {
                    newColumn = newRowSize - 1;
                }
                return cat->rows[newRow][newColumn];
            }
            return current;
        }
        case MoveDown: {
            if (row == cat->rows.size() - 1) {
                int nextGroupIndex = group_index + 1;
                while (nextGroupIndex < m_groups.size()) {
                    auto nextGroup = m_groups[nextGroupIndex];
                    if (nextGroup->collapsed) {
                        nextGroupIndex++;
                        continue;
                    }
                    int newRowSize = nextGroup->rows[0].size();
                    int newColumn = m_currentCursorColumn;
                    if (m_currentCursorColumn >= newRowSize) {
                        newColumn = newRowSize - 1;
                    }
                    return nextGroup->rows[0][newColumn];
                }
            } else {
                int newRow = row + 1;
                int newRowSize = cat->rows[newRow].size();
                int newColumn = m_currentCursorColumn;
                if (m_currentCursorColumn >= newRowSize) {
                    newColumn = newRowSize - 1;
                }
                return cat->rows[newRow][newColumn];
            }
            return current;
        }
        case MoveLeft: {
            if (column > 0) {
                m_currentCursorColumn = column - 1;
                return cat->rows[row][column - 1];
            } else if (row > 0) {
                row -= 1;
                int newRowSize = cat->rows[row].size();
                m_currentCursorColumn = newRowSize - 1;
                return cat->rows[row][m_currentCursorColumn];
            } else {
                int prevGroupIndex = group_index - 1;
                while (prevGroupIndex >= 0) {
                    auto prevGroup = m_groups[prevGroupIndex];
                    if (prevGroup->collapsed) {
                        prevGroupIndex--;
                        continue;
                    }
                    int lastRow = prevGroup->numRows() - 1;
                    int lastCol = prevGroup->rows[lastRow].size() - 1;
                    m_currentCursorColumn = lastCol;
                    return prevGroup->rows[lastRow][lastCol];
                }
            }
            return current;
        }
        case MoveRight: {
            if (column < cat->rows[row].size() - 1) {
                m_currentCursorColumn = column + 1;
                return cat->rows[row][column + 1];
            } else if (row < cat->rows.size() - 1) {
                row += 1;
                m_currentCursorColumn = 0;
                return cat->rows[row][m_currentCursorColumn];
            } else {
                int nextGroupIndex = group_index + 1;
                while (nextGroupIndex < m_groups.size()) {
                    auto nextGroup = m_groups[nextGroupIndex];
                    if (nextGroup->collapsed) {
                        nextGroupIndex++;
                        continue;
                    }
                    m_currentCursorColumn = 0;
                    return nextGroup->rows[0][0];
                }
            }
            return current;
        }
        case MoveHome: {
            m_currentCursorColumn = 0;
            return cat->rows[row][0];
        }
        case MoveEnd: {
            auto last = cat->rows[row].size() - 1;
            m_currentCursorColumn = last;
            return cat->rows[row][last];
        }
        default:
            break;
    }
    return current;
}

int InstanceView::horizontalOffset() const
{
    return horizontalScrollBar()->value();
}

int InstanceView::verticalOffset() const
{
    return verticalScrollBar()->value();
}

void InstanceView::scrollContentsBy(int dx, int dy)
{
    scrollDirtyRegion(dx, dy);
    viewport()->scroll(dx, dy);
    if (viewport()->underMouse()) {
        updateCardHoverState(viewport()->mapFromGlobal(QCursor::pos()));
    }
}

void InstanceView::scrollTo(const QModelIndex& index, ScrollHint hint)
{
    if (!index.isValid())
        return;

    const QRect rect = visualRect(index);
    if (hint == EnsureVisible && viewport()->rect().contains(rect)) {
        viewport()->update(rect);
        return;
    }

    verticalScrollBar()->setValue(verticalScrollToValue(index, rect, hint));
}

int InstanceView::verticalScrollToValue([[maybe_unused]] const QModelIndex& index, const QRect& rect, QListView::ScrollHint hint) const
{
    const QRect area = viewport()->rect();
    const bool above = (hint == QListView::EnsureVisible && rect.top() < area.top());
    const bool below = (hint == QListView::EnsureVisible && rect.bottom() > area.bottom());

    int verticalValue = verticalScrollBar()->value();
    QRect adjusted = rect.adjusted(-spacing(), -spacing(), spacing(), spacing());
    if (hint == QListView::PositionAtTop || above)
        verticalValue += adjusted.top();
    else if (hint == QListView::PositionAtBottom || below)
        verticalValue += qMin(adjusted.top(), adjusted.bottom() - area.height() + 1);
    else if (hint == QListView::PositionAtCenter)
        verticalValue += adjusted.top() - ((area.height() - adjusted.height()) / 2);
    return verticalValue;
}