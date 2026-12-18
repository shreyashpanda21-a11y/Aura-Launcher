// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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
 *      Authors: Andrew Okin
 *               Peterix
 *               Orochimarufan <orochimarufan.x3@gmail.com>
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

#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"

#include "MainWindow.h"
#include "ui_MainWindow.h"

#include "LiquidGlass.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QDialog>
#include <QEnterEvent>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QLinearGradient>
#include <QMainWindow>
#include <QMargins>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QProgressDialog>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QToolBar>
#include <QToolButton>
#include <QWidget>
#include <QWidgetAction>
#include <memory>

#include <BaseInstance.h>
#include <BuildConfig.h>
#include <DesktopServices.h>
#include <InstanceList.h>
#include <MMCZip.h>
#include <icons/IconList.h>
#include <java/JavaInstallList.h>
#include <java/JavaUtils.h>
#include <launch/LaunchTask.h>
#include <minecraft/MinecraftInstance.h>
#include <minecraft/auth/AccountList.h>
#include <net/ApiDownload.h>
#include <net/NetJob.h>
#include <news/NewsChecker.h>
#include <tools/BaseProfiler.h>
#include <updater/ExternalUpdater.h>
#include "InstanceWindow.h"

#include "ui/GuiUtil.h"
#include "ui/ViewLogWindow.h"
#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/CopyInstanceDialog.h"
#include "ui/dialogs/CreateShortcutDialog.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ExportInstanceDialog.h"
#include "ui/dialogs/ExportPackDialog.h"
#include "ui/dialogs/IconPickerDialog.h"
#include "ui/dialogs/ImportResourceDialog.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/dialogs/NewsDialog.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui/dialogs/skins/SkinManageDialog.h"
#include "ui/instanceview/InstanceDelegate.h"
#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/themes/ITheme.h"
#include "ui/themes/ThemeManager.h"
#include "ui/widgets/LabeledToolButton.h"

#include "minecraft/PackProfile.h"
#include "minecraft/VersionFile.h"
#include "minecraft/WorldList.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "minecraft/mod/TexturePackFolderModel.h"
#include "minecraft/mod/tasks/LocalResourceParse.h"

#include "modplatform/ModIndex.h"
#include "modplatform/flame/FlameAPI.h"
#include "modplatform/flame/FlameModIndex.h"

#include "KonamiCode.h"

#include "InstanceCopyTask.h"
#include "InstanceDirUpdate.h"

#include "Json.h"

#include "MMCTime.h"

namespace {
QString profileInUseFilter(const QString& profile, bool used)
{
    if (used) {
        return QObject::tr("%1 (in use)").arg(profile);
    } else {
        return profile;
    }
}

// Ultra-fast O(1)-per-pixel sliding-window 3-pass box blur computed ONCE on startup at tiny 240x150 resolution (<0.3ms).
// Resize events only upscale this tiny pre-blurred image, eliminating resize lag on low-end CPUs / Intel HD 4400.
QImage makeSmallFrostedBlur(const QImage& src)
{
    if (src.isNull()) {
        return {};
    }

    const int smallW = qBound(32, src.width() / 8, 240);
    const int smallH = qBound(32, src.height() / 8, 150);
    QImage img = src.scaled(smallW, smallH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                     .convertToFormat(QImage::Format_ARGB32);

    constexpr int radius = 3;
    constexpr int kernel = radius * 2 + 1;
    QImage tmp(smallW, smallH, QImage::Format_ARGB32);

    for (int pass = 0; pass < 3; ++pass) {
        // Horizontal sliding-window pass
        for (int y = 0; y < smallH; ++y) {
            const QRgb* inLine = reinterpret_cast<const QRgb*>(img.constScanLine(y));
            QRgb* outLine = reinterpret_cast<QRgb*>(tmp.scanLine(y));
            int r = 0, g = 0, b = 0;
            for (int k = -radius; k <= radius; ++k) {
                const QRgb px = inLine[qBound(0, k, smallW - 1)];
                r += qRed(px);
                g += qGreen(px);
                b += qBlue(px);
            }
            for (int x = 0; x < smallW; ++x) {
                outLine[x] = qRgba(r / kernel, g / kernel, b / kernel, 255);
                const QRgb removePx = inLine[qBound(0, x - radius, smallW - 1)];
                const QRgb addPx = inLine[qBound(0, x + radius + 1, smallW - 1)];
                r += qRed(addPx) - qRed(removePx);
                g += qGreen(addPx) - qGreen(removePx);
                b += qBlue(addPx) - qBlue(removePx);
            }
        }
        // Vertical sliding-window pass
        for (int x = 0; x < smallW; ++x) {
            int r = 0, g = 0, b = 0;
            for (int k = -radius; k <= radius; ++k) {
                const QRgb px = reinterpret_cast<const QRgb*>(tmp.constScanLine(qBound(0, k, smallH - 1)))[x];
                r += qRed(px);
                g += qGreen(px);
                b += qBlue(px);
            }
            for (int y = 0; y < smallH; ++y) {
                reinterpret_cast<QRgb*>(img.scanLine(y))[x] = qRgba(r / kernel, g / kernel, b / kernel, 255);
                const QRgb removePx = reinterpret_cast<const QRgb*>(tmp.constScanLine(qBound(0, y - radius, smallH - 1)))[x];
                const QRgb addPx = reinterpret_cast<const QRgb*>(tmp.constScanLine(qBound(0, y + radius + 1, smallH - 1)))[x];
                r += qRed(addPx) - qRed(removePx);
                g += qGreen(addPx) - qGreen(removePx);
                b += qBlue(addPx) - qBlue(removePx);
            }
        }
    }

    return img;
}

void paintGlassDockPanel(QPainter* painter,
                         const QPixmap& blurredBg,
                         const QPoint& offsetInWindow,
                         bool canSampleBg,
                         const QRectF& panelRect,
                         qreal radius,
                         bool isStatusBar)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clipPath;
    if (isStatusBar) {
        clipPath.addRect(panelRect);
    } else {
        clipPath.addRoundedRect(panelRect, radius, radius);
    }
    painter->setClipPath(clipPath);

    // 1. Pre-blurred aurora wallpaper aligned beneath this dock
    if (canSampleBg && !blurredBg.isNull()) {
        const QRectF srcRect = panelRect.translated(offsetInWindow);
        painter->drawPixmap(panelRect, blurredBg, srcRect);
    }

    // 2. Dark frosted liquid glass tint
    QLinearGradient tint(panelRect.topLeft(), panelRect.bottomLeft());
    if (isStatusBar) {
        tint.setColorAt(0.0, QColor(8, 15, 22, 168));
        tint.setColorAt(1.0, QColor(6, 11, 18, 195));
    } else {
        tint.setColorAt(0.0, QColor(14, 24, 34, 134));
        tint.setColorAt(0.55, QColor(10, 18, 26, 154));
        tint.setColorAt(1.0, QColor(7, 13, 20, 174));
    }
    painter->fillRect(panelRect, tint);

    // 3. Soft liquid glass top specular sheen
    if (!isStatusBar) {
        const qreal sheenH = qMin(panelRect.height() * 0.42, 54.0);
        QLinearGradient sheen(panelRect.topLeft(), QPointF(panelRect.left(), panelRect.top() + sheenH));
        sheen.setColorAt(0.0, QColor(255, 255, 255, 32));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter->fillRect(panelRect, sheen);
    }

    painter->setClipping(false);

    // 4. Diagonal refractive glass rim border
    if (isStatusBar) {
        painter->setPen(QPen(QColor(175, 255, 220, 44), 1.0));
        painter->drawLine(panelRect.topLeft(), panelRect.topRight());
    } else {
        painter->setBrush(Qt::NoBrush);
        QLinearGradient rim(panelRect.topLeft(), panelRect.bottomRight());
        rim.setColorAt(0.0, QColor(255, 255, 255, 138));
        rim.setColorAt(0.38, QColor(180, 255, 225, 48));
        rim.setColorAt(1.0, QColor(140, 215, 255, 112));
        painter->setPen(QPen(rim, 1.2));
        painter->drawRoundedRect(panelRect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

        painter->setPen(QPen(QColor(255, 255, 255, 26), 1.0));
        painter->drawRoundedRect(panelRect.adjusted(1.5, 1.5, -1.5, -1.5), qMax(1.0, radius - 1.0), qMax(1.0, radius - 1.0));
    }

    painter->restore();
}

void paintGlassMenuBackdrop(QPainter* painter, QMenu* menu, QMainWindow* mainWin, const QPixmap& blurredBg)
{
    const QRectF panelRect = QRectF(menu->rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    if (panelRect.width() <= 4.0 || panelRect.height() <= 4.0) {
        return;
    }

    constexpr qreal radius = 12.0;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(panelRect, radius, radius);
    painter->setClipPath(clipPath);

    // 1. Aligned cached frosted wallpaper behind menu (zero realtime blur)
    if (!blurredBg.isNull() && mainWin && mainWin->isVisible() && blurredBg.size() == mainWin->size()) {
        const QPoint offset = menu->mapToGlobal(QPoint(0, 0)) - mainWin->mapToGlobal(QPoint(0, 0));
        const QRect winInMenu = mainWin->rect().translated(-offset);
        const QRect localOverlap = menu->rect().intersected(winInMenu);
        if (!localOverlap.isEmpty()) {
            painter->drawPixmap(localOverlap, blurredBg, localOverlap.translated(offset));
        }
    }

    // 2. Deep dark frosted glass tint for crisp menu readability
    QLinearGradient tint(panelRect.topLeft(), panelRect.bottomLeft());
    tint.setColorAt(0.0, QColor(12, 22, 31, 222));
    tint.setColorAt(0.6, QColor(9, 17, 25, 232));
    tint.setColorAt(1.0, QColor(7, 13, 20, 240));
    painter->fillRect(panelRect, tint);

    // 3. Soft glass top sheen
    const qreal sheenH = qMin(panelRect.height() * 0.35, 36.0);
    QLinearGradient sheen(panelRect.topLeft(), QPointF(panelRect.left(), panelRect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 26));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(panelRect.left(), panelRect.top(), panelRect.width(), sheenH), sheen);

    painter->setClipping(false);

    // 4. Diagonal refractive glass rim
    QLinearGradient rim(panelRect.topLeft(), panelRect.bottomRight());
    rim.setColorAt(0.0, QColor(255, 255, 255, 132));
    rim.setColorAt(0.42, QColor(175, 255, 220, 62));
    rim.setColorAt(1.0, QColor(140, 215, 255, 108));
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(rim, 1.15));
    painter->drawRoundedRect(panelRect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

    painter->restore();
}

void paintGlassDialogBackdrop(QPainter* painter, QWidget* dialog, QMainWindow* mainWin, const QPixmap& blurredBg)
{
    const QRect rect = dialog->rect();
    if (rect.width() <= 0 || rect.height() <= 0) {
        return;
    }

    painter->save();

    // 1. Pre-blurred aurora backdrop (single-pass blit when fully inside MainWindow to halve HD 4400 fill rate)
    if (!blurredBg.isNull()) {
        if (mainWin && mainWin->isVisible() && blurredBg.size() == mainWin->size()) {
            const QPoint offset = dialog->mapToGlobal(QPoint(0, 0)) - mainWin->mapToGlobal(QPoint(0, 0));
            const QRect winInDialog = mainWin->rect().translated(-offset);
            const QRect localOverlap = rect.intersected(winInDialog);
            if (localOverlap == rect) {
                painter->drawPixmap(rect, blurredBg, rect.translated(offset));
            } else {
                painter->drawPixmap(rect, blurredBg, blurredBg.rect());
                if (!localOverlap.isEmpty()) {
                    painter->drawPixmap(localOverlap, blurredBg, localOverlap.translated(offset));
                }
            }
        } else {
            painter->drawPixmap(rect, blurredBg, blurredBg.rect());
        }
    } else {
        painter->fillRect(rect, QColor(10, 18, 26));
    }

    // 2. Frosted dark glass tint tuned for crisp text readability inside dialogs
    QLinearGradient tint(rect.topLeft(), rect.bottomLeft());
    tint.setColorAt(0.0, QColor(12, 22, 32, 166));
    tint.setColorAt(0.55, QColor(9, 17, 25, 182));
    tint.setColorAt(1.0, QColor(7, 13, 20, 196));
    painter->fillRect(rect, tint);

    // 3. Soft glass top specular sheen
    const int sheenH = qMin(rect.height() / 3, 72);
    QLinearGradient sheen(rect.topLeft(), QPoint(rect.left(), rect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 26));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRect(rect.left(), rect.top(), rect.width(), sheenH), sheen);

    // 4. Diagonal refractive inner glass edge
    QLinearGradient rim(rect.topLeft(), rect.bottomRight());
    rim.setColorAt(0.0, QColor(255, 255, 255, 92));
    rim.setColorAt(0.45, QColor(175, 255, 220, 48));
    rim.setColorAt(1.0, QColor(140, 215, 255, 84));
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(rim, 1.0));
    painter->drawRect(rect.adjusted(0, 0, -1, -1));

    painter->restore();
}

