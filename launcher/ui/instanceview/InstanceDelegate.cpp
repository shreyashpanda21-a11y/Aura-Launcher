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

#include "InstanceDelegate.h"
#include <QAbstractScrollArea>
#include <QApplication>
#include <QDebug>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "InstanceView.h"

namespace {
constexpr int kCardWidth = 148;
constexpr int kIconSize = 84;
constexpr int kCardPadding = 10;
constexpr int kIconTextGap = 8;
constexpr int kCardRadius = 14;

QColor blendColor(const QColor& a, const QColor& b, qreal t)
{
    const qreal k = qBound<qreal>(0.0, t, 1.0);
    return QColor(qRound(a.red() + (b.red() - a.red()) * k),
                  qRound(a.green() + (b.green() - a.green()) * k),
                  qRound(a.blue() + (b.blue() - a.blue()) * k),
                  qRound(a.alpha() + (b.alpha() - a.alpha()) * k));
}

void drawLiquidGlassCard(QPainter* painter,
                         const QStyleOptionViewItem& option,
                         const QRect& rect,
                         qreal hoverT,
                         const QPointF& cursorPos,
                         bool hasCursorPos)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF cardRect = QRectF(rect).adjusted(2.0, 2.0, -2.0, -2.0);
    const bool selected = (option.state & QStyle::State_Selected);
    const qreal h = qBound<qreal>(0.0, hoverT, 1.0);
    const qreal eh = 1.0 - (1.0 - h) * (1.0 - h);  // Smooth OutQuad ease

