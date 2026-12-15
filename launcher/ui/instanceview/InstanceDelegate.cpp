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
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF cardRect = QRectF(rect).adjusted(2.0, 2.0, -2.0, -2.0);
    const bool selected = (option.state & QStyle::State_Selected);
    const bool hovered = (option.state & QStyle::State_MouseOver);

    // Subtle outer emerald glow halo for selected card
    if (selected) {
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(QColor(46, 204, 113, 88), 3.0));
        painter->drawRoundedRect(cardRect, kCardRadius + 1, kCardRadius + 1);
    }

    // Clip to rounded card shape and blit pre-blurred cached backdrop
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

    // Frosted glass tint overlay
    QLinearGradient bg(cardRect.topLeft(), cardRect.bottomLeft());
    if (selected) {
        bg.setColorAt(0.0, QColor(28, 134, 90, 128));
        bg.setColorAt(1.0, QColor(10, 44, 36, 178));
    } else if (hovered) {
        bg.setColorAt(0.0, QColor(24, 42, 54, 145));
        bg.setColorAt(1.0, QColor(10, 20, 28, 178));
    } else {
        bg.setColorAt(0.0, QColor(14, 24, 34, 132));
        bg.setColorAt(1.0, QColor(8, 15, 22, 168));
    }
    painter->fillRect(cardRect, bg);

    // Top glass sheen reflection
    const qreal sheenH = qMin(cardRect.height() * 0.45, 52.0);
    QLinearGradient sheen(cardRect.topLeft(), QPointF(cardRect.left(), cardRect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, selected ? 38 : (hovered ? 32 : 24)));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(cardRect, sheen);
    painter->restore();

    // Outer glass rim & crisp inner highlight
    painter->setBrush(Qt::NoBrush);
    if (selected) {
        painter->setPen(QPen(QColor(110, 248, 180, 238), 1.6));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);

        painter->setPen(QPen(QColor(220, 255, 238, 52), 1.0));
        painter->drawRoundedRect(cardRect.adjusted(1.5, 1.5, -1.5, -1.5), kCardRadius - 1, kCardRadius - 1);
    } else if (hovered) {
        painter->setPen(QPen(QColor(155, 255, 210, 120), 1.2));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);
    } else {
        painter->setPen(QPen(QColor(185, 255, 225, 58), 1.0));
        painter->drawRoundedRect(cardRect, kCardRadius, kCardRadius);

        painter->setPen(QPen(QColor(255, 255, 255, 26), 1.0));
        painter->drawRoundedRect(cardRect.adjusted(1.0, 1.0, -1.0, -1.0), kCardRadius - 1, kCardRadius - 1);
    }

    painter->restore();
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

    // Draw full glass card frame
    drawSelectionRect(painter, opt, opt.rect);

    // Icon mode and state, also used for badges
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    else if (opt.state & QStyle::State_Selected)
        mode = QIcon::Selected;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;

    // Draw high-quality icon centered inside iconbox
    if (!opt.icon.isNull()) {
        const qreal dpr = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
        QPixmap pixmap = opt.icon.pixmap(QSize(kIconSize, kIconSize), dpr, mode, state);
        if (!pixmap.isNull()) {
            const qreal pixDpr = pixmap.devicePixelRatio() > 0.0 ? pixmap.devicePixelRatio() : 1.0;
            QSize logicalSize(qMax(1, qRound(pixmap.width() / pixDpr)), qMax(1, qRound(pixmap.height() / pixDpr)));
            QSize scaledSize = logicalSize.scaled(kIconSize, kIconSize, Qt::KeepAspectRatio);
            QRect targetRect(iconbox.left() + (iconbox.width() - scaledSize.width()) / 2,
                             iconbox.top() + (iconbox.height() - scaledSize.height()) / 2, scaledSize.width(), scaledSize.height());

            const bool isPixelArt = (pixmap.width() <= 32 && pixmap.height() <= 32);
            painter->save();
            painter->setRenderHint(QPainter::SmoothPixmapTransform, !isPixelArt);
            painter->drawPixmap(targetRect, pixmap);
            painter->restore();
        }
    }

    // Set text color for clean readability over cards
    if (!(opt.state & QStyle::State_Enabled)) {
        painter->setPen(QColor(180, 195, 190, 140));
    } else if (opt.state & QStyle::State_Selected) {
        painter->setPen(QColor(255, 255, 255));
    } else {
        painter->setPen(QColor(232, 245, 238));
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