void clearOpaqueWidgetBackground(QWidget* w)
{
    if (!w) {
        return;
    }
    if (w->autoFillBackground()) {
        w->setAutoFillBackground(false);
    }
    if (!w->property("auraTransparentPatched").toBool()) {
        w->setProperty("auraTransparentPatched", true);
        QPalette pal = w->palette();
        pal.setColor(QPalette::Window, Qt::transparent);
        pal.setColor(QPalette::Base, Qt::transparent);
        w->setPalette(pal);
    }
}

void makeScrollAreaTransparent(QScrollArea* scrollArea)
{
    if (!scrollArea) {
        return;
    }
    if (scrollArea->frameShape() != QFrame::NoFrame) {
        scrollArea->setFrameShape(QFrame::NoFrame);
    }
    clearOpaqueWidgetBackground(scrollArea);
    clearOpaqueWidgetBackground(scrollArea->viewport());
    clearOpaqueWidgetBackground(scrollArea->widget());
}

const QString& dialogGlassStyleSheet()
{
    static const QString kQss = QStringLiteral(R"(
        QDialog, QMainWindow {
            background: transparent;
            color: #e8f5ee;
        }
        QMainWindow > QWidget,
        QStackedWidget,
        QStackedWidget > QWidget,
        QTabWidget > QStackedWidget,
        QTabWidget > QStackedWidget > QWidget,
        QScrollArea,
        QScrollArea > QWidget,
        QScrollArea > QWidget > QWidget,
        QWidget#qt_scrollarea_viewport,
        QWidget#scrollAreaWidgetContents,
        QSplitter {
            background: transparent;
            border: none;
        }
        QLabel {
            background: transparent;
            color: #e8f5ee;
        }
        QLabel:disabled {
            color: rgba(232, 245, 238, 105);
        }
        QFrame[frameShape="4"], QFrame[frameShape="5"] {
            color: rgba(180, 255, 225, 42);
            background-color: rgba(180, 255, 225, 42);
            border: none;
        }

        /* Frosted glass section cards (matching Appearance page) */
        QGroupBox {
            background-color: rgba(10, 19, 28, 118);
            border: 1px solid rgba(175, 255, 220, 44);
            border-radius: 12px;
            margin-top: 20px;
            padding: 12px 10px 10px 10px;
            color: #e8f5ee;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 10px;
            top: 2px;
            padding: 0 4px;
            color: #baf7dc;
            background: transparent;
        }

        /* Frosted glass sidebar lists, version tables, and trees */
        QListView, QListWidget, QTreeView, QTreeWidget, QTableView, QTableWidget {
            background-color: rgba(8, 16, 24, 146);
            alternate-background-color: rgba(255, 255, 255, 8);
            border: 1px solid rgba(175, 255, 220, 48);
            border-radius: 12px;
            padding: 4px;
            color: #e8f5ee;
            outline: none;
            selection-background-color: rgba(34, 178, 108, 185);
            selection-color: #ffffff;
        }
        QListView::item, QListWidget::item {
            padding: 6px 10px;
            border-radius: 8px;
            margin: 1px 0px;
            color: #e8f5ee;
        }
        QTreeView::item, QTreeWidget::item, QTableView::item, QTableWidget::item {
            padding: 4px 6px;
            color: #e8f5ee;
        }
        QListView::item:hover, QListWidget::item:hover,
        QTreeView::item:hover, QTreeWidget::item:hover,
        QTableView::item:hover, QTableWidget::item:hover {
            background-color: rgba(255, 255, 255, 8);
            color: #ffffff;
        }
        QListView::item:selected, QListWidget::item:selected,
        QTreeView::item:selected, QTreeWidget::item:selected,
        QTableView::item:selected, QTableWidget::item:selected {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(34, 178, 108, 215),
                stop:1 rgba(20, 138, 92, 215));
            border: 1px solid rgba(165, 255, 212, 155);
            color: #ffffff;
        }
        QHeaderView {
            background: transparent;
        }
        QHeaderView::section {
            background-color: rgba(14, 26, 36, 188);
            color: #c8f7e0;
            padding: 6px 8px;
            border: none;
            border-right: 1px solid rgba(175, 255, 220, 26);
            border-bottom: 1px solid rgba(175, 255, 220, 44);
            font-weight: 600;
        }
        QTableCornerButton::section {
            background-color: rgba(14, 26, 36, 188);
            border: none;
        }

        /* Glass text inputs, combos, and spin boxes with crisp visible arrows */
        QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser,
        QComboBox, QSpinBox, QDoubleSpinBox {
            background-color: rgba(8, 16, 24, 168);
            border: 1px solid rgba(175, 255, 220, 52);
            border-radius: 9px;
            padding: 5px 10px;
            color: #eef9f3;
            selection-background-color: rgba(34, 178, 108, 190);
            selection-color: #ffffff;
        }
        QSpinBox, QDoubleSpinBox {
            padding-right: 22px;
        }
        QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
        QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            background-color: rgba(10, 20, 30, 195);
            border: 1px solid rgba(110, 248, 180, 195);
        }
        QLineEdit:disabled, QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled {
            background-color: rgba(8, 16, 24, 95);
            border: 1px solid rgba(175, 255, 220, 22);
            color: rgba(232, 245, 238, 105);
        }
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 24px;
            border-left: 1px solid rgba(175, 255, 220, 34);
            border-top-right-radius: 9px;
            border-bottom-right-radius: 9px;
            background-color: rgba(255, 255, 255, 10);
        }
        QComboBox::down-arrow {
            width: 0px;
            height: 0px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid #baf7dc;
        }
        QComboBox::down-arrow:disabled {
            border-top: 5px solid rgba(186, 247, 220, 70);
        }
        QSpinBox::up-button, QDoubleSpinBox::up-button {
            subcontrol-origin: border;
            subcontrol-position: top right;
            width: 20px;
            border-left: 1px solid rgba(175, 255, 220, 30);
            border-bottom: 1px solid rgba(175, 255, 220, 24);
            border-top-right-radius: 9px;
            background-color: rgba(255, 255, 255, 10);
        }
        QSpinBox::down-button, QDoubleSpinBox::down-button {
            subcontrol-origin: border;
            subcontrol-position: bottom right;
            width: 20px;
            border-left: 1px solid rgba(175, 255, 220, 30);
            border-bottom-right-radius: 9px;
            background-color: rgba(255, 255, 255, 10);
        }
        QSpinBox::up-button:hover, QSpinBox::down-button:hover,
        QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover {
            background-color: rgba(175, 255, 220, 34);
        }
        QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
            width: 0px;
            height: 0px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-bottom: 4px solid #baf7dc;
        }
        QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
            width: 0px;
            height: 0px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 4px solid #baf7dc;
        }
        QComboBox QAbstractItemView {
            background-color: rgba(11, 20, 28, 246);
            border: 1px solid rgba(175, 255, 220, 68);
            border-radius: 10px;
            padding: 4px;
            color: #e8f5ee;
            selection-background-color: rgba(34, 178, 108, 185);
            selection-color: #ffffff;
        }

        /* Glass pill buttons & emerald primary OK/default buttons (LiquidButtonOverlay adds fluid sheen on hover) */
        QPushButton, QToolButton {
            background-color: rgba(255, 255, 255, 16);
            border: 1px solid rgba(175, 255, 220, 52);
            border-radius: 10px;
            padding: 6px 14px;
            color: #e8f5ee;
            font-weight: 500;
        }
        QPushButton:hover, QToolButton:hover {
            background-color: rgba(255, 255, 255, 22);
            border: 1px solid rgba(175, 255, 220, 72);
            color: #ffffff;
        }
        QPushButton:pressed, QToolButton:pressed, QToolButton:checked {
            background-color: rgba(46, 204, 113, 72);
            border: 1px solid rgba(110, 248, 180, 165);
        }
        QPushButton:disabled, QToolButton:disabled {
            background-color: rgba(255, 255, 255, 8);
            border: 1px solid rgba(175, 255, 220, 22);
            color: rgba(232, 245, 238, 95);
        }
        QPushButton:default {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(34, 178, 108, 222),
                stop:1 rgba(20, 138, 92, 222));
            border: 1px solid rgba(165, 255, 212, 155);
            color: #ffffff;
            font-weight: 700;
        }
        QPushButton:default:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(44, 198, 122, 236),
                stop:1 rgba(26, 156, 104, 236));
            border: 1px solid rgba(205, 255, 232, 205);
        }

        /* Glass tabs (light translucent pane so inner cards match Appearance brightness) */
        QTabWidget::pane {
            background-color: rgba(10, 19, 28, 30);
            border: 1px solid rgba(175, 255, 220, 38);
            border-radius: 14px;
            padding: 6px;
        }
        QTabBar::tab {
            background-color: rgba(255, 255, 255, 12);
            border: 1px solid rgba(175, 255, 220, 36);
            border-radius: 9px;
            padding: 6px 14px;
            margin-right: 4px;
            margin-bottom: 4px;
            color: rgba(232, 245, 238, 205);
        }
        QTabBar::tab:hover {
            background-color: rgba(255, 255, 255, 16);
            color: #ffffff;
        }
        QTabBar::tab:selected {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(34, 178, 108, 210),
                stop:1 rgba(20, 138, 92, 210));
            border: 1px solid rgba(165, 255, 212, 155);
            color: #ffffff;
            font-weight: 600;
        }

        /* Emerald glass checkboxes & perfectly round radio buttons */
        QCheckBox, QRadioButton {
            background: transparent;
            color: #e8f5ee;
            spacing: 8px;
        }
        QCheckBox:disabled, QRadioButton:disabled {
            color: rgba(232, 245, 238, 100);
        }
        QCheckBox::indicator {
            width: 15px;
            height: 15px;
            border-radius: 4px;
            background-color: rgba(8, 16, 24, 175);
            border: 1.5px solid rgba(175, 255, 220, 95);
        }
        QCheckBox::indicator:hover {
            border: 1.5px solid rgba(145, 255, 205, 185);
        }
        QCheckBox::indicator:checked {
            background-color: #2ecc71;
            border: 2px solid #c6ffe3;
        }
        QRadioButton::indicator {
            width: 12px;
            height: 12px;
            border-radius: 8px;
            background-color: rgba(8, 16, 24, 175);
            border: 2px solid rgba(175, 255, 220, 95);
        }
        QRadioButton::indicator:hover {
            border: 2px solid rgba(145, 255, 205, 185);
        }
        QRadioButton::indicator:checked {
            width: 10px;
            height: 10px;
            border-radius: 8px;
            background-color: #2ecc71;
            border: 3px solid #c6ffe3;
        }

        /* Sliders & progress bars */
        QSlider::groove:horizontal {
            height: 6px;
            background-color: rgba(8, 16, 24, 175);
            border: 1px solid rgba(175, 255, 220, 42);
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background-color: rgba(46, 204, 113, 210);
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background-color: #c8ffe4;
            border: 1.5px solid #2ecc71;
            width: 14px;
            height: 14px;
            margin: -5px 0;
            border-radius: 7px;
        }
        QProgressBar {
            background-color: rgba(8, 16, 24, 170);
            border: 1px solid rgba(175, 255, 220, 48);
            border-radius: 8px;
            text-align: center;
            color: #ffffff;
        }
        QProgressBar::chunk {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                stop:0 rgba(34, 178, 108, 225),
                stop:1 rgba(58, 222, 142, 225));
            border-radius: 7px;
        }

        /* Slim glass scrollbars */
        QScrollBar:vertical {
            background: rgba(8, 16, 24, 100);
            width: 10px;
            margin: 4px 2px 4px 2px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: rgba(165, 255, 212, 95);
            min-height: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(110, 248, 180, 170);
        }
        QScrollBar:horizontal {
            background: rgba(8, 16, 24, 100);
            height: 10px;
            margin: 2px 4px 2px 4px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background: rgba(165, 255, 212, 95);
            min-width: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal:hover {
            background: rgba(110, 248, 180, 170);
        }
        QScrollBar::add-line, QScrollBar::sub-line,
        QScrollBar::add-page, QScrollBar::sub-page {
            background: none;
            width: 0px;
            height: 0px;
        }

        /* Sub-window toolbars, liquid menus, and tooltips */
        QToolBar {
            background-color: rgba(10, 19, 28, 150);
            border: 1px solid rgba(175, 255, 220, 42);
            border-radius: 12px;
            padding: 4px;
            spacing: 4px;
        }
        QStatusBar {
            background-color: rgba(8, 15, 22, 175);
            border-top: 1px solid rgba(175, 255, 220, 36);
            color: #e8f5ee;
        }
        QMenu {
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            background: transparent;
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            color: #e6f4ec;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::item:disabled {
            color: rgba(232, 245, 238, 100);
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 5px 10px;
        }
        QToolTip {
            background-color: rgba(11, 20, 28, 244);
            border: 1px solid rgba(145, 255, 205, 110);
            border-radius: 8px;
            padding: 5px 8px;
            color: #e8f5ee;
        }
    )");
    return kQss;
}

struct GlassDockConfig {
    QMargins outerInsets;
    QMargins innerPadding;
    QMargins layoutMargins;
    qreal radius = 16.0;
    bool isStatusBar = false;
    bool enforceLayoutMargins = true;
    int minContentHeight = 0;
};