    // 1. Subtle outer glow halo (emerald when selected, soft mint glass lift on hover)
    if (selected) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(46, 204, 113, qRound(88 + 28 * eh)), 3.0));
        painter->drawRoundedRect(cardRect, kCardRadius + 1, kCardRadius + 1);
    } else if (eh > 0.01) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(135, 250, 202, qRound(34 * eh)), 2.4));
        painter->drawRoundedRect(cardRect, kCardRadius + 0.5, kCardRadius + 0.5);
    }

    // 2. Clip to rounded card shape and blit pre-blurred cached backdrop
    QPainterPath clipPath;
    clipPath.addRoundedRect(cardRect, kCardRadius, kCardRadius);
    painter->save();
    painter->setClipPath(clipPath);

    if (option.widget) {
        if (QWidget* win = option.widget->window()) {
            const QVariant v = win->property("auraGlassPixmap");
            if (v.isValid()) {
                const QPixmap blurredBg = v.value<QPixmap>();
                if (!blurredBg.isNull()) {
                    const QWidget* sourceWidget = option.widget;
                    if (auto* scrollArea = qobject_cast<const QAbstractScrollArea*>(option.widget)) {
                        if (scrollArea->viewport()) {
                            sourceWidget = scrollArea->viewport();
                        }
                    }
                    const QPoint offset = sourceWidget->mapTo(win, QPoint(0, 0));
                    painter->drawPixmap(cardRect, blurredBg, cardRect.translated(offset));
                }
            }
        }
    }

    // 3. Liquid frosted glass body tint (smoothly transitions with hover)
    QLinearGradient bg(cardRect.topLeft(), cardRect.bottomLeft());
    if (selected) {
        bg.setColorAt(0.0, blendColor(QColor(28, 142, 95, 132), QColor(42, 176, 118, 146), eh));
        bg.setColorAt(0.55, blendColor(QColor(16, 76, 56, 158), QColor(22, 96, 70, 166), eh));
        bg.setColorAt(1.0, blendColor(QColor(10, 44, 36, 180), QColor(14, 58, 46, 184), eh));
    } else {
        bg.setColorAt(0.0, blendColor(QColor(16, 28, 39, 130), QColor(28, 48, 62, 142), eh));
        bg.setColorAt(0.52, blendColor(QColor(10, 19, 28, 152), QColor(16, 30, 42, 160), eh));
        bg.setColorAt(1.0, blendColor(QColor(8, 15, 22, 170), QColor(11, 23, 33, 178), eh));
    }
    painter->fillRect(cardRect, bg);

    // 4. Curved upper liquid glass meniscus sheen + subtle lower aurora bounce
    const qreal sheenH = qMin(cardRect.height() * 0.44, 54.0);
    QLinearGradient sheen(cardRect.topLeft(), QPointF(cardRect.left(), cardRect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, selected ? qRound(44 + 14 * eh) : qRound(28 + 22 * eh)));
    sheen.setColorAt(0.45, QColor(220, 255, 242, qRound(10 + 10 * eh)));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(cardRect.left(), cardRect.top(), cardRect.width(), sheenH), sheen);

    const qreal bounceH = qMin<qreal>(18.0, cardRect.height() * 0.22);
    QLinearGradient bounce(QPointF(cardRect.left(), cardRect.bottom() - bounceH), cardRect.bottomLeft());
    bounce.setColorAt(0.0, QColor(110, 248, 180, 0));
    bounce.setColorAt(1.0, QColor(110, 248, 180, selected ? qRound(34 + 12 * eh) : qRound(14 + 18 * eh)));
    painter->fillRect(QRectF(cardRect.left(), cardRect.bottom() - bounceH, cardRect.width(), bounceH), bounce);

    // 5. Live interactive cursor caustic light gliding across the card glass
    if (eh > 0.01 && hasCursorPos) {
        QRadialGradient caustic(cursorPos, 96.0);
        caustic.setColorAt(0.0, QColor(235, 255, 248, qRound((selected ? 52 : 58) * eh)));
        caustic.setColorAt(0.42, QColor(125, 252, 196, qRound(24 * eh)));
        caustic.setColorAt(1.0, QColor(125, 252, 196, 0));
        painter->fillRect(cardRect, caustic);
    }

    painter->restore();

    // 6. Dual-pass directional liquid glass rim + cursor-reactive rim light catch
    painter->setBrush(Qt::NoBrush);
    if (selected) {
        QLinearGradient selRim(cardRect.topLeft(), cardRect.bottomRight());
        selRim.setColorAt(0.0, QColor(215, 255, 238, 245));
        selRim.setColorAt(0.48, QColor(92, 244, 172, 238));
        selRim.setColorAt(1.0, QColor(165, 255, 214, 220));
        painter->setPen(QPen(QBrush(selRim), 1.6));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);

        QLinearGradient innerSel(cardRect.topLeft(), cardRect.bottomLeft());
        innerSel.setColorAt(0.0, QColor(255, 255, 255, qRound(66 + 18 * eh)));
        innerSel.setColorAt(0.5, QColor(255, 255, 255, 16));
        innerSel.setColorAt(1.0, QColor(185, 255, 225, 28));
        painter->setPen(QPen(QBrush(innerSel), 1.0));
        painter->drawRoundedRect(cardRect.adjusted(1.5, 1.5, -1.5, -1.5), kCardRadius - 1, kCardRadius - 1);
    } else {
        QLinearGradient outerRim(cardRect.topLeft(), cardRect.bottomRight());
        outerRim.setColorAt(0.0, blendColor(QColor(225, 255, 245, 96), QColor(245, 255, 250, 168), eh));
        outerRim.setColorAt(0.46, blendColor(QColor(150, 255, 212, 46), QColor(145, 255, 210, 108), eh));
        outerRim.setColorAt(1.0, blendColor(QColor(195, 255, 232, 72), QColor(210, 255, 236, 134), eh));
        painter->setPen(QPen(QBrush(outerRim), 1.05 + 0.25 * eh));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);

        QLinearGradient innerRim(cardRect.topLeft(), cardRect.bottomLeft());
        innerRim.setColorAt(0.0, QColor(255, 255, 255, qRound(38 + 22 * eh)));
        innerRim.setColorAt(0.5, QColor(255, 255, 255, 10));
        innerRim.setColorAt(1.0, QColor(185, 255, 225, 18));
        painter->setPen(QPen(QBrush(innerRim), 1.0));
        painter->drawRoundedRect(cardRect.adjusted(1.2, 1.2, -1.2, -1.2), kCardRadius - 1, kCardRadius - 1);
    }

    // Cursor-reactive refractive rim light catch right near the mouse pointer
    if (eh > 0.01 && hasCursorPos) {
        QRadialGradient rimCatch(cursorPos, 92.0);
        rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(230 * eh)));
        rimCatch.setColorAt(0.48, QColor(160, 255, 220, qRound(118 * eh)));
        rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter->setPen(QPen(QBrush(rimCatch), selected ? 1.75 : 1.45));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);
    }

    painter->restore();
}
}  // namespace

// Origin: Qt
static void viewItemTextLayout(QTextLayout& textLayout, int lineWidth, qreal& height, qreal& widthUsed)
{
    height = 0;
    widthUsed = 0;
    textLayout.beginLayout();
    while (true) {
        QTextLine line = textLayout.createLine();
        if (!line.isValid())
            break;
        if (line.textLength() == 0)
            break;
        line.setLineWidth(lineWidth);
        line.setPosition(QPointF(0, height));
        height += line.height();
        widthUsed = qMax(widthUsed, line.naturalTextWidth());
    }
    textLayout.endLayout();
}

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}

void drawSelectionRect(QPainter* painter, const QStyleOptionViewItem& option, const QRect& rect)
{
    const bool hovered = (option.state & QStyle::State_MouseOver);
    drawLiquidGlassCard(painter, option, rect, hovered ? 1.0 : 0.0, QPointF(rect.center()), false);
}