class AuraGlassBackdrop : public QObject {
   public:
    explicit AuraGlassBackdrop(QMainWindow* window)
        : QObject(window), m_window(window)
    {
        // Pre-compute the tiny downscaled frosted blur ONCE at startup (<0.3ms)
        m_smallBlurred = makeSmallFrostedBlur(QImage(QStringLiteral(":/background.png")));
        if (qApp) {
            qApp->installEventFilter(this);
        }
    }

    void registerDock(QWidget* widget, const GlassDockConfig& cfg)
    {
        if (!widget) {
            return;
        }
        widget->setAutoFillBackground(false);
        m_docks.insert(widget, cfg);
        if (qobject_cast<QToolBar*>(widget) && !m_droplets.contains(widget)) {
            m_droplets.insert(widget, new LiquidDroplet(widget));
        }
        applyLayoutMargins(widget, cfg);
        scheduleLayoutFix(widget);
    }

    void prepareMenu(QMenu* menu)
    {
        if (!menu) {
            return;
        }
        if (!menu->property("auraPopupFixed").toBool() && !menu->isVisible()) {
            menu->setProperty("auraPopupFixed", true);
            menu->setWindowFlags(menu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
            menu->setAttribute(Qt::WA_TranslucentBackground, true);
            menu->setAutoFillBackground(false);
        }
        if (!m_menuDroplets.contains(menu)) {
            auto* droplet = new LiquidMenuDroplet(menu);
            m_menuDroplets.insert(menu, droplet);
            connect(menu, &QObject::destroyed, this, [this, menu]() { m_menuDroplets.remove(menu); });
        }
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        // Fast O(1) rejection for non-widgets (timers, sockets, network jobs, actions, etc.)
        if (!watched || !watched->isWidgetType()) {
            return false;
        }

        const QEvent::Type et = event->type();

        // Fast filter: only inspect events we actually care about
        switch (et) {
            case QEvent::Paint:
            case QEvent::Enter:
            case QEvent::Polish:
            case QEvent::Show:
            case QEvent::Resize:
            case QEvent::Move:
            case QEvent::StyleChange:
            case QEvent::FontChange:
            case QEvent::ChildPolished:
            case QEvent::LayoutRequest:
                break;
            default:
                return false;
        }

        if (watched == m_window) {
            if (et == QEvent::Resize || et == QEvent::Show) {
                ensureCache();
                for (auto it = m_docks.cbegin(); it != m_docks.cend(); ++it) {
                    applyLayoutMargins(it.key(), it.value());
                    it.key()->update();
                }
                if (m_window->centralWidget()) {
                    m_window->centralWidget()->update();
                }
                for (QWidget* topWin : QApplication::topLevelWidgets()) {
                    if (isGlassSubWindow(topWin) && topWin->isVisible()) {
                        topWin->update();
                    }
                }
            }
            return false;
        }

        auto* widget = static_cast<QWidget*>(watched);

        // 0. All QMenu popups: frameless rounded frosted glass + gliding LiquidMenuDroplet
        if (auto* menu = qobject_cast<QMenu*>(widget)) {
            if (et == QEvent::Polish || et == QEvent::Show) {
                prepareMenu(menu);
                ensureCache();
            } else if (et == QEvent::Paint) {
                if (!m_menuDroplets.contains(menu)) {
                    prepareMenu(menu);
                }
                ensureCache();
                QPainter painter(menu);
                paintGlassMenuBackdrop(&painter, menu, m_window, m_blurredBg);
                if (auto droplet = m_menuDroplets.value(menu)) {
                    droplet->paint(painter);
                }
            }
            return false;
        }

        // 1. Floating docks & status bar inside MainWindow
        auto it = m_docks.constFind(widget);
        if (it != m_docks.cend()) {
            const GlassDockConfig& cfg = it.value();
            switch (et) {
                case QEvent::Polish:
                case QEvent::StyleChange:
                case QEvent::FontChange:
                case QEvent::ChildPolished:
                case QEvent::Show:
                    applyLayoutMargins(widget, cfg);
                    scheduleLayoutFix(widget);
                    break;
                case QEvent::LayoutRequest:
                case QEvent::Resize:
                    applyLayoutMargins(widget, cfg);
                    break;
                case QEvent::Paint: {
                    ensureCache();
                    const QRectF panelRect = computePanelRect(widget, cfg);
                    if (panelRect.width() > 2.0 && panelRect.height() > 2.0) {
                        QPainter painter(widget);
                        const bool docked = !widget->isWindow();
                        const QPoint offset = docked ? widget->mapTo(m_window, QPoint(0, 0)) : QPoint(0, 0);
                        paintGlassDockPanel(&painter, m_blurredBg, offset, docked, panelRect, cfg.radius, cfg.isStatusBar);
                        if (auto* droplet = m_droplets.value(widget, nullptr)) {
                            droplet->paint(painter);
                        }
                    }
                    break;
                }
                default:
                    break;
            }
            return false;
        }

        // 2. Popup dialogs & secondary windows (Settings, New Instance, Edit Instance, etc.)
        if (isGlassSubWindow(widget)) {
            switch (et) {
                case QEvent::Polish:
                case QEvent::Show:
                    applyGlassToSubWindow(widget);
                    ensureCache();
                    break;
                case QEvent::Move:
                case QEvent::Resize:
                    widget->update();
                    break;
                case QEvent::Paint: {
                    ensureCache();
                    QPainter painter(widget);
                    paintGlassDialogBackdrop(&painter, widget, m_window, m_blurredBg);
                    break;
                }
                default:
                    break;
            }
            return false;
        }

        // 3. Lazily attach Liquid Glass hover effects to ALL buttons, tabs, and lists inside dialogs & combo popups
        if (et == QEvent::Enter) {
            if (!widget->property("auraLiquidAttached").toBool()) {
                QWidget* topWin = widget->window();
                const bool inGlassDialog = topWin && topWin->property("auraGlassApplied").toBool();
                const bool inComboPopup = topWin && topWin->inherits("QComboBoxPrivateContainer");

                if (inGlassDialog) {
                    if (auto* btn = qobject_cast<QAbstractButton*>(widget)) {
                        if ((qobject_cast<QPushButton*>(btn) != nullptr || qobject_cast<QToolButton*>(btn) != nullptr) &&
                            btn->objectName() != QLatin1String("qt_toolbar_ext_button")) {
                            btn->setProperty("auraLiquidAttached", true);
                            auto* overlay = new LiquidButtonOverlay(btn);
                            overlay->triggerEnter(static_cast<QEnterEvent*>(event)->position());
                            return false;
                        }
                    } else if (auto* tabBar = qobject_cast<QTabBar*>(widget)) {
                        tabBar->setProperty("auraLiquidAttached", true);
                        auto* overlay = new LiquidTabBarOverlay(tabBar);
                        overlay->trackAt(static_cast<QEnterEvent*>(event)->position());
                        return false;
                    }
                }

                if (inGlassDialog || inComboPopup) {
                    if (auto* itemView = qobject_cast<QAbstractItemView*>(widget->parentWidget())) {
                        if (itemView->viewport() == widget) {
                            widget->setProperty("auraLiquidAttached", true);
                            auto* overlay = new LiquidItemViewOverlay(itemView, false);
                            overlay->trackAt(static_cast<QEnterEvent*>(event)->position());
                            return false;
                        }
                    }
                }
            }
            return false;
        }

        // 4. Keep QScrollArea viewports, scrollAreaWidgetContents, and QTabWidget pages transparent inside glass dialogs
        if (et == QEvent::Show || et == QEvent::Polish) {
            QWidget* topWin = widget->window();
            if (topWin && topWin->property("auraGlassApplied").toBool()) {
                if (auto* scrollArea = qobject_cast<QScrollArea*>(widget)) {
                    makeScrollAreaTransparent(scrollArea);
                } else if (auto* tabWidget = qobject_cast<QTabWidget*>(widget)) {
                    for (int i = 0; i < tabWidget->count(); ++i) {
                        clearOpaqueWidgetBackground(tabWidget->widget(i));
                    }
                } else if (auto* parentScroll = qobject_cast<QScrollArea*>(widget->parentWidget())) {
                    if (parentScroll->viewport() == widget) {
                        makeScrollAreaTransparent(parentScroll);
                    }
                } else if (QWidget* parentWidget = widget->parentWidget()) {
                    if (auto* grandScroll = qobject_cast<QScrollArea*>(parentWidget->parentWidget())) {
                        if (grandScroll->viewport() == parentWidget && grandScroll->widget() == widget) {
                            makeScrollAreaTransparent(grandScroll);
                        }
                    }
                }
            }
        }

        return false;
    }

   private:
    bool isGlassSubWindow(QWidget* w) const
    {
        if (!w || w == m_window || !w->isWindow()) {
            return false;
        }
        if (qobject_cast<QFileDialog*>(w)) {
            return false;
        }
        return qobject_cast<QDialog*>(w) != nullptr || qobject_cast<QMainWindow*>(w) != nullptr;
    }

    void applyGlassToSubWindow(QWidget* w) const
    {
        if (!w->property("auraGlassApplied").toBool()) {
            w->setProperty("auraGlassApplied", true);
            w->setAutoFillBackground(false);
            w->setStyleSheet(dialogGlassStyleSheet());

            if (auto* subMain = qobject_cast<QMainWindow*>(w)) {
                if (subMain->centralWidget()) {
                    subMain->centralWidget()->setAutoFillBackground(false);
                }
            }
        }

        for (auto* scrollArea : w->findChildren<QScrollArea*>()) {
            makeScrollAreaTransparent(scrollArea);
        }
        for (auto* tabWidget : w->findChildren<QTabWidget*>()) {
            for (int i = 0; i < tabWidget->count(); ++i) {
                clearOpaqueWidgetBackground(tabWidget->widget(i));
            }
        }
    }

    void scheduleLayoutFix(QWidget* widget)
    {
        if (!widget || widget->property("auraLayoutFixQueued").toBool()) {
            return;
        }
        widget->setProperty("auraLayoutFixQueued", true);
        QPointer<QWidget> guardedWidget(widget);
        QTimer::singleShot(0, this, [this, guardedWidget]() {
            if (!guardedWidget) {
                return;
            }
            guardedWidget->setProperty("auraLayoutFixQueued", false);
            auto it = m_docks.constFind(guardedWidget.data());
            if (it != m_docks.cend()) {
                applyLayoutMargins(guardedWidget.data(), it.value());
                guardedWidget->update();
            }
        });
    }

    QRectF computePanelRect(QWidget* widget, const GlassDockConfig& cfg)
    {
        QRectF panelRect = QRectF(widget->rect())
                               .adjusted(cfg.outerInsets.left(), cfg.outerInsets.top(), -cfg.outerInsets.right(),
                                         -cfg.outerInsets.bottom());

        auto* toolbar = qobject_cast<QToolBar*>(widget);
        if (!toolbar || toolbar->orientation() != Qt::Horizontal || toolbar->isFloating()) {
            return panelRect;
        }

        // Measure the real laid-out button row so the glass dock ALWAYS wraps every button
        // with exact symmetric top/bottom padding and never clips or overlaps.
        bool hasButtons = false;
        int minTop = 0;
        int maxBottom = 0;
        int minLeft = 0;
        int maxRight = 0;

        for (QObject* child : toolbar->children()) {
            auto* btn = qobject_cast<QToolButton*>(child);
            if (!btn || !btn->isVisible() || btn->objectName() == QLatin1String("qt_toolbar_ext_button")) {
                continue;
            }
            const QRect g = btn->geometry();
            if (g.width() <= 0 || g.height() <= 0) {
                continue;
            }
            if (!hasButtons) {
                minTop = g.top();
                maxBottom = g.bottom();
                minLeft = g.left();
                maxRight = g.right();
                hasButtons = true;
            } else {
                minTop = qMin(minTop, g.top());
                maxBottom = qMax(maxBottom, g.bottom());
                minLeft = qMin(minLeft, g.left());
                maxRight = qMax(maxRight, g.right());
            }
        }

        if (!hasButtons) {
            return panelRect;
        }

        const int contentH = maxBottom - minTop + 1;
        const int neededH = contentH + cfg.outerInsets.top() + cfg.innerPadding.top() + cfg.innerPadding.bottom()
                            + cfg.outerInsets.bottom();
        if (toolbar->height() < neededH) {
            scheduleLayoutFix(toolbar);
        }

        const qreal desiredTop = qMax<qreal>(2.0, minTop - cfg.innerPadding.top());
        const qreal desiredBottom = qMin<qreal>(widget->height() - 2.0, maxBottom + 1 + cfg.innerPadding.bottom());
        const qreal desiredLeft = qMax<qreal>(2.0, qMin<qreal>(panelRect.left(), minLeft - cfg.innerPadding.left()));
        const qreal desiredRight =
            qMin<qreal>(widget->width() - 2.0, qMax<qreal>(panelRect.right(), maxRight + 1 + cfg.innerPadding.right()));

        panelRect.setTop(desiredTop);
        panelRect.setBottom(desiredBottom);
        panelRect.setLeft(desiredLeft);
        panelRect.setRight(desiredRight);
        return panelRect;
    }

    void applyLayoutMargins(QWidget* widget, const GlassDockConfig& cfg) const
    {
        if (!cfg.enforceLayoutMargins) {
            return;
        }
        if (QLayout* layout = widget->layout()) {
            if (layout->contentsMargins() != cfg.layoutMargins) {
                layout->setContentsMargins(cfg.layoutMargins);
                layout->invalidate();
            }
        }
        // Horizontal QToolBar: lock buttons to their polished natural height (preventing QToolBarLayout
        // from stretching or clipping them) and size the toolbar to exact content + inner + outer margins.
        if (auto* toolbar = qobject_cast<QToolBar*>(widget)) {
            if (toolbar->orientation() == Qt::Horizontal && !toolbar->isFloating()) {
                int maxBtnH = cfg.minContentHeight;
                for (QObject* child : toolbar->children()) {
                    auto* btn = qobject_cast<QToolButton*>(child);
                    if (!btn || btn->isHidden() || btn->objectName() == QLatin1String("qt_toolbar_ext_button")) {
                        continue;
                    }
                    if (btn->sizePolicy().verticalPolicy() != QSizePolicy::Fixed) {
                        btn->setSizePolicy(btn->sizePolicy().horizontalPolicy(), QSizePolicy::Fixed);
                    }
                    btn->ensurePolished();
                    const int h = qMax(btn->sizeHint().height(), btn->minimumSizeHint().height());
                    if (h > 0 && h <= 80) {
                        maxBtnH = qMax(maxBtnH, h);
                    }
                }
                const int totalTop = cfg.outerInsets.top() + cfg.innerPadding.top();
                const int totalBottom = cfg.outerInsets.bottom() + cfg.innerPadding.bottom();
                const int targetH = maxBtnH + totalTop + totalBottom;
                if (toolbar->minimumHeight() != targetH || toolbar->maximumHeight() != targetH) {
                    toolbar->setFixedHeight(targetH);
                    toolbar->updateGeometry();
                }
            }
        }
    }

    void ensureCache()
    {
        if (!m_window || m_smallBlurred.isNull()) {
            return;
        }
        const QSize sz = m_window->size();
        if (sz.width() <= 0 || sz.height() <= 0 || sz == m_cachedSize) {
            return;
        }
        m_cachedSize = sz;
        m_blurredBg = QPixmap::fromImage(m_smallBlurred.scaled(sz, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        m_window->setProperty("auraGlassPixmap", QVariant::fromValue(m_blurredBg));
    }

    QMainWindow* m_window = nullptr;
    QImage m_smallBlurred;
    QPixmap m_blurredBg;
    QSize m_cachedSize;
    QHash<QWidget*, GlassDockConfig> m_docks;
    QHash<QWidget*, LiquidDroplet*> m_droplets;
    QHash<QMenu*, QPointer<LiquidMenuDroplet>> m_menuDroplets;
};
}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    setWindowIcon(APPLICATION->logo());
    setWindowTitle(APPLICATION->applicationDisplayName());
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(BuildConfig.LAUNCHER_DISPLAYNAME);
#endif

    // instance toolbar stuff
    {
        // Qt doesn't like vertical moving toolbars, so we have to force them...
        // See https://github.com/PolyMC/PolyMC/issues/493
        connect(ui->instanceToolBar, &QToolBar::orientationChanged,
                [this](Qt::Orientation) { ui->instanceToolBar->setOrientation(Qt::Vertical); });

        // if you try to add a widget to a toolbar in a .ui file
        // qt designer will delete it when you save the file >:(
        changeIconButton = new LabeledToolButton(this);
        changeIconButton->setObjectName(QStringLiteral("changeIconButton"));
        changeIconButton->setIcon(QIcon::fromTheme("news"));
        changeIconButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(changeIconButton, &QToolButton::clicked, this, &MainWindow::on_actionChangeInstIcon_triggered);
        ui->instanceToolBar->insertWidgetBefore(ui->actionLaunchInstance, changeIconButton);

        renameButton = new LabeledToolButton(this);
        renameButton->setObjectName(QStringLiteral("renameButton"));
        renameButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(renameButton, &QToolButton::clicked, this, &MainWindow::on_actionRenameInstance_triggered);
        ui->instanceToolBar->insertWidgetBefore(ui->actionLaunchInstance, renameButton);

        ui->instanceToolBar->insertSeparator(ui->actionLaunchInstance);

        // restore the instance toolbar settings
        const auto setting_name = QString("WideBarVisibility_%1").arg(ui->instanceToolBar->objectName());
        instanceToolbarSetting = APPLICATION->settings()->getOrRegisterSetting(setting_name);

        ui->instanceToolBar->setVisibilityState(QByteArray::fromBase64(instanceToolbarSetting->get().toString().toUtf8()));

        ui->instanceToolBar->addContextMenuAction(ui->newsToolBar->toggleViewAction());
        ui->instanceToolBar->addContextMenuAction(ui->instanceToolBar->toggleViewAction());
        ui->instanceToolBar->addContextMenuAction(ui->actionToggleStatusBar);
        ui->instanceToolBar->addContextMenuAction(ui->actionLockToolbars);
    }

    // set the menu for the folders help, accounts, and export tool buttons
    {
        auto foldersMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionFoldersButton));
        ui->actionFoldersButton->setMenu(ui->foldersMenu);
        foldersMenuButton->setPopupMode(QToolButton::InstantPopup);

        helpMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionHelpButton));
        ui->actionHelpButton->setMenu(new QMenu(this));
        ui->actionHelpButton->menu()->addActions(ui->helpMenu->actions());
        ui->actionHelpButton->menu()->removeAction(ui->actionCheckUpdate);
        helpMenuButton->setPopupMode(QToolButton::InstantPopup);

        auto accountMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionAccountsButton));
        accountMenuButton->setPopupMode(QToolButton::InstantPopup);

        auto exportInstanceMenu = new QMenu(this);
        exportInstanceMenu->addAction(ui->actionExportInstanceZip);
        exportInstanceMenu->addAction(ui->actionExportInstanceMrPack);
        exportInstanceMenu->addAction(ui->actionExportInstanceFlamePack);
        ui->actionExportInstance->setMenu(exportInstanceMenu);
    }

    // hide, disable and show stuff
    {
        ui->actionReportBug->setVisible(!BuildConfig.BUG_TRACKER_URL.isEmpty());
        ui->actionMATRIX->setVisible(!BuildConfig.MATRIX_URL.isEmpty());
        ui->actionDISCORD->setVisible(!BuildConfig.DISCORD_URL.isEmpty());
        ui->actionREDDIT->setVisible(!BuildConfig.SUBREDDIT_URL.isEmpty());

        ui->actionCheckUpdate->setVisible(APPLICATION->updaterEnabled());

#ifndef Q_OS_MAC
        ui->actionAddToPATH->setVisible(false);
#endif

        // disabled until we have an instance selected
        ui->instanceToolBar->setEnabled(false);
        setInstanceActionsEnabled(false);

        // add a close button at the end of the main toolbar when running on gamescope / steam deck
        // this is only needed on gamescope because it defaults to an X11/XWayland session and
        // does not implement decorations
        if (qgetenv("XDG_CURRENT_DESKTOP") == "gamescope") {
            ui->mainToolBar->addAction(ui->actionCloseWindow);
        }

        ui->actionViewJavaFolder->setEnabled(BuildConfig.JAVA_DOWNLOADER_ENABLED);
    }

    {  // logs viewing
        connect(ui->actionViewLog, &QAction::triggered, this, [] { APPLICATION->showLogWindow(); });
    }

    // add the toolbar toggles to the view menu
    ui->viewMenu->addAction(ui->instanceToolBar->toggleViewAction());
    ui->viewMenu->addAction(ui->newsToolBar->toggleViewAction());

    updateThemeMenu();
    updateMainToolBar();
    // OSX magic.
    setUnifiedTitleAndToolBarOnMac(true);

    // Global shortcuts
    {
        // you can't set QKeySequence::StandardKey shortcuts in qt designer >:(
        ui->actionAddInstance->setShortcut(QKeySequence::New);
        ui->actionSettings->setShortcut(QKeySequence::Preferences);
        ui->actionUndoTrashInstance->setShortcut(QKeySequence::Undo);
        ui->actionDeleteInstance->setShortcuts({ QKeySequence(tr("Backspace")), QKeySequence::Delete });
        ui->actionCloseWindow->setShortcut(QKeySequence::Close);
        connect(ui->actionCloseWindow, &QAction::triggered, APPLICATION, &Application::closeCurrentWindow);

        // FIXME: This is kinda weird. and bad. We need some kind of managed shutdown.
        auto q = new QShortcut(QKeySequence::Quit, this);
        connect(q, &QShortcut::activated, APPLICATION, &Application::quit);
    }

    // Konami Code
    {
        secretEventFilter = new KonamiCode(this);
        connect(secretEventFilter, &KonamiCode::triggered, this, &MainWindow::konamiTriggered);
    }

    // Add the news label to the news toolbar.
    {
        m_newsChecker.reset(new NewsChecker(APPLICATION->network(), BuildConfig.NEWS_RSS_URL));
        newsLabel = new QToolButton();
        newsLabel->setIcon(QIcon::fromTheme("news"));
        newsLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        newsLabel->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        newsLabel->setFocusPolicy(Qt::NoFocus);
        ui->newsToolBar->insertWidget(ui->actionMoreNews, newsLabel);

        connect(newsLabel, &QAbstractButton::clicked, this, &MainWindow::newsButtonClicked);
        connect(m_newsChecker.get(), &NewsChecker::newsLoaded, this, &MainWindow::updateNewsLabel);
        connect(APPLICATION, &Application::shouldReloadNews, m_newsChecker.get(), &NewsChecker::reloadNews);
        updateNewsLabel();
    }

    // Create the instance list widget
    {
        view = new InstanceView(ui->centralWidget);

        view->setSelectionMode(QAbstractItemView::SingleSelection);
        // FIXME: leaks ListViewDelegate
        auto delegate = new ListViewDelegate(this);
        view->setItemDelegate(delegate);
        view->setFrameShape(QFrame::NoFrame);
        // do not show ugly blue border on the mac
        view->setAttribute(Qt::WA_MacShowFocusRect, false);
        connect(delegate, &ListViewDelegate::textChanged, this, [this](QString before, QString after) {
            if (auto newRoot = askToUpdateInstanceDirName(m_selectedInstance, before, after, this); !newRoot.isEmpty()) {
                auto oldID = m_selectedInstance->id();
                auto newID = QFileInfo(newRoot).fileName();
                QString origGroup(APPLICATION->instances()->getInstanceGroup(oldID));
                bool syncGroup = origGroup != GroupId() && oldID != newID;
                if (syncGroup)
                    APPLICATION->instances()->setInstanceGroup(oldID, GroupId());

                refreshInstances();
                setSelectedInstanceById(newID);

                if (syncGroup)
                    APPLICATION->instances()->setInstanceGroup(newID, origGroup);
            }
        });

        view->installEventFilter(this);
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showInstanceContextMenu);
        connect(view, &InstanceView::droppedURLs, this, &MainWindow::processURLs, Qt::QueuedConnection);

        proxymodel = new InstanceProxyModel(this);
        proxymodel->setSourceModel(APPLICATION->instances());
        proxymodel->sort(0);
        connect(proxymodel, &InstanceProxyModel::dataChanged, this, &MainWindow::instanceDataChanged);

        view->setModel(proxymodel);
        view->setSourceOfGroupCollapseStatus(
            [](const QString& groupName) -> bool { return APPLICATION->instances()->isGroupCollapsed(groupName); });
        connect(view, &InstanceView::groupStateChanged, APPLICATION->instances(), &InstanceList::on_GroupStateChanged);
        ui->horizontalLayout->addWidget(view);
    }

    // Meow/Cat toolbar button completely removed
    {
        ui->mainToolBar->removeAction(ui->actionCAT);
        ui->actionCAT->setVisible(false);
        ui->actionCAT->setChecked(false);
        setCatBackground(false);
    }

    // Togglable status bar
    {
        bool statusBarVisible = APPLICATION->settings()->get("StatusBarVisible").toBool();
        ui->actionToggleStatusBar->setChecked(statusBarVisible);
        connect(ui->actionToggleStatusBar, &QAction::toggled, this, &MainWindow::setStatusBarVisibility);
        setStatusBarVisibility(statusBarVisible);
    }

    // Lock toolbars
    {
        bool toolbarsLocked = APPLICATION->settings()->get("ToolbarsLocked").toBool();
        ui->actionLockToolbars->setChecked(toolbarsLocked);
        connect(ui->actionLockToolbars, &QAction::toggled, this, &MainWindow::lockToolbars);
        lockToolbars(toolbarsLocked);
    }
    // start instance when double-clicked
    connect(view, &InstanceView::activated, this, &MainWindow::instanceActivated);

    // track the selection -- update the instance toolbar
    connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::instanceChanged);

    // track icon changes and update the toolbar!
    connect(APPLICATION->icons(), &IconList::iconUpdated, this, &MainWindow::iconUpdated);

    // model reset -> selection is invalid. All the instance pointers are wrong.
    connect(APPLICATION->instances(), &InstanceList::dataIsInvalid, this, &MainWindow::selectionBad);

    // handle newly added instances
    connect(APPLICATION->instances(), &InstanceList::instanceSelectRequest, this, &MainWindow::instanceSelectRequest);

    // When the global settings page closes, we want to know about it and update our state
    connect(APPLICATION, &Application::globalSettingsApplied, this, &MainWindow::globalSettingsClosed);

    m_statusLeft = new QLabel(tr("No instance selected"), this);
    m_statusCenter = new QLabel(tr("Total playtime: 0s"), this);
    statusBar()->addPermanentWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusCenter, 0);

    // Add "manage accounts" button, right align
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    spacer->setStyleSheet(QStringLiteral("background: transparent;"));
    ui->mainToolBar->insertWidget(ui->actionAccountsButton, spacer);

    // Keep scrollable accounts menu transparent so AuraGlassBackdrop + LiquidMenuDroplet paint cleanly
    ui->accountsMenu->setStyleSheet(
        QStringLiteral("QMenu { menu-scrollable: 1; background: transparent; border: none; padding: 6px; color: #e8f5ee; }"));

    repopulateAccountsMenu();

    // Update the menu when the active account changes.
    // Shouldn't have to use lambdas here like this, but if I don't, the compiler throws a fit.
    // Template hell sucks...
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listActivityChanged, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listChanged, [this] { defaultAccountChanged(); });

    // Show initial account
    defaultAccountChanged();

    // load the news
    {
        updateNewsLabel();
    }

    if (APPLICATION->updaterEnabled()) {
        bool updatesAllowed = APPLICATION->updatesAreAllowed();
        updatesAllowedChanged(updatesAllowed);

        connect(ui->actionCheckUpdate, &QAction::triggered, this, &MainWindow::checkForUpdates);

        // set up the updater object.
        auto updater = APPLICATION->updater();

        if (updater) {
            connect(updater, &ExternalUpdater::canCheckForUpdatesChanged, this, &MainWindow::updatesAllowedChanged);
        }
    }

    connect(ui->actionUndoTrashInstance, &QAction::triggered, this, &MainWindow::undoTrashInstance);

    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());

    // removing this looks stupid
    view->setFocus();

    retranslateUi();

    // Built-in default Aura Farming floating Liquid Glass dock UI
    ui->mainToolBar->setIconSize(QSize(20, 20));
    ui->instanceToolBar->setIconSize(QSize(18, 18));
    ui->instanceToolBar->setMinimumWidth(232);
    changeIconButton->setIconSize(QSize(64, 64));

    // Insert transparent edge padding spacers into horizontal toolbars so left/right inner margins
    // are immune to QToolBarLayout::updateMarginAndSpacing() resets (16px pad + 6px spacing = 22px = 12px outer + 10px inner).
    auto addDockEdgeSpacers = [](QToolBar* bar, int spacerWidth) {
        auto makePad = [bar, spacerWidth]() {
            auto* pad = new QWidget(bar);
            pad->setFixedSize(spacerWidth, 1);
            pad->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
            pad->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            pad->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
            return pad;
        };
        const auto actions = bar->actions();
        if (!actions.isEmpty()) {
            bar->insertWidget(actions.first(), makePad());
        } else {
            bar->addWidget(makePad());
        }
        bar->addWidget(makePad());
    };
    addDockEdgeSpacers(ui->mainToolBar, 16);
    addDockEdgeSpacers(ui->newsToolBar, 16);

    if (auto* addBtn = qobject_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionAddInstance))) {
        addBtn->setObjectName(QStringLiteral("addInstanceButton"));
    } else {
        for (auto* btn : ui->mainToolBar->findChildren<QToolButton*>()) {
            if (btn->defaultAction() == ui->actionAddInstance) {
                btn->setObjectName(QStringLiteral("addInstanceButton"));
                break;
            }
        }
    }

    if (auto* launchBtn = qobject_cast<QToolButton*>(ui->instanceToolBar->widgetForAction(ui->actionLaunchInstance))) {
        launchBtn->setObjectName(QStringLiteral("launchButton"));
    } else {
        for (auto* btn : ui->instanceToolBar->findChildren<QToolButton*>()) {
            if (btn->defaultAction() == ui->actionLaunchInstance) {
                btn->setObjectName(QStringLiteral("launchButton"));
                break;
            }
        }
    }

    setStyleSheet(QStringLiteral(R"(
        QMainWindow {
            border-image: url(:/background.png) 0 0 0 0 stretch stretch;
        }
        QMainWindow > QWidget#centralWidget {
            background: transparent;
            border: none;
        }

        /* Toolbars are painted by AuraGlassBackdrop; keep QSS margin/padding 0 so QToolBarLayout never overflows */
        QMainWindow > QToolBar {
            background: transparent;
            border: none;
            margin: 0px;
            padding: 0px;
        }
        QMainWindow > QToolBar#mainToolBar {
            spacing: 6px;
        }
        QMainWindow > QToolBar#newsToolBar {
            spacing: 6px;
        }
        QMainWindow > QToolBar#instanceToolBar {
            spacing: 4px;
        }
        QMainWindow > QToolBar::handle {
            image: none;
            width: 0px;
            height: 0px;
        }
        QMainWindow > QToolBar::separator {
            background-color: rgba(185, 255, 225, 42);
            width: 1px;
            height: 1px;
            margin: 6px 6px;
        }

        /* Top floating dock buttons */
        QMainWindow > QToolBar#mainToolBar QToolButton {
            background-color: rgba(255, 255, 255, 12);
            border: 1px solid rgba(255, 255, 255, 22);
            border-radius: 10px;
            padding: 6px 12px;
            color: #e8f5ee;
            font-size: 13px;
            font-weight: 500;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton[popupMode="2"] {
            padding-right: 22px;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton::menu-indicator {
            subcontrol-origin: padding;
            subcontrol-position: right center;
            right: 7px;
            width: 8px;
            height: 8px;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton:hover {
            background-color: transparent;
            border-color: transparent;
            color: #ffffff;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton:pressed,
        QMainWindow > QToolBar#mainToolBar QToolButton:checked {
            background-color: rgba(46, 204, 113, 70);
            border: 1px solid rgba(110, 248, 180, 155);
        }
        QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(34, 178, 108, 220),
                stop:1 rgba(20, 138, 92, 220));
            border: 1px solid rgba(165, 255, 212, 145);
            color: #ffffff;
            font-weight: 600;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(48, 204, 126, 236),
                stop:1 rgba(28, 162, 108, 236));
            border: 1px solid rgba(215, 255, 236, 210);
        }

        /* Right floating instance dock buttons */
        QMainWindow > QToolBar#instanceToolBar QToolButton {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 10px;
            padding: 7px 10px;
            color: #e6f4ec;
            font-size: 13px;
            font-weight: 500;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton[popupMode="1"] {
            padding-right: 26px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton::menu-button {
            background: transparent;
            border: none;
            border-left: 1px solid rgba(185, 255, 225, 36);
            border-top-right-radius: 10px;
            border-bottom-right-radius: 10px;
            width: 22px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton::menu-button:hover {
            background-color: rgba(255, 255, 255, 26);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:hover {
            background-color: transparent;
            border-color: transparent;
            color: #ffffff;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:pressed {
            background-color: rgba(46, 204, 113, 62);
            border: 1px solid rgba(110, 248, 180, 125);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:disabled {
            color: rgba(230, 244, 236, 95);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#changeIconButton {
            background-color: rgba(255, 255, 255, 16);
            border: 1px solid rgba(175, 255, 220, 46);
            border-radius: 14px;
            padding: 10px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#changeIconButton:hover {
            background-color: rgba(255, 255, 255, 22);
            border: 1px solid rgba(165, 255, 215, 120);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#renameButton {
            font-size: 14px;
            font-weight: 700;
            color: #ffffff;
            padding: 5px 8px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#renameButton:disabled {
            color: rgba(232, 245, 238, 130);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(34, 178, 108, 228),
                stop:1 rgba(20, 138, 92, 228));
            border: 1px solid rgba(165, 255, 212, 150);
            border-radius: 11px;
            padding: 9px 26px 9px 12px;
            color: #ffffff;
            font-weight: 700;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(48, 204, 126, 242),
                stop:1 rgba(28, 162, 108, 242));
            border: 1px solid rgba(215, 255, 236, 210);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton:disabled {
            background-color: rgba(34, 178, 108, 65);
            border: 1px solid rgba(165, 255, 212, 42);
            color: rgba(230, 244, 236, 125);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton::menu-button {
            border-left: 1px solid rgba(255, 255, 255, 50);
            border-top-right-radius: 11px;
            border-bottom-right-radius: 11px;
            width: 22px;
        }

        /* Bottom floating news pill & frosted status bar */
        QMainWindow > QToolBar#newsToolBar QToolButton {
            background: transparent;
            border: none;
            border-radius: 8px;
            padding: 4px 8px;
            color: rgba(232, 245, 238, 205);
            font-size: 12px;
        }
        QMainWindow > QToolBar#newsToolBar QToolButton:hover {
            background-color: transparent;
            border-color: transparent;
            color: #ffffff;
        }
        QMainWindow > QStatusBar {
            background: transparent;
            border: none;
            color: rgba(232, 245, 238, 220);
            padding: 2px 10px;
        }
        QMainWindow > QStatusBar::item {
            border: none;
        }

        /* Liquid Glass dropdown & context menus (painted by AuraGlassBackdrop + LiquidMenuDroplet) */
        QMenu {
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            background: transparent;
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            color: #e6f4ec;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::item:disabled {
            color: rgba(232, 245, 238, 100);
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 5px 10px;
        }
    )"));
    view->setStyleSheet(QStringLiteral(R"(
        QAbstractItemView {
            background: transparent;
            border: none;
            color: #e8f5ee;
        }
        QScrollBar:vertical {
            background: rgba(10, 18, 25, 90);
            width: 10px;
            margin: 8px 4px 8px 0px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical {
            background: rgba(165, 255, 212, 95);
            min-height: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(110, 248, 180, 165);
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
            height: 0px;
        }
    )"));
    view->viewport()->setAutoFillBackground(false);

    // Fluid Liquid Glass hover glide + cursor caustic on home screen instance cards
    view->viewport()->setProperty("auraLiquidAttached", true);
    new LiquidItemViewOverlay(view, true);

    // Attach cached frosted glass backdrop with synced outer float + inner glass margins
    auto* glassBackdrop = new AuraGlassBackdrop(this);
    glassBackdrop->registerDock(ui->mainToolBar,
                                { QMargins(12, 8, 12, 6), QMargins(10, 8, 10, 8), QMargins(0, 16, 0, 14), 16.0, false, true, 36 });
    glassBackdrop->registerDock(ui->instanceToolBar,
                                { QMargins(6, 6, 12, 8), QMargins(10, 10, 10, 10), QMargins(16, 16, 22, 18), 18.0, false, true, 0 });
    glassBackdrop->registerDock(ui->newsToolBar,
                                { QMargins(12, 4, 12, 6), QMargins(10, 6, 10, 6), QMargins(0, 10, 0, 12), 12.0, false, true, 28 });
    glassBackdrop->registerDock(statusBar(),
                                { QMargins(0, 0, 0, 0), QMargins(0, 0, 0, 0), QMargins(0, 0, 0, 0), 0.0, true, false, 0 });

    for (auto* menu : findChildren<QMenu*>()) {
        glassBackdrop->prepareMenu(menu);
    }
}

// macOS always has a native menu bar, so these fixes are not applicable
// Other systems may or may not have a native menu bar (most do not - it seems like only Ubuntu Unity does)
#ifndef Q_OS_MAC
void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Alt && !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool())
        ui->menuBar->setVisible(!ui->menuBar->isVisible());
    else
        QMainWindow::keyReleaseEvent(event);
}
#endif

void MainWindow::retranslateUi()
{
    if (m_selectedInstance) {
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
    } else {
        m_statusLeft->setText(tr("No instance selected"));
    }

    ui->retranslateUi(this);

    MinecraftAccountPtr defaultAccount = APPLICATION->accounts()->defaultAccount();
    if (defaultAccount) {
        auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
    }

    changeIconButton->setToolTip(ui->actionChangeInstIcon->toolTip());
    renameButton->setToolTip(ui->actionRenameInstance->toolTip());

    // replace the %1 with the launcher display name in some actions
    if (helpMenuButton->toolTip().contains("%1"))
        helpMenuButton->setToolTip(helpMenuButton->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));

    for (auto action : ui->helpMenu->actions()) {
        if (action->text().contains("%1"))
            action->setText(action->text().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        if (action->toolTip().contains("%1"))
            action->setToolTip(action->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }
}

MainWindow::~MainWindow() {}

QMenu* MainWindow::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->mainToolBar->toggleViewAction());

    filteredMenu->addAction(ui->actionToggleStatusBar);
    filteredMenu->addAction(ui->actionLockToolbars);

    return filteredMenu;
}
void MainWindow::setStatusBarVisibility(bool state)
{
    statusBar()->setVisible(state);
    APPLICATION->settings()->set("StatusBarVisible", state);
}
void MainWindow::lockToolbars(bool state)
{
    ui->mainToolBar->setMovable(!state);
    ui->instanceToolBar->setMovable(!state);
    ui->newsToolBar->setMovable(!state);
    APPLICATION->settings()->set("ToolbarsLocked", state);
}