void drawFocusRect(QPainter* painter, const QStyleOptionViewItem& option, const QRect& rect)
{
    if (!(option.state & QStyle::State_HasFocus))
        return;
    QStyleOptionFocusRect opt;
    opt.direction = option.direction;
    opt.fontMetrics = option.fontMetrics;
    opt.palette = option.palette;
    opt.rect = rect;
    auto col = option.state & QStyle::State_Selected ? QPalette::Highlight : QPalette::Base;
    opt.backgroundColor = option.palette.color(col);
    painter->setRenderHint(QPainter::Antialiasing, false);

    QStyle* style = option.widget ? option.widget->style() : QApplication::style();
    style->drawPrimitive(QStyle::PE_FrameFocusRect, &opt, painter, option.widget);

    painter->setRenderHint(QPainter::Antialiasing);
}

void drawProgressOverlay(QPainter* painter, const QStyleOptionViewItem& option, const QRect& iconRect, const int value, const int maximum)
{
    if (maximum == 0 || value == maximum) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    qreal percent = (qreal)value / (qreal)maximum;
    QColor color = option.palette.color(QPalette::Dark);
    color.setAlphaF(0.70f);
    painter->setBrush(color);
    painter->setPen(Qt::NoPen);
    painter->drawPie(iconRect, 90 * 16, -percent * 360 * 16);

    painter->restore();
}

void drawBadges(QPainter* painter, const QStyleOptionViewItem& option, BaseInstance* instance, QIcon::Mode mode, QIcon::State state)
{
    QList<QString> pixmaps;
    if (instance->isRunning()) {
        pixmaps.append("status-running");
    } else if (instance->hasCrashed() || instance->hasVersionBroken()) {
        pixmaps.append("status-bad");
    }
    if (instance->hasUpdateAvailable()) {
        pixmaps.append("checkupdate");
    }
    if (pixmaps.isEmpty()) {
        return;
    }

    static const int itemSide = 24;
    static const int spacing = 2;
    const QRect area = option.rect.adjusted(kCardPadding, kCardPadding, -kCardPadding, -kCardPadding);
    const int itemsPerRow = qMax(1, qFloor(double(area.width() + spacing) / double(itemSide + spacing)));
    const int rows = qCeil((double)pixmaps.size() / (double)itemsPerRow);

    painter->save();
    painter->translate(area.topLeft());
    QListIterator<QString> it(pixmaps);
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < itemsPerRow; ++x) {
            if (!it.hasNext()) {
                painter->restore();
                return;
            }
            auto icon = QIcon::fromTheme(it.next());
            QRect badgeRect(area.width() - (x + 1) * itemSide - x * spacing, y * (itemSide + spacing), itemSide, itemSide);
            icon.paint(painter, badgeRect, Qt::AlignCenter, mode, state);
        }
    }
    painter->restore();
}