void MainWindow::konamiTriggered()
{
    QString gradient =
        " stop:0 rgba(125, 0, 0, 255), stop:0.166 rgba(125, 125, 0, 255), stop:0.333 rgba(0, 125, 0, 255), stop:0.5 rgba(0, 125, 125, "
        "255), stop:0.666 rgba(0, 0, 125, 255), stop:0.833 rgba(125, 0, 125, 255), stop:1 rgba(125, 0, 0, 255));";
    QString stylesheet = "background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0," + gradient;
    if (ui->mainToolBar->styleSheet() == stylesheet) {
        ui->mainToolBar->setStyleSheet("");
        ui->instanceToolBar->setStyleSheet("");
        ui->centralWidget->setStyleSheet("");
        ui->newsToolBar->setStyleSheet("");
        ui->statusBar->setStyleSheet("");
        qDebug() << "Super Secret Mode DEACTIVATED!";
    } else {
        ui->mainToolBar->setStyleSheet(stylesheet);
        ui->instanceToolBar->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1," + gradient);
        ui->centralWidget->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1," + gradient);
        ui->newsToolBar->setStyleSheet(stylesheet);
        ui->statusBar->setStyleSheet(stylesheet);
        qDebug() << "Super Secret Mode ACTIVATED!";
    }
}

void MainWindow::showInstanceContextMenu(const QPoint& pos)
{
    QList<QAction*> actions;

    QAction* actionSep = new QAction("", this);
    actionSep->setSeparator(true);

    bool onInstance = view->indexAt(pos).isValid();
    if (onInstance) {
        // reuse the file menu actions
        actions = ui->fileMenu->actions();

        // remove the add instance action, launcher settings action and close action
        actions.removeFirst();
        actions.removeLast();
        actions.removeLast();

        actions.prepend(ui->actionChangeInstIcon);
        actions.prepend(ui->actionRenameInstance);

        // add header
        actions.prepend(actionSep);
        QAction* actionVoid = new QAction(m_selectedInstance->name(), this);
        actionVoid->setEnabled(false);
        actions.prepend(actionVoid);
    } else {
        auto group = view->groupNameAt(pos);

        QAction* actionVoid = new QAction(group.isNull() ? BuildConfig.LAUNCHER_DISPLAYNAME : group, this);
        actionVoid->setEnabled(false);

        QAction* actionCreateInstance = new QAction(tr("&Create instance"), this);
        actionCreateInstance->setToolTip(ui->actionAddInstance->toolTip());
        if (!group.isNull()) {
            QVariantMap instance_action_data;
            instance_action_data["group"] = group;
            actionCreateInstance->setData(instance_action_data);
        }

        connect(actionCreateInstance, &QAction::triggered, this, &MainWindow::on_actionAddInstance_triggered);

        actions.prepend(actionSep);
        actions.prepend(actionVoid);
        actions.append(actionCreateInstance);
        if (!group.isNull()) {
            QAction* actionDeleteGroup = new QAction(tr("&Delete group"), this);
            connect(actionDeleteGroup, &QAction::triggered, this, [this, group] { deleteGroup(group); });
            actions.append(actionDeleteGroup);

            QAction* actionRenameGroup = new QAction(tr("&Rename group"), this);
            connect(actionRenameGroup, &QAction::triggered, this, [this, group] { renameGroup(group); });
            actions.append(actionRenameGroup);
        }
    }
    QMenu myMenu;
    myMenu.addActions(actions);
    /*
    if (onInstance)
        myMenu.setEnabled(m_selectedInstance->canLaunch());
    */
    myMenu.exec(view->mapToGlobal(pos));
}

void MainWindow::updateMainToolBar()
{
    ui->menuBar->setVisible(APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());
    ui->mainToolBar->setVisible(ui->menuBar->isNativeMenuBar() || !APPLICATION->settings()->get("MenuBarInsteadOfToolBar").toBool());
    ui->actionCAT->setVisible(false);
}

void MainWindow::updateLaunchButton()
{
    QMenu* launchMenu = ui->actionLaunchInstance->menu();
    if (launchMenu)
        launchMenu->clear();
    else
        launchMenu = new QMenu(this);
    if (m_selectedInstance)
        m_selectedInstance->populateLaunchMenu(launchMenu);
    ui->actionLaunchInstance->setMenu(launchMenu);
}

void MainWindow::updateThemeMenu()
{
    QMenu* themeMenu = ui->actionChangeTheme->menu();

    if (themeMenu) {
        themeMenu->clear();
    } else {
        themeMenu = new QMenu(this);
    }

    auto themes = APPLICATION->themeManager()->getValidApplicationThemes();

    QActionGroup* themesGroup = new QActionGroup(this);

    for (auto* theme : themes) {
        QAction* themeAction = themeMenu->addAction(theme->name());

        themeAction->setCheckable(true);
        if (APPLICATION->settings()->get("ApplicationTheme").toString() == theme->id()) {
            themeAction->setChecked(true);
        }
        themeAction->setActionGroup(themesGroup);

        connect(themeAction, &QAction::triggered, [theme]() {
            APPLICATION->themeManager()->setApplicationTheme(theme->id());
            APPLICATION->settings()->set("ApplicationTheme", theme->id());
        });
    }

    ui->actionChangeTheme->setMenu(themeMenu);
}

void MainWindow::repopulateAccountsMenu()
{
    ui->accountsMenu->clear();

    // NOTE: this is done so the accounts button text is not set to the accounts menu title
    QMenu* accountsButtonMenu = ui->actionAccountsButton->menu();
    if (accountsButtonMenu) {
        accountsButtonMenu->clear();
    } else {
        accountsButtonMenu = new QMenu(this);
        ui->actionAccountsButton->setMenu(accountsButtonMenu);
    }

    auto accounts = APPLICATION->accounts();
    MinecraftAccountPtr defaultAccount = accounts->defaultAccount();

    bool canChangeSkin = defaultAccount && (defaultAccount->accountType() == AccountType::MSA) && !defaultAccount->isActive();
    ui->actionManageSkins->setEnabled(canChangeSkin);

    QString active_profileId = "";
    if (defaultAccount) {
        // this can be called before accountMenuButton exists
        if (ui->actionAccountsButton) {
            auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
            ui->actionAccountsButton->setText(profileLabel);
        }
    }

    QActionGroup* accountsGroup = new QActionGroup(this);

    if (accounts->count() <= 0) {
        ui->actionNoAccountsAdded->setEnabled(false);
        ui->accountsMenu->addAction(ui->actionNoAccountsAdded);
    } else {
        // TODO: Nicer way to iterate?
        for (int i = 0; i < accounts->count(); i++) {
            MinecraftAccountPtr account = accounts->at(i);
            auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
            QAction* action = new QAction(profileLabel, this);
            action->setData(i);
            action->setCheckable(true);
            action->setActionGroup(accountsGroup);
            if (defaultAccount == account) {
                action->setChecked(true);
            }

            auto face = account->getFace();
            if (!face.isNull()) {
                action->setIcon(face);
            } else {
                action->setIcon(QIcon::fromTheme("noaccount"));
            }

            const int highestNumberKey = 9;
            if (i < highestNumberKey) {
                action->setShortcut(QKeySequence(tr("Ctrl+%1").arg(i + 1)));
            }

            ui->accountsMenu->addAction(action);
            connect(action, &QAction::triggered, this, &MainWindow::changeActiveAccount);
        }
    }

    ui->accountsMenu->addSeparator();

    ui->actionNoDefaultAccount->setData(-1);
    ui->actionNoDefaultAccount->setChecked(!defaultAccount);
    ui->actionNoDefaultAccount->setActionGroup(accountsGroup);

    ui->accountsMenu->addAction(ui->actionNoDefaultAccount);

    connect(ui->actionNoDefaultAccount, &QAction::triggered, this, &MainWindow::changeActiveAccount);

    ui->accountsMenu->addSeparator();
    ui->accountsMenu->addAction(ui->actionManageSkins);
    ui->accountsMenu->addAction(ui->actionManageAccounts);

    accountsButtonMenu->addActions(ui->accountsMenu->actions());
}

void MainWindow::updatesAllowedChanged(bool allowed)
{
    if (!APPLICATION->updaterEnabled()) {
        return;
    }
    ui->actionCheckUpdate->setEnabled(allowed);
}

/*
 * Assumes the sender is a QAction
 */
void MainWindow::changeActiveAccount()
{
    QAction* sAction = (QAction*)sender();

    // Profile's associated Mojang username
    if (sAction->data().typeId() != QMetaType::Int)
        return;

    QVariant action_data = sAction->data();
    bool valid = false;
    int index = action_data.toInt(&valid);
    if (!valid) {
        index = -1;
    }
    auto accounts = APPLICATION->accounts();
    accounts->setDefaultAccount(index == -1 ? nullptr : accounts->at(index));
    defaultAccountChanged();
}

void MainWindow::defaultAccountChanged()
{
    repopulateAccountsMenu();

    MinecraftAccountPtr account = APPLICATION->accounts()->defaultAccount();

    // FIXME: this needs adjustment for MSA
    if (account && account->profileName() != "") {
        auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
        auto face = account->getFace();
        if (face.isNull()) {
            ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
        } else {
            ui->actionAccountsButton->setIcon(face);
        }
        return;
    }

    // Set the icon to the "no account" icon.
    ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
    ui->actionAccountsButton->setText(tr("Accounts"));
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == view) {
        if (ev->type() == QEvent::KeyPress) {
            secretEventFilter->input(ev);
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
            switch (keyEvent->key()) {
                    /*
                case Qt::Key_Enter:
                case Qt::Key_Return:
                    activateInstance(m_selectedInstance);
                    return true;
                    */
                case Qt::Key_Delete:
                    on_actionDeleteInstance_triggered();
                    return true;
                case Qt::Key_F5:
                    refreshInstances();
                    return true;
                case Qt::Key_F2:
                    on_actionRenameInstance_triggered();
                    return true;
                default:
                    break;
            }
        }
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::updateNewsLabel()
{
    if (m_newsChecker->isLoadingNews()) {
        newsLabel->setText(tr("Loading news..."));
        newsLabel->setEnabled(false);
        ui->actionMoreNews->setVisible(false);
    } else {
        QList<NewsEntryPtr> entries = m_newsChecker->getNewsEntries();
        if (entries.length() > 0) {
            newsLabel->setText(entries[0]->title);
            newsLabel->setEnabled(true);
            ui->actionMoreNews->setVisible(true);
        } else {
            newsLabel->setText(tr("No news available."));
            newsLabel->setEnabled(false);
            ui->actionMoreNews->setVisible(false);
        }
    }
}

QList<int> stringToIntList(const QString& string)
{
    QStringList split = string.split(',', Qt::SkipEmptyParts);
    QList<int> out;
    for (int i = 0; i < split.size(); ++i) {
        out.append(split.at(i).toInt());
    }
    return out;
}
QString intListToString(const QList<int>& list)
{
    QStringList slist;
    for (int i = 0; i < list.size(); ++i) {
        slist.append(QString::number(list.at(i)));
    }
    return slist.join(',');
}

void MainWindow::onCatToggled(bool)
{
    setCatBackground(false);
    APPLICATION->settings()->set("TheCat", false);
}

void MainWindow::setCatBackground(bool)
{
    view->setPaintCat(false);
    view->viewport()->repaint();
}

void MainWindow::runModalTask(Task* task)
{
    connect(task, &Task::failed,
            [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
    connect(task, &Task::succeeded, [this, task]() {
        QStringList warnings = task->warnings();
        if (warnings.count()) {
            CustomMessageBox::selectable(this, tr("Warnings"), warnings.join('\n'), QMessageBox::Warning)->show();
        }
    });
    connect(task, &Task::aborted, [this] {
        CustomMessageBox::selectable(this, tr("Task aborted"), tr("The task has been aborted by the user."), QMessageBox::Information)
            ->show();
    });
    ProgressDialog loadDialog(this);
    loadDialog.setSkipButton(true, tr("Abort"));
    loadDialog.execWithTask(task);
}

void MainWindow::instanceFromInstanceTask(InstanceTask* rawTask)
{
    unique_qobject_ptr<Task> task(APPLICATION->instances()->wrapInstanceTask(rawTask));
    runModalTask(task.get());
}

void MainWindow::on_actionCopyInstance_triggered()
{
    if (!m_selectedInstance)
        return;

    CopyInstanceDialog copyInstDlg(m_selectedInstance, this);
    if (!copyInstDlg.exec())
        return;

    auto copyTask = new InstanceCopyTask(m_selectedInstance, copyInstDlg.getChosenOptions());
    copyTask->setName(copyInstDlg.instName());
    copyTask->setGroup(copyInstDlg.instGroup());
    copyTask->setIcon(copyInstDlg.iconKey());
    unique_qobject_ptr<Task> task(APPLICATION->instances()->wrapInstanceTask(copyTask));
    runModalTask(task.get());
}

void MainWindow::addInstance(const QString& url, const QMap<QString, QString>& extra_info)
{
    QString groupName;
    do {
        QObject* obj = sender();
        if (!obj)
            break;
        QAction* action = qobject_cast<QAction*>(obj);
        if (!action)
            break;
        auto map = action->data().toMap();
        if (!map.contains("group"))
            break;
        groupName = map["group"].toString();
    } while (0);

    if (groupName.isEmpty()) {
        groupName = APPLICATION->settings()->get("LastUsedGroupForNewInstance").toString();
    }

    NewInstanceDialog newInstDlg(groupName, url, extra_info, this);
    if (!newInstDlg.exec())
        return;

    APPLICATION->settings()->set("LastUsedGroupForNewInstance", newInstDlg.instGroup());

    InstanceTask* creationTask = newInstDlg.extractTask();
    if (creationTask) {
        instanceFromInstanceTask(creationTask);
    }
}

void MainWindow::on_actionAddInstance_triggered()
{
    addInstance();
}

void MainWindow::processURLs(QList<QUrl> urls)
{
    // NOTE: This loop only processes one dropped file!
    for (auto& url : urls) {
        if (url.isEmpty() || url.toString().trimmed().isEmpty())
            continue;

        qDebug() << "Processing" << url;

        // The isLocalFile() check below doesn't work as intended without an explicit scheme.
        if (url.scheme().isEmpty())
            url.setScheme("file");

        ModPlatform::IndexedVersion version;
        QMap<QString, QString> extra_info;
        QUrl local_url;
        if (!url.isLocalFile()) {  // download the remote resource and identify

            const bool isExternalURLImport = (url.host().toLower() == "import") || (url.path().startsWith("/import", Qt::CaseInsensitive));

            QUrl dl_url;
            if (url.scheme() == "curseforge" || (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && url.host() == "install")) {
                // need to find the download link for the modpack / resource
                // format of url curseforge://install?addonId=IDHERE&fileId=IDHERE
                // format of url binaryname://install?platform=curseforge&addonId=IDHERE&fileId=IDHERE
                QUrlQuery query(url);

                // check if this is a binaryname:// url
                if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) {
                    // check this is an curseforge platform request
                    if (query.queryItemValue("platform").toLower() != "curseforge") {
                        qDebug() << "Invalid mod distribution platform:" << query.queryItemValue("platform");
                        continue;
                    }
                }

                if (query.allQueryItemValues("addonId").isEmpty() || query.allQueryItemValues("fileId").isEmpty()) {
                    qDebug() << "Invalid curseforge link:" << url;
                    continue;
                }

                auto addonId = query.allQueryItemValues("addonId")[0];
                auto fileId = query.allQueryItemValues("fileId")[0];

                extra_info.insert("pack_id", addonId);
                extra_info.insert("pack_version_id", fileId);

                auto api = FlameAPI();
                auto [job, array] = api.getFile(addonId, fileId);

                connect(job.get(), &Task::failed, this,
                        [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
                connect(job.get(), &Task::succeeded, this, [this, array, addonId, fileId, &dl_url, &version] {
                    qDebug() << "Returned CFURL Json:\n" << array->toStdString().c_str();
                    auto doc = Json::requireDocument(*array);
                    auto data = doc.object()["data"].toObject();
                    // No way to find out if it's a mod or a modpack before here
                    // And also we need to check if it ends with .zip, instead of any better way
                    version = FlameMod::loadIndexedPackVersion(data);
                    auto fileName = version.fileName;

                    // Have to use ensureString then use QUrl to get proper url encoding
                    dl_url = QUrl(version.downloadUrl);
                    if (!dl_url.isValid()) {
                        CustomMessageBox::selectable(
                            this, tr("Error"),
                            tr("The modpack, mod, or resource %1 is blocked for third-parties! Please download it manually.").arg(fileName),
                            QMessageBox::Critical)
                            ->show();
                        return;
                    }

                    QFileInfo dl_file(dl_url.fileName());
                });

                {  // drop stack
                    ProgressDialog dlUrlDialod(this);
                    dlUrlDialod.setSkipButton(true, tr("Abort"));
                    dlUrlDialod.execWithTask(job.get());
                }

            } else if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && !isExternalURLImport) {
                QVariantMap receivedData;
                const QUrlQuery query(url.query());
                const auto items = query.queryItems();
                for (auto it = items.begin(), end = items.end(); it != end; ++it)
                    receivedData.insert(it->first, it->second);
                emit APPLICATION->oauthReplyRecieved(receivedData);
                continue;
            } else if ((url.scheme() == "prismlauncher" || url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) && isExternalURLImport) {
                // PrismLauncher URL protocol modpack import
                // works for any prism fork
                // preferred import format: prismlauncher://import?url=ENCODED
                const auto host = url.host().toLower();
                const auto path = url.path();

                QString encodedTarget;

                {
                    QUrlQuery query(url);
                    const auto values = query.allQueryItemValues("url");
                    if (!values.isEmpty()) {
                        encodedTarget = values.first();
                    }
                }

                // alternative import format: prismlauncher://import/ENCODED
                if (encodedTarget.isEmpty()) {
                    QString p = path;

                    if (p.startsWith("/import/", Qt::CaseInsensitive)) {
                        p = p.mid(QString("/import/").size());
                    } else if (host == "import" && p.startsWith("/")) {
                        p = p.mid(1);
                    }

                    if (!p.isEmpty() && p != "/import") {
                        encodedTarget = p;
                    }
                }

                if (encodedTarget.isEmpty()) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: missing 'url' parameter."),
                                                 QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const QString decodedStr = QUrl::fromPercentEncoding(encodedTarget.toUtf8()).trimmed();

                QUrl target = QUrl::fromUserInput(decodedStr);

                // Validate: only allow http(s)
                if (!target.isValid() || (target.scheme() != "https" && target.scheme() != "http")) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: URL must be http(s)."), QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const auto res = QMessageBox::question(
                    this, tr("Install modpack"),
                    tr("Do you want to download and import a modpack from:\n%1\n\nURL:\n%2").arg(target.host(), target.toString()),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                if (res != QMessageBox::Yes) {
                    continue;
                }

                dl_url = target;
            } else {
                dl_url = url;
            }

            if (!dl_url.isValid()) {
                continue;  // no valid url to download this resource
            }

            const QString path = dl_url.host() + '/' + dl_url.path();
            auto entry = APPLICATION->metacache()->resolveEntry("general", path);
            entry->setStale(true);
            auto dl_job = unique_qobject_ptr<NetJob>(new NetJob(tr("Modpack download"), APPLICATION->network()));
            dl_job->addNetAction(Net::ApiDownload::makeCached(dl_url, entry));
            auto archivePath = entry->getFullPath();

            bool dl_success = false;
            connect(dl_job.get(), &Task::failed, this,
                    [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
            connect(dl_job.get(), &Task::succeeded, this, [&dl_success] { dl_success = true; });

            {  // drop stack
                ProgressDialog dlUrlDialod(this);
                dlUrlDialod.setSkipButton(true, tr("Abort"));
                dlUrlDialod.execWithTask(dl_job.get());
            }

            if (!dl_success) {
                continue;  // no local file to identify
            }
            local_url = QUrl::fromLocalFile(archivePath);

        } else {
            local_url = url;
        }

        auto localFileName = QDir::toNativeSeparators(local_url.toLocalFile());
        QFileInfo localFileInfo(localFileName);

        if (localFileName.isEmpty() || !localFileInfo.exists()) {
            qDebug() << "Ignoring invalid path" << localFileName;
            continue;
        }

        auto type = ResourceUtils::identify(localFileInfo);

        if (ModPlatform::ResourceTypeUtils::VALID_RESOURCES.count(type) == 0) {  // probably instance/modpack
            addInstance(localFileName, extra_info);
            continue;
        }

        if (APPLICATION->instances()->count() <= 0) {
            CustomMessageBox::selectable(this, tr("No instance!"),
                                         tr("No instance available to add the resource to.\nPlease create a new instance before "
                                            "attempting to install this resource again."),
                                         QMessageBox::Critical)
                ->show();
            continue;
        }
        ImportResourceDialog dlg(localFileName, type, this);

        if (dlg.exec() != QDialog::Accepted)
            continue;

        qDebug() << "Adding resource" << localFileName << "to" << dlg.selectedInstanceKey;

        auto inst = APPLICATION->instances()->getInstanceById(dlg.selectedInstanceKey);
        auto minecraftInst = dynamic_cast<MinecraftInstance*>(inst);

        switch (type) {
            case ModPlatform::ResourceType::ResourcePack:
                minecraftInst->resourcePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::TexturePack:
                minecraftInst->texturePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::DataPack:
                qWarning() << "Importing of Data Packs not supported at this time. Ignoring" << localFileName;
                break;
            case ModPlatform::ResourceType::Mod:
                minecraftInst->loaderModList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::ShaderPack:
                minecraftInst->shaderPackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::World:
                minecraftInst->worldList()->installWorld(localFileInfo);
                break;
            case ModPlatform::ResourceType::Unknown:
            default:
                qDebug() << "Can't Identify" << localFileName << "Ignoring it.";
                break;
        }
    }
}

void MainWindow::on_actionREDDIT_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.SUBREDDIT_URL));
}

void MainWindow::on_actionDISCORD_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.DISCORD_URL));
}

void MainWindow::on_actionMATRIX_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.MATRIX_URL));
}

void MainWindow::on_actionChangeInstIcon_triggered()
{
    if (!m_selectedInstance)
        return;

    IconPickerDialog dlg(this);
    dlg.execWithSelection(m_selectedInstance->iconKey());
    if (dlg.result() == QDialog::Accepted) {
        m_selectedInstance->setIconKey(dlg.selectedIconKey);
        auto icon = APPLICATION->icons()->getIcon(dlg.selectedIconKey);
        ui->actionChangeInstIcon->setIcon(icon);
        changeIconButton->setIcon(icon);
    }
}

void MainWindow::iconUpdated(QString icon)
{
    if (icon == m_currentInstIcon) {
        auto new_icon = APPLICATION->icons()->getIcon(m_currentInstIcon);
        ui->actionChangeInstIcon->setIcon(new_icon);
        changeIconButton->setIcon(new_icon);
    }
}

void MainWindow::updateInstanceToolIcon(QString new_icon)
{
    m_currentInstIcon = new_icon;
    auto icon = APPLICATION->icons()->getIcon(m_currentInstIcon);
    ui->actionChangeInstIcon->setIcon(icon);
    changeIconButton->setIcon(icon);
}

void MainWindow::setSelectedInstanceById(const QString& id)
{
    if (id.isNull())
        return;
    const QModelIndex index = APPLICATION->instances()->getInstanceIndexById(id);
    if (index.isValid()) {
        QModelIndex selectionIndex = proxymodel->mapFromSource(index);
        view->selectionModel()->setCurrentIndex(selectionIndex, QItemSelectionModel::ClearAndSelect);
        updateStatusCenter();
    }
}

void MainWindow::on_actionChangeInstGroup_triggered()
{
    if (!m_selectedInstance)
        return;

    InstanceId instId = m_selectedInstance->id();
    QString src(APPLICATION->instances()->getInstanceGroup(instId));

    QStringList groups = APPLICATION->instances()->getGroups();
    groups.prepend("");
    int index = groups.indexOf(src);
    bool ok = false;
    QString dst = QInputDialog::getItem(this, tr("Group name"), tr("Enter a new group name."), groups, index, true, &ok);
    dst = dst.simplified();

    if (ok) {
        APPLICATION->instances()->setInstanceGroup(instId, dst);
    }
}

void MainWindow::deleteGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    const int reply = QMessageBox::question(this, tr("Delete group"), tr("Are you sure you want to delete the group '%1'?").arg(group),
                                            QMessageBox::Yes | QMessageBox::No);
    if (reply == QMessageBox::Yes)
        APPLICATION->instances()->deleteGroup(group);
}

void MainWindow::renameGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    QString name = QInputDialog::getText(this, tr("Rename group"), tr("Enter a new group name."), QLineEdit::Normal, group);
    name = name.simplified();
    if (name.isNull() || name == group)
        return;

    const bool empty = name.isEmpty();
    const bool duplicate = APPLICATION->instances()->getGroups().contains(name, Qt::CaseInsensitive) && group.toLower() != name.toLower();

    if (empty || duplicate) {
        QMessageBox::warning(this, tr("Cannot rename group"), empty ? tr("Cannot set empty name.") : tr("Group already exists. :/"));
        return;
    }

    APPLICATION->instances()->renameGroup(group, name);
}

void MainWindow::undoTrashInstance()
{
    if (!APPLICATION->instances()->undoTrashInstance())
        QMessageBox::warning(
            this, tr("Failed to undo trashing instance"),
            tr("Some instances and shortcuts could not be restored.\nPlease check your trashbin to manually restore them."));
    ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
}

void MainWindow::on_actionViewLauncherRootFolder_triggered()
{
    DesktopServices::openPath(".");
}

void MainWindow::on_actionViewInstanceFolder_triggered()
{
    QString str = APPLICATION->settings()->get("InstanceDir").toString();
    DesktopServices::openPath(str);
}

void MainWindow::on_actionViewCentralModsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("CentralModsDir").toString(), true);
}

void MainWindow::on_actionViewSkinsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("SkinsDir").toString(), true);
}

void MainWindow::on_actionViewIconThemeFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path(), true);
}

void MainWindow::on_actionViewWidgetThemeFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getApplicationThemesFolder().path(), true);
}

void MainWindow::on_actionViewCatPackFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path(), true);
}

void MainWindow::on_actionViewIconsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->icons()->getDirectory(), true);
}