static QSize viewItemTextSize(const QStyleOptionViewItem* option)
{
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    QTextLayout textLayout;
    textLayout.setTextOption(textOption);
    textLayout.setFont(option->font);
    textLayout.setText(option->text);

    const int maxTextWidth = kCardWidth - 2 * kCardPadding;
    qreal height = 0, widthUsed = 0;
    viewItemTextLayout(textLayout, maxTextWidth, height, widthUsed);
    return QSize(qCeil(widthUsed) + 2 * kCardPadding, qMax(option->fontMetrics.height(), qCeil(height)));
}

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    painter->save();
    painter->setClipRect(opt.rect);

    opt.features |= QStyleOptionViewItem::WrapText;
    opt.text = index.data().toString();
    opt.textElideMode = Qt::ElideRight;
    opt.displayAlignment = Qt::AlignTop | Qt::AlignHCenter;

    const QRect iconbox(opt.rect.left() + (opt.rect.width() - kIconSize) / 2, opt.rect.top() + kCardPadding, kIconSize, kIconSize);
    const QRect textRect = opt.rect.adjusted(kCardPadding, kCardPadding + kIconSize + kIconTextGap, -kCardPadding, -kCardPadding);

    // Query smooth per-card Liquid Glass hover animation state from InstanceView
    qreal hoverT = (opt.state & QStyle::State_MouseOver) ? 1.0 : 0.0;
    QPointF cursorPos(opt.rect.center());
    bool hasCursorPos = false;
    if (const auto* iv = qobject_cast<const InstanceView*>(opt.widget)) {
        hoverT = iv->cardHoverProgress(index);
        if (hoverT > 0.005) {
            cursorPos = iv->cardHoverCursorPos(index);
            hasCursorPos = true;
        }
    }
    const qreal hoverEase = 1.0 - (1.0 - hoverT) * (1.0 - hoverT);

    // Draw full Liquid Glass card frame
    drawLiquidGlassCard(painter, opt, opt.rect, hoverT, cursorPos, hasCursorPos);

    // Icon mode and state, also used for badges
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    else if (opt.state & QStyle::State_Selected)
        mode = QIcon::Selected;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;

    // Draw high-quality icon centered inside iconbox with subtle fluid hover lift
    if (!opt.icon.isNull()) {
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
        QPixmap pixmap = opt.icon.pixmap(QSize(kIconSize, kIconSize), dpr, mode, state);
        if (!pixmap.isNull()) {
            const qreal pixDpr = pixmap.devicePixelRatio() > 0.0 ? pixmap.devicePixelRatio() : 1.0;
            QSize logicalSize(qMax(1, qRound(pixmap.width() / pixDpr)), qMax(1, qRound(pixmap.height() / pixDpr)));
            QSize scaledSize = logicalSize.scaled(kIconSize, kIconSize, Qt::KeepAspectRatio);
            const qreal liftY = -2.0 * hoverEase;

            const bool isPixelArt = (pixmap.width() <= 32 && pixmap.height() <= 32);
            painter->save();
            painter->setRenderHint(QPainter::SmoothPixmapTransform, !isPixelArt);
            if (isPixelArt) {
                QRect targetRect(iconbox.left() + (iconbox.width() - scaledSize.width()) / 2,
                                 iconbox.top() + (iconbox.height() - scaledSize.height()) / 2 + qRound(liftY), scaledSize.width(),
                                 scaledSize.height());
                painter->drawPixmap(targetRect, pixmap);
            } else {
                QRectF targetRect(iconbox.left() + (iconbox.width() - scaledSize.width()) * 0.5,
                                  iconbox.top() + (iconbox.height() - scaledSize.height()) * 0.5 + liftY, scaledSize.width(),
                                  scaledSize.height());
                painter->drawPixmap(targetRect, pixmap, QRectF(pixmap.rect()));
            }
            painter->restore();
        }
    }

    // Set text color for clean readability over cards
    if (!(opt.state & QStyle::State_Enabled)) {
        painter->setPen(QColor(180, 195, 190, 140));
    } else if (opt.state & QStyle::State_Selected) {
        painter->setPen(QColor(255, 255, 255));
    } else {
        painter->setPen(blendColor(QColor(232, 245, 238), QColor(255, 255, 255), hoverEase));
    }

    // Draw wrapped instance name
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    textOption.setTextDirection(opt.direction);
    textOption.setAlignment(QStyle::visualAlignment(opt.direction, opt.displayAlignment));
    QTextLayout textLayout;
    textLayout.setTextOption(textOption);
    textLayout.setFont(opt.font);
    textLayout.setText(opt.text);

    qreal width = 0, height = 0;
    viewItemTextLayout(textLayout, textRect.width(), height, width);

    const int lineCount = textLayout.lineCount();
    const QRect layoutRect = QStyle::alignedRect(opt.direction, opt.displayAlignment, QSize(textRect.width(), int(height)), textRect);
    const QPointF position = layoutRect.topLeft();
    for (int i = 0; i < lineCount; ++i) {
        const QTextLine line = textLayout.lineAt(i);
        line.draw(painter, position);
    }

    auto instance = (BaseInstance*)index.data(InstanceList::InstancePointerRole).value<void*>();
    if (instance) {
        drawBadges(painter, opt, instance, mode, state);
    }

    drawProgressOverlay(painter, opt, iconbox, index.data(InstanceViewRoles::ProgressValueRole).toInt(),
                        index.data(InstanceViewRoles::ProgressMaximumRole).toInt());

    painter->restore();
}

QSize ListViewDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    opt.features |= QStyleOptionViewItem::WrapText;
    opt.text = index.data().toString();
    opt.textElideMode = Qt::ElideRight;
    opt.displayAlignment = Qt::AlignTop | Qt::AlignHCenter;

    const QSize textSz = viewItemTextSize(&opt);
    const int height = kCardPadding + kIconSize + kIconTextGap + textSz.height() + kCardPadding;
    return QSize(kCardWidth, height);
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setFrameShape(QFrame::NoFrame);
        setStyleSheet(QStringLiteral(
            "QTextEdit { background-color: rgba(8, 16, 24, 215); color: #ffffff; "
            "border: 1px solid rgba(125, 252, 192, 185); border-radius: 7px; padding: 2px 4px; "
            "selection-background-color: rgba(46, 204, 113, 185); selection-color: #ffffff; }"));
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    QRect textRect = option.rect.adjusted(kCardPadding, kCardPadding + kIconSize + kIconTextGap, -kCardPadding, -kCardPadding);
    editor->setGeometry(textRect);
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    text.replace(QChar('\n'), QChar(' '));
    text = text.trimmed();
    // Prevent instance names longer than 128 chars
    text.truncate(128);
    if (text.size() != 0) {
        emit textChanged(model->data(index).toString(), text);
        model->setData(index, text);
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"