void MainWindow::on_actionViewLogsFolder_triggered()
{
    DesktopServices::openPath("logs", true);
}

void MainWindow::on_actionViewJavaFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->javaPath(), true);
}

void MainWindow::refreshInstances()
{
    APPLICATION->instances()->loadList();
}

void MainWindow::checkForUpdates()
{
    if (APPLICATION->updaterEnabled()) {
        APPLICATION->triggerUpdateCheck();
    } else {
        qWarning() << "Updater not set up. Cannot check for updates.";
    }
}

void MainWindow::on_actionSettings_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "global-settings");
}

void MainWindow::globalSettingsClosed()
{
    // FIXME: quick HACK to make this work. improve, optimize.
    APPLICATION->instances()->loadList();
    proxymodel->invalidate();
    proxymodel->sort(0);
    updateMainToolBar();
    updateLaunchButton();
    updateThemeMenu();
    updateStatusCenter();
    // This needs to be done to prevent UI elements disappearing in the event the config is changed
    // but Prism Launcher exits abnormally, causing the window state to never be saved:
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    update();
}

void MainWindow::on_actionEditInstance_triggered()
{
    if (!m_selectedInstance)
        return;

    if (m_selectedInstance->canEdit()) {
        APPLICATION->showInstanceWindow(m_selectedInstance);
    } else {
        CustomMessageBox::selectable(this, tr("Instance not editable"),
                                     tr("This instance is not editable. It may be broken, invalid, or too old. Check logs for details."),
                                     QMessageBox::Critical)
            ->show();
    }
}

void MainWindow::on_actionManageSkins_triggered()
{
    auto account = APPLICATION->accounts()->defaultAccount();

    if (account && (account->accountType() == AccountType::MSA) && !account->isActive()) {
        SkinManageDialog dialog(this, account);
        dialog.exec();
    }
}

void MainWindow::on_actionManageAccounts_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "accounts");
}

void MainWindow::on_actionReportBug_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.BUG_TRACKER_URL));
}

void MainWindow::on_actionClearMetadata_triggered()
{
    // This if contains side effects!
    if (!APPLICATION->metacache()->evictAll()) {
        CustomMessageBox::selectable(this, tr("Error"),
                                     tr("Metadata cache clear Failed!\nTo clear the metadata cache manually, press Folders -> View "
                                        "Launcher Root Folder, and after closing the launcher delete the folder named \"meta\"\n"),
                                     QMessageBox::Warning)
            ->show();
    }

    APPLICATION->metacache()->SaveNow();
}

#ifdef Q_OS_MAC
void MainWindow::on_actionAddToPATH_triggered()
{
    auto binaryPath = APPLICATION->applicationFilePath();
    auto targetPath = QString("/usr/local/bin/%1").arg(BuildConfig.LAUNCHER_APP_BINARY_NAME);
    qDebug() << "Symlinking" << binaryPath << "to" << targetPath;

    QStringList args;
    args << "-e";
    args << QString("do shell script \"mkdir -p /usr/local/bin && ln -sf '%1' '%2'\" with administrator privileges")
                .arg(binaryPath, targetPath);
    auto outcome = QProcess::execute("/usr/bin/osascript", args);
    if (!outcome) {
        QMessageBox::information(this, tr("Successfully added %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                                 tr("%1 was successfully added to your PATH. You can now start it by running `%2`.")
                                     .arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.LAUNCHER_APP_BINARY_NAME));
    } else {
        QMessageBox::critical(this, tr("Failed to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                              tr("An error occurred while trying to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }
}
#endif

void MainWindow::on_actionOpenWiki_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.WIKI_URL));
}

void MainWindow::on_actionMoreNews_triggered()
{
    auto entries = m_newsChecker->getNewsEntries();
    NewsDialog news_dialog(entries, this);
    news_dialog.exec();
}

void MainWindow::newsButtonClicked()
{
    auto entries = m_newsChecker->getNewsEntries();
    NewsDialog news_dialog(entries, this);
    news_dialog.toggleArticleList();
    news_dialog.exec();
}

void MainWindow::onCatChanged(int)
{
    setCatBackground(false);
}

void MainWindow::on_actionAbout_triggered()
{
    AboutDialog dialog(this);
    dialog.exec();
}

void MainWindow::on_actionDeleteInstance_triggered()
{
    if (!m_selectedInstance) {
        return;
    }

    if (m_selectedInstance->isRunning()) {
        CustomMessageBox::selectable(this, tr("Cannot Delete Running Instance"),
                                     tr("The selected instance is currently running and cannot be deleted. Please stop the instance before "
                                        "attempting to delete it."),
                                     QMessageBox::Warning, QMessageBox::Ok)
            ->exec();
        return;
    }
    auto id = m_selectedInstance->id();

    QString shortcutStr;
    auto shortcuts = m_selectedInstance->shortcuts();
    if (!shortcuts.isEmpty())
        shortcutStr = tr(" and its %n registered shortcut(s)", "", shortcuts.size());
    auto response = CustomMessageBox::selectable(this, tr("Confirm Deletion"),
                                                 tr("You are about to delete \"%1\"%2.\n"
                                                    "This may be permanent and will completely delete the instance.\n\n"
                                                    "Are you sure?")
                                                     .arg(m_selectedInstance->name(), shortcutStr),
                                                 QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                        ->exec();

    if (response != QMessageBox::Yes)
        return;

    if (!checkLinkedInstances(id, this, tr("Deleting")))
        return;

    if (APPLICATION->instances()->trashInstance(id)) {
        ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
    } else {
        APPLICATION->instances()->deleteInstance(id);
    }
    APPLICATION->settings()->set("SelectedInstance", QString());
    selectionBad();
}

void MainWindow::on_actionExportInstanceZip_triggered()
{
    if (m_selectedInstance) {
        ExportInstanceDialog dlg(m_selectedInstance, this);
        dlg.exec();
    }
}

void MainWindow::on_actionExportInstanceMrPack_triggered()
{
    if (m_selectedInstance) {
        auto instance = dynamic_cast<MinecraftInstance*>(m_selectedInstance);
        if (instance != nullptr) {
            ExportPackDialog dlg(instance, this);
            dlg.exec();
        }
    }
}

void MainWindow::on_actionExportInstanceFlamePack_triggered()
{
    if (m_selectedInstance) {
        auto instance = dynamic_cast<MinecraftInstance*>(m_selectedInstance);
        if (instance) {
            if (auto cmp = instance->getPackProfile()->getComponent("net.minecraft");
                cmp && cmp->getVersionFile() && cmp->getVersionFile()->type == "snapshot") {
                QMessageBox msgBox(this);
                msgBox.setText("Snapshots are currently not supported by CurseForge modpacks.");
                msgBox.exec();
                return;
            }
            ExportPackDialog dlg(instance, this, ModPlatform::ResourceProvider::FLAME);
            dlg.exec();
        }
    }
}

void MainWindow::on_actionRenameInstance_triggered()
{
    if (m_selectedInstance) {
        view->edit(view->currentIndex());
    }
}

void MainWindow::on_actionViewSelectedInstFolder_triggered()
{
    if (m_selectedInstance) {
        QString str = m_selectedInstance->instanceRoot();
        DesktopServices::openPath(QFileInfo(str));
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    // Save the window state and geometry.
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("MainWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    instanceToolbarSetting->set(QString::fromUtf8(ui->instanceToolBar->getVisibilityState().toBase64()));
    event->accept();
    emit isClosing();
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::instanceActivated(QModelIndex index)
{
    if (!index.isValid())
        return;
    QString id = index.data(InstanceList::InstanceIDRole).toString();
    BaseInstance* inst = APPLICATION->instances()->getInstanceById(id);
    if (!inst)
        return;

    activateInstance(inst);
}

void MainWindow::on_actionLaunchInstance_triggered()
{
    if (m_selectedInstance && !m_selectedInstance->isRunning()) {
        APPLICATION->launch(m_selectedInstance);
    }
}

void MainWindow::activateInstance(BaseInstance* instance)
{
    APPLICATION->launch(instance);
}

void MainWindow::on_actionKillInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->isRunning()) {
        APPLICATION->kill(m_selectedInstance);
    }
}

void MainWindow::on_actionCreateInstanceShortcut_triggered()
{
    if (!m_selectedInstance)
        return;

    CreateShortcutDialog shortcutDlg(m_selectedInstance, this);
    if (!shortcutDlg.exec())
        return;
    shortcutDlg.createShortcut();
}

void MainWindow::taskEnd()
{
    QObject* sender = QObject::sender();
    if (sender == m_versionLoadTask)
        m_versionLoadTask = NULL;

    sender->deleteLater();
}

void MainWindow::startTask(Task* task)
{
    connect(task, &Task::succeeded, this, &MainWindow::taskEnd);
    connect(task, &Task::failed, this, &MainWindow::taskEnd);
    task->start();
}

void MainWindow::instanceChanged(const QModelIndex& current, [[maybe_unused]] const QModelIndex& previous)
{
    if (!current.isValid()) {
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
    if (m_selectedInstance) {
        disconnect(m_selectedInstance, &BaseInstance::runningStatusChanged, this, &MainWindow::refreshCurrentInstance);
        disconnect(m_selectedInstance, &BaseInstance::profilerChanged, this, &MainWindow::refreshCurrentInstance);
    }
    QString id = current.data(InstanceList::InstanceIDRole).toString();
    m_selectedInstance = APPLICATION->instances()->getInstanceById(id);
    if (m_selectedInstance) {
        ui->instanceToolBar->setEnabled(true);
        setInstanceActionsEnabled(true);
        ui->actionLaunchInstance->setEnabled(m_selectedInstance->canLaunch());

        ui->actionKillInstance->setEnabled(m_selectedInstance->isRunning());
        ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
        renameButton->setText(m_selectedInstance->name());
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
        updateStatusCenter();
        updateInstanceToolIcon(m_selectedInstance->iconKey());

        updateLaunchButton();

        APPLICATION->settings()->set("SelectedInstance", m_selectedInstance->id());

        connect(m_selectedInstance, &BaseInstance::runningStatusChanged, this, &MainWindow::refreshCurrentInstance);
        connect(m_selectedInstance, &BaseInstance::profilerChanged, this, &MainWindow::refreshCurrentInstance);
    } else {
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
}

void MainWindow::instanceSelectRequest(QString id)
{
    setSelectedInstanceById(id);
}

void MainWindow::instanceDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    auto current = view->selectionModel()->currentIndex();
    QItemSelection test(topLeft, bottomRight);
    if (test.contains(current)) {
        instanceChanged(current, current);
    }
}

void MainWindow::selectionBad()
{
    // start by reseting everything...
    m_selectedInstance = nullptr;
    m_statusLeft->setText(tr("No instance selected"));

    statusBar()->clearMessage();
    ui->instanceToolBar->setEnabled(false);
    setInstanceActionsEnabled(false);
    updateLaunchButton();
    renameButton->setText(tr("Rename Instance"));
    updateInstanceToolIcon("grass");

    // ...and then see if we can enable the previously selected instance
    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());
}

void MainWindow::checkInstancePathForProblems()
{
    QString instanceFolder = APPLICATION->settings()->get("InstanceDir").toString();
    if (FS::checkProblemticPathJava(QDir(instanceFolder))) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'!\' and this is known to cause Java problems!"));
        warning.setInformativeText(tr("You have now two options: <br/>"
                                      " - change the instance folder in the settings <br/>"
                                      " - move this installation of %1 to a different folder")
                                       .arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
    auto tempFolderText =
        tr("This is a problem: <br/>"
           " - The launcher will likely be deleted without warning by the operating system <br/>"
           " - close the launcher now and extract it to a real location, not a temporary folder");
    QString pathfoldername = QDir(instanceFolder).absolutePath();
    if (pathfoldername.contains("Rar$", Qt::CaseInsensitive)) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'Rar$\' - that means you haven't extracted the launcher archive!"));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    } else if (pathfoldername.startsWith(QDir::tempPath()) || pathfoldername.contains("/TempState/")) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder is in a temporary folder: \'%1\'!").arg(QDir::tempPath()));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
}

void MainWindow::updateStatusCenter()
{
    m_statusCenter->setVisible(APPLICATION->settings()->get("ShowGlobalGameTime").toBool());

    int timePlayed = APPLICATION->instances()->getTotalPlayTime();
    if (timePlayed > 0) {
        m_statusCenter->setText(
            tr("Total playtime: %1")
                .arg(Time::prettifyDuration(timePlayed, APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool())));
    }
}
// "Instance actions" are actions that require an instance to be selected (i.e. "new instance" is not here)
// Actions that also require other conditions (e.g. a running instance) won't be changed.
void MainWindow::setInstanceActionsEnabled(bool enabled)
{
    ui->actionEditInstance->setEnabled(enabled);
    ui->actionChangeInstGroup->setEnabled(enabled);
    ui->actionViewSelectedInstFolder->setEnabled(enabled);
    ui->actionExportInstance->setEnabled(enabled);
    ui->actionDeleteInstance->setEnabled(enabled);
    ui->actionCopyInstance->setEnabled(enabled);
    ui->actionCreateInstanceShortcut->setEnabled(enabled);
}

void MainWindow::refreshCurrentInstance()
{
    auto current = view->selectionModel()->currentIndex();
    instanceChanged(current, current);
}
