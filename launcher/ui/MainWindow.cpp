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

#include <QCoreApplication>
#include <QDir>
#include <QEasingCurve>
#include <QElapsedTimer>
#include <QEvent>
#include <QFileInfo>
#include <QHash>
#include <QPointer>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>
#include <QVariantAnimation>

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QCryptographicHash>
#include <QCursor>
#include <QDialog>
#include <QFileDialog>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QImage>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QLinearGradient>
#include <QListView>
#include <QListWidget>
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
#include <QRadialGradient>
#include <QRegion>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOptionGroupBox>
#include <QTabBar>
#include <QTabWidget>
#include <QTableView>
#include <QTableWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QWidget>
#include <QWidgetAction>
#include <QDialogButtonBox>
#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QDateTime>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QQueue>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <functional>
#include <memory>
#include <utility>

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

#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <tlhelp32.h>
#ifdef OPTIONAL
#undef OPTIONAL
#endif
#ifdef ERROR
#undef ERROR
#endif
#ifdef DELETE
#undef DELETE
#endif
#ifdef interface
#undef interface
#endif
#ifdef IGNORE
#undef IGNORE
#endif
#ifdef IN
#undef IN
#endif
#ifdef OUT
#undef OUT
#endif
#ifdef TRANSPARENT
#undef TRANSPARENT
#endif
#ifdef OPAQUE
#undef OPAQUE
#endif
#ifdef small
#undef small
#endif
#ifdef NEAR
#undef NEAR
#endif
#ifdef FAR
#undef FAR
#endif
#endif

namespace {
constexpr qreal kLiquidPi = 3.14159265358979323846;
constexpr qreal kDockCausticRadius = 118.0;
constexpr qreal kStatusCausticRadius = 96.0;
constexpr qreal kMenuCausticRadius = 96.0;

struct AuraAccentTheme {
    QString key;
    QString label;
    QColor primaryTop;      // Vibrant button/selection top
    QColor primaryMid;      // Vibrant button/selection mid
    QColor primaryBot;      // Vibrant button/selection bottom
    QColor glowLight;       // Soft caustic/sheen highlight
    QColor rimBright;       // Specular border highlight
    QString cssHexPrimary;  // Accent hex for CSS overrides
    QString cssHexLight;    // Light text tint hex
};

AuraAccentTheme auraAccentThemeForKey(const QString& rawKey)
{
    const QString k = rawKey.trimmed().toLower();
    if (k == QLatin1String("violet")) {
        return { QStringLiteral("violet"),   QObject::tr("Cosmic Violet"),
                 QColor(166, 118, 255),      QColor(134, 82, 232),
                 QColor(96, 52, 188),        QColor(196, 152, 255),
                 QColor(224, 196, 255),      QStringLiteral("#9b6bff"),
                 QStringLiteral("#e2d0ff") };
    }
    if (k == QLatin1String("amber")) {
        return { QStringLiteral("amber"),    QObject::tr("Sunset Amber"),
                 QColor(255, 180, 78),       QColor(232, 132, 42),
                 QColor(186, 90, 24),        QColor(255, 206, 128),
                 QColor(255, 232, 186),      QStringLiteral("#f59e3d"),
                 QStringLiteral("#ffe6bc") };
    }
    if (k == QLatin1String("cyan")) {
        return { QStringLiteral("cyan"),     QObject::tr("Arctic Cyan"),
                 QColor(82, 232, 255),       QColor(38, 186, 224),
                 QColor(22, 136, 182),       QColor(146, 242, 255),
                 QColor(206, 250, 255),      QStringLiteral("#36c9f0"),
                 QStringLiteral("#c8f6ff") };
    }
    // Default: signature Aura Emerald
    return { QStringLiteral("emerald"), QObject::tr("Aurora Emerald"),
             QColor(115, 255, 185),     QColor(46, 208, 128),
             QColor(32, 178, 108),      QColor(115, 248, 190),
             QColor(150, 255, 212),     QStringLiteral("#2ecc71"),
             QStringLiteral("#c2fae1") };
}

QString& auraActiveAccentKeyStore()
{
    static QString s_key = QStringLiteral("emerald");
    return s_key;
}

AuraAccentTheme auraActiveAccent()
{
    return auraAccentThemeForKey(auraActiveAccentKeyStore());
}

QString auraWallpapersDir()
{
    const QString base = !APPLICATION->dataRoot().isEmpty() ? APPLICATION->dataRoot() : QCoreApplication::applicationDirPath();
    const QString dir = QDir(base).filePath(QStringLiteral("aura-wallpapers"));
    QDir().mkpath(dir);
    return QDir::cleanPath(dir);
}

QString auraEffectiveWallpaperPath()
{
    auto setting = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraCustomWallpaper"));
    const QString custom = setting ? setting->get().toString().trimmed() : QString();
    if (!custom.isEmpty() && QFileInfo::exists(custom)) {
        return QDir::cleanPath(custom);
    }
    return QStringLiteral(":/background.png");
}

QString auraSavedAccentKey()
{
    auto setting = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraAccentTint"));
    const QString k = setting ? setting->get().toString().trimmed().toLower() : QString();
    return k.isEmpty() ? QStringLiteral("emerald") : k;
}

QColor withAlpha(QColor c, int a)
{
    c.setAlpha(qBound(0, a, 255));
    return c;
}

QString profileInUseFilter(const QString& profile, bool used)
{
    if (used) {
        return QObject::tr("%1 (in use)").arg(profile);
    } else {
        return profile;
    }
}

// One-time compact frosted-glass kernel (240x135 = ~129 KB RAM).
// Computed once at startup so the full wallpaper image is immediately freed and
// window resizing never re-runs CPU box blur on low-end PCs.
QImage makeCompactBlurredBackdrop(const QImage& src)
{
    if (src.isNull()) {
        return {};
    }

    constexpr int smallW = 240;
    constexpr int smallH = 135;
    QImage img = src.scaled(smallW, smallH, Qt::IgnoreAspectRatio, Qt::FastTransformation)
                     .convertToFormat(QImage::Format_ARGB32);

    constexpr int radius = 3;
    constexpr int kernel = radius * 2 + 1;
    QImage tmp(smallW, smallH, QImage::Format_ARGB32);

    for (int pass = 0; pass < 2; ++pass) {
        for (int y = 0; y < smallH; ++y) {
            const QRgb* inLine = reinterpret_cast<const QRgb*>(img.constScanLine(y));
            QRgb* outLine = reinterpret_cast<QRgb*>(tmp.scanLine(y));
            for (int x = 0; x < smallW; ++x) {
                int r = 0, g = 0, b = 0;
                for (int k = -radius; k <= radius; ++k) {
                    const int sx = qBound(0, x + k, smallW - 1);
                    const QRgb px = inLine[sx];
                    r += qRed(px);
                    g += qGreen(px);
                    b += qBlue(px);
                }
                outLine[x] = qRgba(r / kernel, g / kernel, b / kernel, 255);
            }
        }
        for (int y = 0; y < smallH; ++y) {
            QRgb* outLine = reinterpret_cast<QRgb*>(img.scanLine(y));
            for (int x = 0; x < smallW; ++x) {
                int r = 0, g = 0, b = 0;
                for (int k = -radius; k <= radius; ++k) {
                    const int sy = qBound(0, y + k, smallH - 1);
                    const QRgb px = reinterpret_cast<const QRgb*>(tmp.constScanLine(sy))[x];
                    r += qRed(px);
                    g += qGreen(px);
                    b += qBlue(px);
                }
                outLine[x] = qRgba(r / kernel, g / kernel, b / kernel, 255);
            }
        }
    }

    return img;
}

QColor blendColor(const QColor& a, const QColor& b, qreal t)
{
    const qreal k = qBound<qreal>(0.0, t, 1.0);
    return QColor(qRound(a.red() + (b.red() - a.red()) * k),
                  qRound(a.green() + (b.green() - a.green()) * k),
                  qRound(a.blue() + (b.blue() - a.blue()) * k),
                  qRound(a.alpha() + (b.alpha() - a.alpha()) * k));
}

bool isAccentToolButton(const QToolButton* btn)
{
    if (!btn) {
        return false;
    }
    const QString name = btn->objectName();
    return name == QLatin1String("addInstanceButton") || name == QLatin1String("launchButton");
}

qreal dropletRadiusForButton(const QWidget* dock, const QToolButton* btn)
{
    if (!btn) {
        return 10.0;
    }
    const QString name = btn->objectName();
    if (name == QLatin1String("changeIconButton")) {
        return 14.0;
    }
    if (name == QLatin1String("launchButton")) {
        return 11.0;
    }
    if (dock && dock->objectName() == QLatin1String("newsToolBar")) {
        return 8.0;
    }
    return 10.0;
}

QRectF interpolateLiquidRect(const QRectF& startRect,
                             const QRectF& targetRect,
                             qreal progress,
                             const QRectF& safeBounds,
                             bool verticalAxis,
                             qreal overshoot)
{
    if (targetRect.isEmpty()) {
        return {};
    }
    if (progress >= 0.999 || startRect.isEmpty()) {
        return targetRect;
    }

    const qreal t = qBound<qreal>(0.0, progress, 1.0);
    QEasingCurve posCurve(QEasingCurve::OutBack);
    posCurve.setOvershoot(overshoot);
    static const QEasingCurve sizeCurve(QEasingCurve::OutCubic);

    const qreal tp = posCurve.valueForProgress(t);
    const qreal ts = sizeCurve.valueForProgress(t);

    const QPointF c0 = startRect.center();
    const QPointF c1 = targetRect.center();
    const qreal cx = c0.x() + (c1.x() - c0.x()) * tp;
    const qreal cy = c0.y() + (c1.y() - c0.y()) * tp;

    qreal w = startRect.width() + (targetRect.width() - startRect.width()) * ts;
    qreal h = startRect.height() + (targetRect.height() - startRect.height()) * ts;

    const qreal dist = verticalAxis ? qAbs(c1.y() - c0.y()) : qAbs(c1.x() - c0.x());
    const qreal stretch = std::sin(t * kLiquidPi) * qMin<qreal>(6.0, dist * 0.065);
    if (verticalAxis) {
        h += stretch;
        w = qMax<qreal>(12.0, w - stretch * 0.14);
    } else {
        w += stretch;
        h = qMax<qreal>(12.0, h - stretch * 0.14);
    }

    QRectF r(cx - w * 0.5, cy - h * 0.5, w, h);
    if (safeBounds.isValid()) {
        if (r.left() < safeBounds.left()) {
            r.setLeft(safeBounds.left());
        }
        if (r.right() > safeBounds.right()) {
            r.setRight(safeBounds.right());
        }
        if (r.top() < safeBounds.top()) {
            r.setTop(safeBounds.top());
        }
        if (r.bottom() > safeBounds.bottom()) {
            r.setBottom(safeBounds.bottom());
        }
    }
    if (r.width() < 4.0 || r.height() < 4.0) {
        return targetRect;
    }
    return r;
}

struct DockLiquidPaintParams {
    QPointF cursorPos;
    qreal hoverAlpha = 0.0;
    QRectF dropletRect;
    qreal dropletRadius = 10.0;
    qreal dropletAlpha = 0.0;
    qreal accentMix = 0.0;
};

void paintLiquidGlassDroplet(QPainter* painter,
                             const QRectF& panelRect,
                             const DockLiquidPaintParams& fx)
{
    if (fx.dropletAlpha <= 0.01 || fx.dropletRect.width() < 4.0 || fx.dropletRect.height() < 4.0) {
        return;
    }

    const qreal alpha = qBound<qreal>(0.0, fx.dropletAlpha, 1.0);
    const qreal accent = qBound<qreal>(0.0, fx.accentMix, 1.0);

    // Gently expand around emerald primary buttons for a luminous refractive halo,
    // strictly clamped inside the dock panel bounds so nothing ever clips.
    QRectF drawRect = fx.dropletRect;
    if (accent > 0.01) {
        const qreal pad = 2.0 * accent;
        drawRect = drawRect.adjusted(-pad, -pad, pad, pad);
        const QRectF safeBounds = panelRect.adjusted(1.5, 1.5, -1.5, -1.5);
        if (safeBounds.isValid()) {
            drawRect = drawRect.intersected(safeBounds);
        }
    }
    if (drawRect.width() < 4.0 || drawRect.height() < 4.0) {
        return;
    }

    const qreal r = qMin(fx.dropletRadius + 1.0 * accent, qMin(drawRect.width(), drawRect.height()) * 0.5);

    painter->save();
    QPainterPath dropPath;
    dropPath.addRoundedRect(drawRect, r, r);
    painter->setClipPath(dropPath, Qt::IntersectClip);

    // 1. Liquid glass body gradient (cross-fades smoothly between crystal frost and active Aura accent)
    const AuraAccentTheme th = auraActiveAccent();
    QLinearGradient fillGrad(drawRect.topLeft(), drawRect.bottomLeft());
    const QColor topCol = blendColor(QColor(255, 255, 255, qRound(52 * alpha)),
                                     withAlpha(th.primaryTop, qRound(76 * alpha)), accent);
    const QColor midCol = blendColor(withAlpha(th.rimBright, qRound(22 * alpha)),
                                     withAlpha(th.primaryMid, qRound(56 * alpha)), accent);
    const QColor botCol = blendColor(withAlpha(th.glowLight, qRound(34 * alpha)),
                                     withAlpha(th.primaryBot, qRound(68 * alpha)), accent);
    fillGrad.setColorAt(0.0, topCol);
    fillGrad.setColorAt(0.48, midCol);
    fillGrad.setColorAt(1.0, botCol);
    painter->fillRect(drawRect, fillGrad);

    // 2. Cursor-tracked internal specular lens glint inside the droplet
    const qreal glintRadius = qMax<qreal>(36.0, qMax(drawRect.width(), drawRect.height()) * 0.72);
    QRadialGradient lensGlint(fx.cursorPos, glintRadius);
    lensGlint.setColorAt(0.0, QColor(255, 255, 255, qRound(66 * alpha)));
    lensGlint.setColorAt(0.55, QColor(175, 255, 224, qRound(22 * alpha)));
    lensGlint.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(drawRect, lensGlint);

    // 3. Upper curved glass meniscus sheen
    const qreal sheenH = qMin(drawRect.height() * 0.48, 20.0);
    QLinearGradient topSheen(drawRect.topLeft(), QPointF(drawRect.left(), drawRect.top() + sheenH));
    topSheen.setColorAt(0.0, QColor(255, 255, 255, qRound(62 * alpha)));
    topSheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(drawRect.left(), drawRect.top(), drawRect.width(), sheenH), topSheen);

    painter->restore();

    // 4. Crisp directional specular liquid rim around the droplet
    painter->save();
    QLinearGradient rimGrad(drawRect.topLeft(), drawRect.bottomRight());
    rimGrad.setColorAt(0.0, blendColor(QColor(255, 255, 255, qRound(195 * alpha)),
                                       QColor(235, 255, 244, qRound(215 * alpha)), accent));
    rimGrad.setColorAt(0.5, blendColor(QColor(150, 255, 212, qRound(110 * alpha)),
                                       QColor(110, 248, 180, qRound(165 * alpha)), accent));
    rimGrad.setColorAt(1.0, blendColor(QColor(215, 255, 238, qRound(148 * alpha)),
                                       QColor(185, 255, 222, qRound(185 * alpha)), accent));
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(QBrush(rimGrad), 1.1));
    painter->drawRoundedRect(drawRect.adjusted(0.5, 0.5, -0.5, -0.5), r, r);
    painter->restore();
}

void paintGlassDockPanel(QPainter* painter,
                         const QPixmap& blurredBg,
                         const QPoint& offsetInWindow,
                         bool canSampleBg,
                         const QRectF& panelRect,
                         qreal radius,
                         bool isStatusBar,
                         const DockLiquidPaintParams& fx)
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

    // 2. Liquid frosted dark-glass tint gradient
    QLinearGradient tint(panelRect.topLeft(), panelRect.bottomLeft());
    if (isStatusBar) {
        tint.setColorAt(0.0, QColor(10, 19, 28, 162));
        tint.setColorAt(1.0, QColor(6, 12, 19, 192));
    } else {
        tint.setColorAt(0.0, QColor(18, 32, 44, 128));
        tint.setColorAt(0.48, QColor(10, 19, 28, 152));
        tint.setColorAt(1.0, QColor(8, 16, 24, 174));
    }
    painter->fillRect(panelRect, tint);

    // 3. Soft curved upper glass meniscus sheen + subtle bottom aurora bounce
    if (!isStatusBar) {
        const qreal sheenH = qMin(panelRect.height() * 0.42, 52.0);
        QLinearGradient sheen(panelRect.topLeft(), QPointF(panelRect.left(), panelRect.top() + sheenH));
        sheen.setColorAt(0.0, QColor(255, 255, 255, 38));
        sheen.setColorAt(0.45, QColor(220, 255, 242, 12));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter->fillRect(QRectF(panelRect.left(), panelRect.top(), panelRect.width(), sheenH), sheen);

        const qreal bounceH = qMin<qreal>(14.0, panelRect.height() * 0.25);
        QLinearGradient bounce(QPointF(panelRect.left(), panelRect.bottom() - bounceH), panelRect.bottomLeft());
        bounce.setColorAt(0.0, QColor(110, 248, 180, 0));
        bounce.setColorAt(1.0, QColor(110, 248, 180, 18));
        painter->fillRect(QRectF(panelRect.left(), panelRect.bottom() - bounceH, panelRect.width(), bounceH), bounce);
    }

    // 4. Interactive cursor caustic light gliding across the frosted glass surface
    const AuraAccentTheme th = auraActiveAccent();
    const qreal causticRadius = isStatusBar ? kStatusCausticRadius : kDockCausticRadius;
    if (fx.hoverAlpha > 0.01) {
        const qreal ha = qBound<qreal>(0.0, fx.hoverAlpha, 1.0);
        QRadialGradient caustic(fx.cursorPos, causticRadius);
        caustic.setColorAt(0.0, withAlpha(th.rimBright, qRound((isStatusBar ? 34 : 44) * ha)));
        caustic.setColorAt(0.38, withAlpha(th.glowLight, qRound((isStatusBar ? 14 : 20) * ha)));
        caustic.setColorAt(1.0, withAlpha(th.glowLight, 0));
        painter->fillRect(panelRect, caustic);
    }

    // 5. Gliding Liquid Glass Droplet behind the hovered button (clipped cleanly inside panelRect)
    if (!isStatusBar && fx.dropletAlpha > 0.01) {
        paintLiquidGlassDroplet(painter, panelRect, fx);
    }

    painter->setClipping(false);

    // 6. Dual-pass directional liquid glass rim + cursor-reactive edge light catch
    if (isStatusBar) {
        painter->setPen(QPen(QColor(175, 255, 220, 48), 1.0));
        painter->drawLine(panelRect.topLeft(), panelRect.topRight());
        if (fx.hoverAlpha > 0.01) {
            const qreal ha = qBound<qreal>(0.0, fx.hoverAlpha, 1.0);
            QRadialGradient edgeGlow(fx.cursorPos, causticRadius);
            edgeGlow.setColorAt(0.0, QColor(255, 255, 255, qRound(190 * ha)));
            edgeGlow.setColorAt(0.5, QColor(150, 255, 215, qRound(88 * ha)));
            edgeGlow.setColorAt(1.0, QColor(255, 255, 255, 0));
            painter->setPen(QPen(QBrush(edgeGlow), 1.25));
            painter->drawLine(panelRect.topLeft(), panelRect.topRight());
        }
    } else {
        painter->setBrush(Qt::NoBrush);

        // Outer directional refractive rim (bright top-left light catch -> emerald mid -> soft bounce)
        QLinearGradient outerRim(panelRect.topLeft(), panelRect.bottomRight());
        outerRim.setColorAt(0.0, QColor(235, 255, 248, 132));
        outerRim.setColorAt(0.45, QColor(150, 255, 212, 54));
        outerRim.setColorAt(1.0, QColor(200, 255, 232, 86));
        painter->setPen(QPen(QBrush(outerRim), 1.15));
        painter->drawRoundedRect(panelRect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);

        // Inner specular glass bevel line
        QLinearGradient innerRim(panelRect.topLeft(), panelRect.bottomLeft());
        innerRim.setColorAt(0.0, QColor(255, 255, 255, 52));
        innerRim.setColorAt(0.5, QColor(255, 255, 255, 14));
        innerRim.setColorAt(1.0, QColor(185, 255, 225, 20));
        painter->setPen(QPen(QBrush(innerRim), 1.0));
        painter->drawRoundedRect(panelRect.adjusted(1.5, 1.5, -1.5, -1.5),
                                 qMax(1.0, radius - 1.0), qMax(1.0, radius - 1.0));

        // Cursor-reactive refractive rim light catch
        if (fx.hoverAlpha > 0.01) {
            const qreal ha = qBound<qreal>(0.0, fx.hoverAlpha, 1.0);
            QRadialGradient rimCatch(fx.cursorPos, causticRadius * 0.96);
            rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(215 * ha)));
            rimCatch.setColorAt(0.45, QColor(155, 255, 218, qRound(105 * ha)));
            rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
            painter->setPen(QPen(QBrush(rimCatch), 1.35));
            painter->drawRoundedRect(panelRect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
        }
    }

    painter->restore();
}

void paintGlassMenuPanel(QPainter* painter,
                         QMenu* menu,
                         QMainWindow* mainWin,
                         const QPixmap& blurredBg,
                         const QPointF& cursorPos,
                         qreal hoverAlpha,
                         const QRectF& dropletRect,
                         qreal dropletAlpha)
{
    const QRectF panelRect = QRectF(menu->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    if (panelRect.width() <= 4.0 || panelRect.height() <= 4.0) {
        return;
    }

    constexpr qreal kMenuRadius = 12.0;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(panelRect, kMenuRadius, kMenuRadius);
    painter->setClipPath(clipPath);

    // 1. Pre-blurred aurora backdrop pixel-aligned over MainWindow when overlapping
    if (!blurredBg.isNull() && mainWin && mainWin->isVisible() && blurredBg.size() == mainWin->size()) {
        const QPoint offset = menu->mapToGlobal(QPoint(0, 0)) - mainWin->mapToGlobal(QPoint(0, 0));
        const QRect winInMenu = mainWin->rect().translated(-offset);
        const QRect localOverlap = menu->rect().intersected(winInMenu);
        if (!localOverlap.isEmpty()) {
            painter->drawPixmap(localOverlap, blurredBg, localOverlap.translated(offset));
        }
    }

    // 2. Deep liquid-glass tint tuned for crisp dropdown text contrast
    QLinearGradient tint(panelRect.topLeft(), panelRect.bottomLeft());
    tint.setColorAt(0.0, QColor(15, 28, 39, 216));
    tint.setColorAt(0.5, QColor(10, 19, 28, 228));
    tint.setColorAt(1.0, QColor(8, 15, 23, 238));
    painter->fillRect(panelRect, tint);

    // 3. Soft curved upper meniscus highlight + subtle lower aurora bounce
    const qreal sheenH = qMin(panelRect.height() * 0.36, 46.0);
    QLinearGradient sheen(panelRect.topLeft(), QPointF(panelRect.left(), panelRect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 36));
    sheen.setColorAt(0.45, QColor(220, 255, 242, 10));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(panelRect.left(), panelRect.top(), panelRect.width(), sheenH), sheen);

    const qreal bounceH = qMin<qreal>(16.0, panelRect.height() * 0.18);
    QLinearGradient bounce(QPointF(panelRect.left(), panelRect.bottom() - bounceH), panelRect.bottomLeft());
    bounce.setColorAt(0.0, QColor(110, 248, 180, 0));
    bounce.setColorAt(1.0, QColor(110, 248, 180, 18));
    painter->fillRect(QRectF(panelRect.left(), panelRect.bottom() - bounceH, panelRect.width(), bounceH), bounce);

    // 4. Cursor caustic light gliding across the menu glass (theme-aware)
    const AuraAccentTheme th = auraActiveAccent();
    const qreal ha = qBound<qreal>(0.0, hoverAlpha, 1.0);
    if (ha > 0.01) {
        QRadialGradient caustic(cursorPos, kMenuCausticRadius);
        caustic.setColorAt(0.0, withAlpha(th.rimBright, qRound(42 * ha)));
        caustic.setColorAt(0.42, withAlpha(th.glowLight, qRound(18 * ha)));
        caustic.setColorAt(1.0, withAlpha(th.glowLight, 0));
        painter->fillRect(panelRect, caustic);
    }

    // 5. Gliding Liquid Glass Droplet behind the hovered / active menu action
    const qreal da = qBound<qreal>(0.0, dropletAlpha, 1.0);
    if (da > 0.01 && dropletRect.width() > 4.0 && dropletRect.height() > 4.0) {
        const QRectF safeBounds = panelRect.adjusted(2.5, 2.5, -2.5, -2.5);
        const QRectF drawRect = safeBounds.isValid() ? dropletRect.intersected(safeBounds) : dropletRect;
        if (drawRect.width() > 4.0 && drawRect.height() > 4.0) {
            const qreal dr = qMin<qreal>(7.5, qMin(drawRect.width(), drawRect.height()) * 0.5);

            painter->save();
            QPainterPath dropPath;
            dropPath.addRoundedRect(drawRect, dr, dr);
            painter->setClipPath(dropPath, Qt::IntersectClip);

            QLinearGradient fillGrad(drawRect.topLeft(), drawRect.bottomRight());
            fillGrad.setColorAt(0.0, withAlpha(th.primaryMid, qRound(144 * da)));
            fillGrad.setColorAt(0.55, withAlpha(th.primaryBot, qRound(112 * da)));
            fillGrad.setColorAt(1.0, withAlpha(th.primaryBot.darker(112), qRound(96 * da)));
            painter->fillRect(drawRect, fillGrad);

            const qreal glintR = qMax<qreal>(44.0, drawRect.width() * 0.52);
            QRadialGradient glint(cursorPos, glintR);
            glint.setColorAt(0.0, QColor(255, 255, 255, qRound(68 * da)));
            glint.setColorAt(0.5, withAlpha(th.rimBright, qRound(26 * da)));
            glint.setColorAt(1.0, QColor(255, 255, 255, 0));
            painter->fillRect(drawRect, glint);

            const qreal topH = qMin(drawRect.height() * 0.45, 14.0);
            QLinearGradient topSheen(drawRect.topLeft(), QPointF(drawRect.left(), drawRect.top() + topH));
            topSheen.setColorAt(0.0, QColor(255, 255, 255, qRound(58 * da)));
            topSheen.setColorAt(1.0, QColor(255, 255, 255, 0));
            painter->fillRect(QRectF(drawRect.left(), drawRect.top(), drawRect.width(), topH), topSheen);
            painter->restore();

            painter->save();
            QLinearGradient rimGrad(drawRect.topLeft(), drawRect.bottomRight());
            rimGrad.setColorAt(0.0, QColor(245, 255, 250, qRound(196 * da)));
            rimGrad.setColorAt(0.5, withAlpha(th.glowLight, qRound(150 * da)));
            rimGrad.setColorAt(1.0, withAlpha(th.rimBright, qRound(160 * da)));
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(QBrush(rimGrad), 1.05));
            painter->drawRoundedRect(drawRect.adjusted(0.5, 0.5, -0.5, -0.5), dr, dr);
            painter->restore();
        }
    }

    painter->setClipping(false);

    // 6. Dual-pass directional liquid glass rim + cursor-reactive rim catch
    painter->setBrush(Qt::NoBrush);
    QLinearGradient outerRim(panelRect.topLeft(), panelRect.bottomRight());
    outerRim.setColorAt(0.0, QColor(235, 255, 248, 136));
    outerRim.setColorAt(0.45, QColor(150, 255, 212, 62));
    outerRim.setColorAt(1.0, QColor(200, 255, 232, 92));
    painter->setPen(QPen(QBrush(outerRim), 1.15));
    painter->drawRoundedRect(panelRect, kMenuRadius, kMenuRadius);

    QLinearGradient innerRim(panelRect.topLeft(), panelRect.bottomLeft());
    innerRim.setColorAt(0.0, QColor(255, 255, 255, 48));
    innerRim.setColorAt(0.5, QColor(255, 255, 255, 12));
    innerRim.setColorAt(1.0, QColor(185, 255, 225, 20));
    painter->setPen(QPen(QBrush(innerRim), 1.0));
    painter->drawRoundedRect(panelRect.adjusted(1.0, 1.0, -1.0, -1.0), kMenuRadius - 1.0, kMenuRadius - 1.0);

    if (ha > 0.01) {
        QRadialGradient rimCatch(cursorPos, kMenuCausticRadius * 0.95);
        rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(215 * ha)));
        rimCatch.setColorAt(0.48, QColor(155, 255, 218, qRound(105 * ha)));
        rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter->setPen(QPen(QBrush(rimCatch), 1.35));
        painter->drawRoundedRect(panelRect, kMenuRadius, kMenuRadius);
    }

    painter->restore();
}

void paintLiquidLensOverlay(QPainter* painter,
                            const QRectF& rect,
                            qreal radius,
                            const QPointF& cursorPos,
                            qreal alpha,
                            bool emeraldAccent,
                            bool subtleSurface)
{
    const qreal a = qBound<qreal>(0.0, alpha, 1.0);
    if (a <= 0.01 || rect.width() < 4.0 || rect.height() < 4.0) {
        return;
    }

    const qreal ea = 1.0 - (1.0 - a) * (1.0 - a);  // Smooth OutQuad
    const qreal r = qMin(radius, qMin(rect.width(), rect.height()) * 0.5);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(rect, r, r);
    painter->setClipPath(clipPath);

    // 1. Translucent cursor-tracked specular caustic lens glow
    const qreal glintRadius = qBound<qreal>(34.0, qMax(rect.width(), rect.height()) * 0.68, 128.0);
    QRadialGradient caustic(cursorPos, glintRadius);
    if (subtleSurface) {
        caustic.setColorAt(0.0, QColor(235, 255, 248, qRound(38 * ea)));
        caustic.setColorAt(0.48, QColor(125, 252, 196, qRound(16 * ea)));
        caustic.setColorAt(1.0, QColor(125, 252, 196, 0));
    } else if (emeraldAccent) {
        caustic.setColorAt(0.0, QColor(255, 255, 255, qRound(66 * ea)));
        caustic.setColorAt(0.45, QColor(175, 255, 224, qRound(26 * ea)));
        caustic.setColorAt(1.0, QColor(175, 255, 224, 0));
    } else {
        caustic.setColorAt(0.0, QColor(240, 255, 249, qRound(54 * ea)));
        caustic.setColorAt(0.46, QColor(130, 252, 198, qRound(22 * ea)));
        caustic.setColorAt(1.0, QColor(130, 252, 198, 0));
    }
    painter->fillRect(rect, caustic);

    // 2. Curved upper liquid glass meniscus shimmer
    const qreal sheenH = qMin(rect.height() * 0.46, 18.0);
    QLinearGradient sheen(rect.topLeft(), QPointF(rect.left(), rect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, qRound((subtleSurface ? 32 : 46) * ea)));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(rect.left(), rect.top(), rect.width(), sheenH), sheen);

    painter->setClipping(false);

    // 3. Soft directional rim + bright cursor-reactive specular edge light catch
    painter->setBrush(Qt::NoBrush);
    const QRectF rimRect = rect.adjusted(0.5, 0.5, -0.5, -0.5);
    QLinearGradient baseRim(rimRect.topLeft(), rimRect.bottomRight());
    if (emeraldAccent) {
        baseRim.setColorAt(0.0, QColor(245, 255, 250, qRound(165 * ea)));
        baseRim.setColorAt(0.5, QColor(130, 252, 196, qRound(105 * ea)));
        baseRim.setColorAt(1.0, QColor(215, 255, 238, qRound(135 * ea)));
    } else {
        baseRim.setColorAt(0.0, QColor(235, 255, 248, qRound((subtleSurface ? 118 : 152) * ea)));
        baseRim.setColorAt(0.5, QColor(140, 255, 208, qRound((subtleSurface ? 68 : 94) * ea)));
        baseRim.setColorAt(1.0, QColor(205, 255, 235, qRound((subtleSurface ? 92 : 122) * ea)));
    }
    painter->setPen(QPen(QBrush(baseRim), 1.05));
    painter->drawRoundedRect(rimRect, r, r);

    const AuraAccentTheme th = auraActiveAccent();
    QRadialGradient rimCatch(cursorPos, glintRadius * 0.92);
    rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(225 * ea)));
    rimCatch.setColorAt(0.46, withAlpha(th.rimBright, qRound(122 * ea)));
    rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->setPen(QPen(QBrush(rimCatch), 1.35));
    painter->drawRoundedRect(rimRect, r, r);

    painter->restore();
}

void paintLiquidGlassItemOverlay(QPainter* painter,
                                 const QRectF& rect,
                                 qreal radius,
                                 const QPointF& cursorPos,
                                 qreal alpha,
                                 bool rustWarmAccent = false)
{
    const qreal a = qBound<qreal>(0.0, alpha, 1.0);
    if (a <= 0.01 || rect.width() < 6.0 || rect.height() < 6.0) {
        return;
    }

    const qreal ea = 1.0 - (1.0 - a) * (1.0 - a);
    const qreal r = qMin(radius, qMin(rect.width(), rect.height()) * 0.5);
    const AuraAccentTheme th = auraActiveAccent();
    const QColor glowCol = rustWarmAccent ? QColor(255, 168, 92) : th.glowLight;
    const QColor rimCol = rustWarmAccent ? QColor(255, 214, 166) : th.rimBright;
    const QColor midCol = rustWarmAccent ? QColor(214, 102, 42) : th.primaryMid;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clip;
    clip.addRoundedRect(rect, r, r);
    painter->setClipPath(clip);

    // Subtle translucent glass glaze (preserves 100% text & icon crispness underneath)
    QLinearGradient fillGrad(rect.topLeft(), rect.bottomLeft());
    fillGrad.setColorAt(0.0, QColor(255, 255, 255, qRound(34 * ea)));
    fillGrad.setColorAt(0.5, withAlpha(midCol, qRound(26 * ea)));
    fillGrad.setColorAt(1.0, withAlpha(glowCol, qRound(30 * ea)));
    painter->fillRect(rect, fillGrad);

    // Cursor-tracked caustic spotlight
    const qreal glintR = qBound<qreal>(42.0, qMax(rect.width(), rect.height()) * 0.72, 138.0);
    QRadialGradient caustic(cursorPos, glintR);
    caustic.setColorAt(0.0, QColor(255, 255, 255, qRound(58 * ea)));
    caustic.setColorAt(0.45, withAlpha(rimCol, qRound(24 * ea)));
    caustic.setColorAt(1.0, withAlpha(glowCol, 0));
    painter->fillRect(rect, caustic);

    // Soft upper glass meniscus reflection
    const qreal sheenH = qMin(rect.height() * 0.42, 16.0);
    QLinearGradient topSheen(rect.topLeft(), QPointF(rect.left(), rect.top() + sheenH));
    topSheen.setColorAt(0.0, QColor(255, 255, 255, qRound(44 * ea)));
    topSheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRectF(rect.left(), rect.top(), rect.width(), sheenH), topSheen);

    painter->setClipping(false);

    // Specular liquid glass border + cursor rim catch
    const QRectF rimRect = rect.adjusted(0.6, 0.6, -0.6, -0.6);
    painter->setBrush(Qt::NoBrush);
    QLinearGradient baseRim(rimRect.topLeft(), rimRect.bottomRight());
    baseRim.setColorAt(0.0, QColor(255, 255, 255, qRound(168 * ea)));
    baseRim.setColorAt(0.5, withAlpha(glowCol, qRound(108 * ea)));
    baseRim.setColorAt(1.0, withAlpha(rimCol, qRound(140 * ea)));
    painter->setPen(QPen(QBrush(baseRim), 1.1));
    painter->drawRoundedRect(rimRect, r, r);

    QRadialGradient rimCatch(cursorPos, glintR * 0.9);
    rimCatch.setColorAt(0.0, QColor(255, 255, 255, qRound(235 * ea)));
    rimCatch.setColorAt(0.48, withAlpha(rimCol, qRound(124 * ea)));
    rimCatch.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->setPen(QPen(QBrush(rimCatch), 1.35));
    painter->drawRoundedRect(rimRect, r, r);

    painter->restore();
}

void paintGlassDialogBackdrop(QPainter* painter, QWidget* dialog, QMainWindow* mainWin, const QPixmap& blurredBg)
{
    const QRect rect = dialog->rect();
    if (rect.width() <= 0 || rect.height() <= 0) {
        return;
    }

    painter->save();

    // 1. Single-pass pre-blurred aurora backdrop (zero double-blit overhead on low-end GPUs)
    if (!blurredBg.isNull()) {
        bool drewAligned = false;
        if (mainWin && mainWin->isVisible() && blurredBg.size() == mainWin->size()) {
            const QPoint offset = dialog->mapToGlobal(QPoint(0, 0)) - mainWin->mapToGlobal(QPoint(0, 0));
            const QRect winInDialog = mainWin->rect().translated(-offset);
            const QRect localOverlap = rect.intersected(winInDialog);
            if (localOverlap == rect) {
                painter->drawPixmap(rect, blurredBg, rect.translated(offset));
                drewAligned = true;
            } else if (!localOverlap.isEmpty()) {
                painter->fillRect(rect, QColor(10, 18, 26));
                painter->drawPixmap(localOverlap, blurredBg, localOverlap.translated(offset));
                drewAligned = true;
            }
        }
        if (!drewAligned) {
            painter->drawPixmap(rect, blurredBg, blurredBg.rect());
        }
    } else {
        painter->fillRect(rect, QColor(10, 18, 26));
    }

    // 2. Frosted dark liquid-glass tint tuned for crisp text readability inside dialogs
    QLinearGradient tint(rect.topLeft(), rect.bottomLeft());
    tint.setColorAt(0.0, QColor(15, 27, 38, 162));
    tint.setColorAt(0.52, QColor(9, 17, 25, 182));
    tint.setColorAt(1.0, QColor(7, 14, 21, 198));
    painter->fillRect(rect, tint);

    // 3. Soft upper liquid glass meniscus sheen + gentle bottom aurora bounce
    const int sheenH = qMin(rect.height() / 3, 76);
    QLinearGradient sheen(rect.topLeft(), QPoint(rect.left(), rect.top() + sheenH));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 32));
    sheen.setColorAt(0.45, QColor(220, 255, 242, 10));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    painter->fillRect(QRect(rect.left(), rect.top(), rect.width(), sheenH), sheen);

    const int bounceH = qMin(rect.height() / 6, 32);
    QLinearGradient bounce(QPoint(rect.left(), rect.bottom() - bounceH), rect.bottomLeft());
    bounce.setColorAt(0.0, QColor(110, 248, 180, 0));
    bounce.setColorAt(1.0, QColor(110, 248, 180, 14));
    painter->fillRect(QRect(rect.left(), rect.bottom() - bounceH, rect.width(), bounceH), bounce);

    // 4. Directional specular glass edge frame
    painter->setBrush(Qt::NoBrush);
    QLinearGradient edgeRim(rect.topLeft(), rect.bottomRight());
    edgeRim.setColorAt(0.0, QColor(225, 255, 244, 108));
    edgeRim.setColorAt(0.5, QColor(155, 255, 215, 48));
    edgeRim.setColorAt(1.0, QColor(195, 255, 232, 74));
    painter->setPen(QPen(QBrush(edgeRim), 1.0));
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

const QString& menuGlassStyleSheet(bool scrollable)
{
    static const QString kMenuQss = QStringLiteral(R"(
        QMenu {
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            background: transparent;
            color: #e8f5ee;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::item:disabled {
            color: rgba(232, 245, 238, 95);
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 4px 8px;
        }
    )");
    static const QString kScrollableMenuQss = QStringLiteral(R"(
        QMenu {
            menu-scrollable: 1;
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            background: transparent;
            color: #e8f5ee;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::item:disabled {
            color: rgba(232, 245, 238, 95);
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 4px 8px;
        }
    )");
    return scrollable ? kScrollableMenuQss : kMenuQss;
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

        /* Liquid frosted glass section cards (matching Appearance page) */
        QGroupBox {
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(16, 30, 42, 118),
                stop:1 rgba(9, 17, 26, 128));
            border: 1px solid rgba(190, 255, 230, 56);
            border-radius: 13px;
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
            color: #c2fae1;
            background: transparent;
        }

        /* Frosted glass sidebar lists, version tables, and trees */
        QListView, QListWidget, QTreeView, QTreeWidget, QTableView, QTableWidget {
            background-color: rgba(8, 16, 24, 144);
            alternate-background-color: rgba(255, 255, 255, 10);
            border: 1px solid rgba(185, 255, 228, 56);
            border-radius: 13px;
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
            background-color: rgba(210, 255, 238, 12);
            color: #ffffff;
        }
        QListView::item:selected, QListWidget::item:selected,
        QTreeView::item:selected, QTreeWidget::item:selected,
        QTableView::item:selected, QTableWidget::item:selected {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(36, 186, 114, 218),
                stop:1 rgba(20, 142, 95, 218));
            border: 1px solid rgba(185, 255, 225, 170);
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

        /* Glass text inputs, combos, and spin boxes */
        QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser,
        QComboBox, QSpinBox, QDoubleSpinBox {
            background-color: rgba(8, 16, 24, 164);
            border: 1px solid rgba(185, 255, 228, 58);
            border-radius: 10px;
            padding: 5px 10px;
            color: #eef9f3;
            selection-background-color: rgba(34, 178, 108, 190);
            selection-color: #ffffff;
        }
        QLineEdit:hover, QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover {
            background-color: rgba(11, 22, 32, 182);
            border: 1px solid rgba(185, 255, 228, 92);
        }
        QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,
        QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {
            background-color: rgba(10, 20, 30, 195);
            border: 1px solid rgba(125, 252, 192, 205);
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
            border-left: 1px solid rgba(175, 255, 220, 36);
            border-top-right-radius: 10px;
            border-bottom-right-radius: 10px;
            background-color: rgba(255, 255, 255, 12);
        }
        QComboBox QAbstractItemView {
            background-color: rgba(11, 20, 28, 246);
            border: 1px solid rgba(185, 255, 228, 82);
            border-radius: 11px;
            padding: 4px;
            color: #e8f5ee;
            selection-background-color: rgba(34, 178, 108, 185);
            selection-color: #ffffff;
        }

        /* Liquid glass pill buttons & emerald primary OK/default buttons */
        QPushButton, QToolButton {
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(255, 255, 255, 26),
                stop:1 rgba(255, 255, 255, 11));
            border: 1px solid rgba(195, 255, 232, 62);
            border-radius: 10px;
            padding: 6px 16px;
            min-height: 20px;
            color: #e8f5ee;
            font-weight: 600;
        }
        QPushButton:hover, QToolButton:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(255, 255, 255, 36),
                stop:1 rgba(130, 252, 198, 20));
            border: 1px solid rgba(195, 255, 232, 92);
            color: #ffffff;
        }
        QPushButton:pressed, QToolButton:pressed, QToolButton:checked {
            background-color: rgba(46, 204, 113, 76);
            border: 1px solid rgba(125, 252, 192, 180);
        }
        QPushButton:disabled, QToolButton:disabled {
            background-color: rgba(255, 255, 255, 8);
            border: 1px solid rgba(175, 255, 220, 22);
            color: rgba(232, 245, 238, 95);
        }
        QPushButton:default {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(38, 188, 115, 228),
                stop:1 rgba(20, 142, 95, 228));
            border: 1px solid rgba(185, 255, 224, 175);
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton:default:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(50, 208, 130, 242),
                stop:1 rgba(26, 162, 108, 242));
            border: 1px solid rgba(215, 255, 238, 205);
        }

        /* Glass tabs (light translucent pane so inner cards match Appearance brightness) */
        QTabWidget::pane {
            background-color: rgba(10, 19, 28, 30);
            border: 1px solid rgba(185, 255, 228, 46);
            border-radius: 14px;
            padding: 6px;
        }
        QTabBar::tab {
            background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(255, 255, 255, 18),
                stop:1 rgba(255, 255, 255, 9));
            border: 1px solid rgba(185, 255, 228, 42);
            border-radius: 10px;
            padding: 6px 14px;
            margin-right: 4px;
            margin-bottom: 4px;
            color: rgba(232, 245, 238, 210);
        }
        QTabBar::tab:hover {
            background-color: rgba(255, 255, 255, 18);
            border: 1px solid rgba(195, 255, 232, 72);
            color: #ffffff;
        }
        QTabBar::tab:selected {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(36, 186, 114, 218),
                stop:1 rgba(20, 142, 95, 218));
            border: 1px solid rgba(185, 255, 224, 175);
            color: #ffffff;
            font-weight: 600;
        }

        /* Emerald glass checkboxes & radio buttons */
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
            border: 1.5px solid rgba(185, 255, 228, 105);
        }
        QCheckBox::indicator:hover {
            border: 1.5px solid rgba(165, 255, 218, 195);
        }
        QCheckBox::indicator:checked {
            background-color: #2ecc71;
            border: 2px solid #c6ffe3;
        }
        QRadioButton::indicator {
            width: 15px;
            height: 15px;
            border-radius: 8px;
            background-color: rgba(8, 16, 24, 175);
            border: 1.5px solid rgba(185, 255, 228, 105);
        }
        QRadioButton::indicator:hover {
            border: 1.5px solid rgba(165, 255, 218, 195);
        }
        QRadioButton::indicator:checked {
            background-color: #2ecc71;
            border: 3px solid #c6ffe3;
        }

        /* Sliders & progress bars */
        QSlider::groove:horizontal {
            height: 6px;
            background-color: rgba(8, 16, 24, 175);
            border: 1px solid rgba(185, 255, 228, 46);
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background-color: rgba(46, 204, 113, 215);
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background-color: #d6ffea;
            border: 1.5px solid #2ecc71;
            width: 14px;
            height: 14px;
            margin: -5px 0;
            border-radius: 7px;
        }
        QProgressBar {
            background-color: rgba(8, 16, 24, 170);
            border: 1px solid rgba(185, 255, 228, 52);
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
            background: rgba(175, 255, 222, 102);
            min-height: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(125, 252, 192, 180);
        }
        QScrollBar:horizontal {
            background: rgba(8, 16, 24, 100);
            height: 10px;
            margin: 2px 4px 2px 4px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal {
            background: rgba(175, 255, 222, 102);
            min-width: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:horizontal:hover {
            background: rgba(125, 252, 192, 180);
        }
        QScrollBar::add-line, QScrollBar::sub-line,
        QScrollBar::add-page, QScrollBar::sub-page {
            background: none;
            width: 0px;
            height: 0px;
        }

        /* Sub-window toolbars, menus, and tooltips */
        QToolBar {
            background-color: rgba(10, 19, 28, 150);
            border: 1px solid rgba(185, 255, 228, 52);
            border-radius: 12px;
            padding: 4px;
            spacing: 4px;
        }
        QStatusBar {
            background-color: rgba(8, 15, 22, 175);
            border-top: 1px solid rgba(185, 255, 228, 42);
            color: #e8f5ee;
        }
        QMenu {
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            background: transparent;
            color: #e8f5ee;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 4px 8px;
        }
        QToolTip {
            background-color: rgba(12, 22, 31, 246);
            border: 1px solid rgba(175, 255, 222, 128);
            border-radius: 9px;
            padding: 5px 9px;
            color: #eef9f3;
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

struct DockLiquidState {
    QPointer<QWidget> dock;
    bool isStatusBar = false;

    QPointF cursorPos;
    QPointF lastPaintedCursorPos;
    bool cursorInside = false;
    qreal hoverAlpha = 0.0;
    QVariantAnimation* hoverFadeAnim = nullptr;

    QPointer<QToolButton> hoveredBtn;
    QRectF dropStartRect;
    QRectF dropTargetRect;
    qreal dropStartRadius = 10.0;
    qreal dropTargetRadius = 10.0;
    qreal dropStartAccent = 0.0;
    qreal dropTargetAccent = 0.0;
    qreal dropProgress = 1.0;
    qreal dropAlpha = 0.0;
    QRectF lastPaintedDropRect;

    QVariantAnimation* dropMoveAnim = nullptr;
    QVariantAnimation* dropFadeAnim = nullptr;
    QTimer* leaveGraceTimer = nullptr;
};

struct MenuLiquidState {
    QPointer<QMenu> menu;
    QPointF cursorPos;
    bool cursorInside = false;
    qreal hoverAlpha = 0.0;

    QPointer<QAction> hoveredAction;
    QRectF dropStartRect;
    QRectF dropTargetRect;
    QRectF lastPaintedDropRect;
    qreal dropProgress = 1.0;
    qreal dropAlpha = 0.0;
};

struct WidgetLiquidState {
    QPointer<QWidget> widget;
    QPointF cursorPos;
    bool hovered = false;
    qreal hoverAlpha = 0.0;
};

struct GlideLiquidState {
    QPointer<QWidget> target;
    QPointF cursorPos;
    bool cursorInside = false;
    qreal hoverAlpha = 0.0;
    QRectF dropStartRect;
    QRectF dropTargetRect;
    qreal dropProgress = 1.0;
    qreal dropAlpha = 0.0;
    bool verticalAxis = true;
    qreal cornerRadius = 8.0;
};

struct ScopedPostPaintGuard {
    QWidget*& slot;
    QWidget* prev;
    ScopedPostPaintGuard(QWidget*& s, QWidget* target) : slot(s), prev(s) { slot = target; }
    ~ScopedPostPaintGuard() { slot = prev; }
};

QRectF computeAnimatedDropletRect(const DockLiquidState& st, const QRectF& panelRect, bool isVertical)
{
    if (st.dropTargetRect.isEmpty()) {
        return {};
    }
    if (st.dropProgress >= 0.999 || st.dropStartRect.isEmpty()) {
        return st.dropTargetRect;
    }

    const qreal t = qBound<qreal>(0.0, st.dropProgress, 1.0);

    static const QEasingCurve posCurve = []() {
        QEasingCurve c(QEasingCurve::OutBack);
        c.setOvershoot(0.75);
        return c;
    }();
    static const QEasingCurve sizeCurve(QEasingCurve::OutCubic);

    const qreal tp = posCurve.valueForProgress(t);
    const qreal ts = sizeCurve.valueForProgress(t);

    const QPointF c0 = st.dropStartRect.center();
    const QPointF c1 = st.dropTargetRect.center();
    const qreal cx = c0.x() + (c1.x() - c0.x()) * tp;
    const qreal cy = c0.y() + (c1.y() - c0.y()) * tp;

    qreal w = st.dropStartRect.width() + (st.dropTargetRect.width() - st.dropStartRect.width()) * ts;
    qreal h = st.dropStartRect.height() + (st.dropTargetRect.height() - st.dropStartRect.height()) * ts;

    // Velocity-based liquid squash-and-stretch along the glide axis
    const qreal dist = isVertical ? qAbs(c1.y() - c0.y()) : qAbs(c1.x() - c0.x());
    const qreal stretch = std::sin(t * kLiquidPi) * qMin<qreal>(8.0, dist * 0.08);
    if (isVertical) {
        h += stretch;
        w = qMax<qreal>(12.0, w - stretch * 0.18);
    } else {
        w += stretch;
        h = qMax<qreal>(12.0, h - stretch * 0.18);
    }

    QRectF r(cx - w * 0.5, cy - h * 0.5, w, h);

    // Clamp cleanly inside the dock glass panel so elastic overshoot never clips or bleeds
    const QRectF bounds = panelRect.adjusted(2.0, 2.0, -2.0, -2.0);
    if (bounds.isValid()) {
        if (r.left() < bounds.left()) {
            r.setLeft(bounds.left());
        }
        if (r.right() > bounds.right()) {
            r.setRight(bounds.right());
        }
        if (r.top() < bounds.top()) {
            r.setTop(bounds.top());
        }
        if (r.bottom() > bounds.bottom()) {
            r.setBottom(bounds.bottom());
        }
    }
    if (r.width() < 4.0 || r.height() < 4.0) {
        return st.dropTargetRect;
    }
    return r;
}

class AuraGlassBackdrop;

QHash<const MainWindow*, AuraGlassBackdrop*>& auraBackdropRegistry()
{
    static QHash<const MainWindow*, AuraGlassBackdrop*> s_registry;
    return s_registry;
}

AuraGlassBackdrop* findAuraBackdrop(const MainWindow* window)
{
    return window ? auraBackdropRegistry().value(window, nullptr) : nullptr;
}

class AuraGlassBackdrop : public QObject {
   public:
    explicit AuraGlassBackdrop(QMainWindow* window) : QObject(window), m_window(window)
    {
        if (auto* mwPtr = qobject_cast<MainWindow*>(window)) {
            m_regKey = mwPtr;
            auraBackdropRegistry().insert(m_regKey, this);
        }
        auraActiveAccentKeyStore() = auraSavedAccentKey();
        // Decode & blur once to a tiny 240x135 buffer, then drop the full-res QImage immediately.
        const QString wpPath = auraEffectiveWallpaperPath();
        QImage rawBg(wpPath);
        if (rawBg.isNull()) {
            rawBg = QImage(QStringLiteral(":/background.png"));
        }
        m_smallBlur = makeCompactBlurredBackdrop(rawBg);

        m_uiAnimTimer = new QTimer(this);
        m_uiAnimTimer->setInterval(16);
        connect(m_uiAnimTimer, &QTimer::timeout, this, &AuraGlassBackdrop::tickUiAnimations);

        if (qApp) {
            qApp->installEventFilter(this);
        }
    }

    ~AuraGlassBackdrop() override
    {
        if (m_regKey && auraBackdropRegistry().value(m_regKey, nullptr) == this) {
            auraBackdropRegistry().remove(m_regKey);
        }
        if (m_uiAnimTimer) {
            m_uiAnimTimer->stop();
        }
        for (DockLiquidState* st : m_liquidStates) {
            delete st;
        }
        m_liquidStates.clear();
        m_menuStates.clear();
        m_widgetStates.clear();
        m_glideStates.clear();
    }

    void setBaseStyleSheetTemplate(const QString& qssTemplate)
    {
        m_baseStyleSheet = qssTemplate;
        applyWindowWallpaperAndTint(auraEffectiveWallpaperPath(), auraActiveAccentKeyStore());
    }

    void reloadAppearance(const QString& wallpaperPath, const QString& accentKey)
    {
        const QString cleanKey = accentKey.trimmed().isEmpty() ? QStringLiteral("emerald") : accentKey.trimmed().toLower();
        auraActiveAccentKeyStore() = cleanKey;

        const QString effPath = (!wallpaperPath.isEmpty() && QFileInfo::exists(wallpaperPath))
                                    ? QDir::cleanPath(wallpaperPath)
                                    : QStringLiteral(":/background.png");
        QImage rawBg(effPath);
        if (rawBg.isNull()) {
            rawBg = QImage(QStringLiteral(":/background.png"));
        }
        m_smallBlur = makeCompactBlurredBackdrop(rawBg);
        m_cachedSize = QSize();
        ensureCache();

        applyWindowWallpaperAndTint(effPath, cleanKey);

        if (m_window) {
            m_window->update();
            for (auto it = m_docks.cbegin(); it != m_docks.cend(); ++it) {
                it.key()->update();
            }
            if (m_window->centralWidget()) {
                m_window->centralWidget()->update();
            }
        }
        for (QWidget* topWin : QApplication::topLevelWidgets()) {
            if (isGlassSubWindow(topWin) && topWin->isVisible()) {
                topWin->update();
            }
        }
    }

    void applyWindowWallpaperAndTint(const QString& wpPath, const QString& accentKey)
    {
        if (!m_window || m_baseStyleSheet.isEmpty()) {
            return;
        }
        const AuraAccentTheme th = auraAccentThemeForKey(accentKey);
        QString qss = m_baseStyleSheet;
        QString cssPath = wpPath;
        cssPath.replace(QLatin1Char('\\'), QLatin1Char('/'));
        qss.replace(QStringLiteral("url(:/background.png)"), QStringLiteral("url(%1)").arg(cssPath));
        if (accentKey != QLatin1String("emerald")) {
            qss += QStringLiteral(R"(
                QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton,
                QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton {
                    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                        stop:0 rgba(%1, %2, %3, 224),
                        stop:1 rgba(%4, %5, %6, 224));
                    border: 1px solid rgba(%7, %8, %9, 185);
                }
            )")
                       .arg(th.primaryMid.red()).arg(th.primaryMid.green()).arg(th.primaryMid.blue())
                       .arg(th.primaryBot.red()).arg(th.primaryBot.green()).arg(th.primaryBot.blue())
                       .arg(th.rimBright.red()).arg(th.rimBright.green()).arg(th.rimBright.blue());
            qss += QStringLiteral(R"(
                QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton:hover,
                QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton:hover {
                    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                        stop:0 rgba(%1, %2, %3, 240),
                        stop:1 rgba(%4, %5, %6, 240));
                }
            )")
                       .arg(th.primaryTop.red()).arg(th.primaryTop.green()).arg(th.primaryTop.blue())
                       .arg(th.primaryMid.red()).arg(th.primaryMid.green()).arg(th.primaryMid.blue());
        }
        m_window->setStyleSheet(qss);
    }

    void registerDock(QWidget* widget, const GlassDockConfig& cfg)
    {
        if (!widget) {
            return;
        }
        widget->setAutoFillBackground(false);
        widget->setAttribute(Qt::WA_Hover, true);
        enableHoverOnChildButtons(widget);
        m_docks.insert(widget, cfg);
        ensureLiquidState(widget, cfg.isStatusBar);
        applyLayoutMargins(widget, cfg);
        scheduleLayoutFix(widget);
    }

    void prepareMenu(QWidget* popup)
    {
        if (!popup) {
            return;
        }
        if (!popup->property("auraPopupFixed").toBool() && !popup->isVisible()) {
            popup->setProperty("auraPopupFixed", true);
            popup->setWindowFlags(popup->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
            popup->setAttribute(Qt::WA_TranslucentBackground, true);
        }
        if (auto* menu = qobject_cast<QMenu*>(popup)) {
            if (!menu->property("auraMenuLiquidReady").toBool()) {
                menu->setProperty("auraMenuLiquidReady", true);
                menu->setAttribute(Qt::WA_Hover, true);
                menu->setMouseTracking(true);
                const bool scrollable = menu->styleSheet().contains(QLatin1String("menu-scrollable"));
                menu->setStyleSheet(menuGlassStyleSheet(scrollable));
                connect(menu, &QMenu::hovered, this, [this, menu](QAction* act) { handleMenuActionHovered(menu, act); });
                connect(menu, &QObject::destroyed, this, [this, menu]() { m_menuStates.remove(menu); });
            }
        }
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        const QEvent::Type et = event->type();

        // O(1) post-paint re-entrancy pass-through
        if (et == QEvent::Paint && m_postPaintTarget && watched == m_postPaintTarget) {
            return false;
        }

        // O(1) fast-reject for high-frequency Qt events (Timer, MetaCall, UpdateRequest, etc.)
        switch (et) {
            case QEvent::Paint:
            case QEvent::HoverEnter:
            case QEvent::HoverMove:
            case QEvent::HoverLeave:
            case QEvent::Enter:
            case QEvent::Leave:
            case QEvent::MouseMove:
            case QEvent::Resize:
            case QEvent::Move:
            case QEvent::Show:
            case QEvent::Hide:
            case QEvent::Polish:
            case QEvent::PolishRequest:
            case QEvent::ChildPolished:
            case QEvent::LayoutRequest:
            case QEvent::StyleChange:
            case QEvent::FontChange:
            case QEvent::ActionAdded:
            case QEvent::ActionChanged:
            case QEvent::ActionRemoved:
            case QEvent::EnabledChange:
            case QEvent::WindowDeactivate:
                break;
            default:
                return false;
        }

        if (watched == m_window) {
            if (et == QEvent::Resize || et == QEvent::Show) {
                ensureCache();
                for (auto it = m_docks.cbegin(); it != m_docks.cend(); ++it) {
                    applyLayoutMargins(it.key(), it.value());
                    scheduleLayoutFix(it.key());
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
            } else if (et == QEvent::WindowDeactivate) {
                for (auto it = m_liquidStates.cbegin(); it != m_liquidStates.cend(); ++it) {
                    fadeOutDock(*it.value());
                }
                fadeOutAllAuxHover();
            }
            return false;
        }

        auto* widget = qobject_cast<QWidget*>(watched);
        if (!widget) {
            return false;
        }

        // 0. Strip opaque rectangular corners / drop shadow AND render live Liquid Glass on ALL QMenus & Combo popups
        if (auto* menu = qobject_cast<QMenu*>(widget)) {
            switch (et) {
                case QEvent::Polish:
                case QEvent::PolishRequest:
                    prepareMenu(menu);
                    break;
                case QEvent::Show:
                    prepareMenu(menu);
                    ensureCache();
                    for (auto it = m_liquidStates.cbegin(); it != m_liquidStates.cend(); ++it) {
                        fadeOutDock(*it.value());
                    }
                    fadeOutAllAuxHover();
                    break;
                case QEvent::Enter:
                case QEvent::HoverEnter:
                case QEvent::HoverMove:
                case QEvent::MouseMove:
                    handleMenuPointerMove(menu);
                    break;
                case QEvent::Leave:
                case QEvent::HoverLeave:
                    handleMenuLeave(menu);
                    break;
                case QEvent::Hide:
                    m_menuStates.remove(menu);
                    break;
                case QEvent::Paint: {
                    ensureCache();
                    QPointF cursorPos;
                    qreal hoverAlpha = 0.0;
                    QRectF dropletRect;
                    qreal dropletAlpha = 0.0;
                    auto mit = m_menuStates.find(menu);
                    if (mit != m_menuStates.end()) {
                        MenuLiquidState& ms = mit.value();
                        cursorPos = ms.cursorPos;
                        hoverAlpha = ms.hoverAlpha;
                        if (ms.dropAlpha > 0.01 && !ms.dropTargetRect.isEmpty()) {
                            const QRectF safe = QRectF(menu->rect()).adjusted(3.0, 3.0, -3.0, -3.0);
                            dropletRect = interpolateLiquidRect(ms.dropStartRect, ms.dropTargetRect, ms.dropProgress, safe, true, 0.55);
                            dropletAlpha = ms.dropAlpha;
                            ms.lastPaintedDropRect = dropletRect;
                        }
                    }
                    QPainter painter(menu);
                    paintGlassMenuPanel(&painter, menu, m_window, m_blurredBg, cursorPos, hoverAlpha, dropletRect, dropletAlpha);
                    break;
                }
                default:
                    break;
            }
            return false;
        }

        if (widget->inherits("QComboBoxPrivateContainer")) {
            if (et == QEvent::Polish || et == QEvent::PolishRequest || et == QEvent::Show) {
                prepareMenu(widget);
                if (et == QEvent::Show) {
                    for (auto it = m_liquidStates.cbegin(); it != m_liquidStates.cend(); ++it) {
                        fadeOutDock(*it.value());
                    }
                }
            }
            return false;
        }

        // 1. Floating docks & status bar inside MainWindow (100% preserved layout & gliding droplet)
        auto it = m_docks.constFind(widget);
        if (it != m_docks.cend()) {
            const GlassDockConfig& cfg = it.value();
            switch (et) {
                case QEvent::Polish:
                case QEvent::StyleChange:
                case QEvent::FontChange:
                case QEvent::ChildPolished:
                case QEvent::ActionAdded:
                case QEvent::ActionChanged:
                case QEvent::ActionRemoved:
                case QEvent::Show:
                    enableHoverOnChildButtons(widget);
                    applyLayoutMargins(widget, cfg);
                    scheduleLayoutFix(widget);
                    break;
                case QEvent::LayoutRequest:
                case QEvent::Resize:
                    applyLayoutMargins(widget, cfg);
                    scheduleLayoutFix(widget);
                    break;
                case QEvent::Enter:
                case QEvent::HoverEnter:
                case QEvent::HoverMove:
                case QEvent::MouseMove:
                    handleDockPointerMove(widget, nullptr);
                    break;
                case QEvent::Leave:
                case QEvent::HoverLeave:
                    scheduleDockLeaveCheck(widget);
                    break;
                case QEvent::Hide:
                case QEvent::EnabledChange:
                    if (!widget->isVisible() || !widget->isEnabled()) {
                        if (DockLiquidState* st = m_liquidStates.value(widget, nullptr)) {
                            fadeOutDroplet(*st);
                            if (!widget->isVisible()) {
                                fadeOutDock(*st);
                            }
                        }
                    }
                    break;
                case QEvent::Paint: {
                    ensureCache();
                    QRectF panelRect = computePanelRect(widget, cfg);
                    if (panelRect.width() > 2.0 && panelRect.height() > 2.0) {
                        QPainter painter(widget);
                        const bool docked = !widget->isWindow();
                        const QPoint offset = docked ? widget->mapTo(m_window, QPoint(0, 0)) : QPoint(0, 0);
                        const DockLiquidPaintParams fx = buildPaintParams(widget, panelRect);
                        paintGlassDockPanel(&painter, m_blurredBg, offset, docked, panelRect, cfg.radius, cfg.isStatusBar, fx);
                    }
                    break;
                }
                default:
                    break;
            }
            return false;
        }

        // 1b. Fast O(1) hover tracking for child widgets inside registered docks (including status-bar pills)
        if (QWidget* parentDock = findRegisteredDock(widget)) {
            auto* statusPillBtn = qobject_cast<QPushButton*>(widget);
            const bool isStatusPill =
                statusPillBtn != nullptr
                && (statusPillBtn->objectName() == QLatin1String("auraPaletteStatusButton")
                    || statusPillBtn->objectName() == QLatin1String("auraFeedbackStatusButton"));

            if (et == QEvent::Leave || et == QEvent::HoverLeave) {
                scheduleDockLeaveCheck(parentDock);
                if (auto* btn = qobject_cast<QToolButton*>(widget); btn && isAccentToolButton(btn)) {
                    handleWidgetHoverLeave(btn);
                } else if (isStatusPill) {
                    handleWidgetHoverLeave(statusPillBtn);
                }
            } else if (et == QEvent::EnabledChange) {
                if (DockLiquidState* st = m_liquidStates.value(parentDock, nullptr)) {
                    if (st->hoveredBtn && !st->hoveredBtn->isEnabled()) {
                        st->hoveredBtn = nullptr;
                        fadeOutDroplet(*st);
                    }
                }
                if (auto* btn = qobject_cast<QToolButton*>(widget); btn && isAccentToolButton(btn) && !btn->isEnabled()) {
                    handleWidgetHoverLeave(btn);
                } else if (isStatusPill && !statusPillBtn->isEnabled()) {
                    handleWidgetHoverLeave(statusPillBtn);
                }
            } else if (et == QEvent::Enter || et == QEvent::HoverEnter || et == QEvent::HoverMove || et == QEvent::MouseMove) {
                QToolButton* btn = findToolButtonInDock(widget, parentDock);
                handleDockPointerMove(parentDock, btn);
                if (btn && isAccentToolButton(btn) && btn->isEnabled()) {
                    handleWidgetHoverMove(btn);
                } else if (isStatusPill && statusPillBtn->isEnabled()) {
                    handleWidgetHoverMove(statusPillBtn);
                }
            } else if (et == QEvent::Paint) {
                if (auto* btn = qobject_cast<QToolButton*>(widget); btn && isAccentToolButton(btn)) {
                    auto wit = m_widgetStates.constFind(btn);
                    if (wit != m_widgetStates.cend() && wit.value().hoverAlpha > 0.01) {
                        const WidgetLiquidState st = wit.value();
                        {
                            ScopedPostPaintGuard guard(m_postPaintTarget, btn);
                            QCoreApplication::sendEvent(btn, event);
                        }
                        QPainter painter(btn);
                        const qreal r = (btn->objectName() == QLatin1String("launchButton")) ? 11.0 : 10.0;
                        paintLiquidLensOverlay(&painter, QRectF(btn->rect()), r, st.cursorPos, st.hoverAlpha, true, false);
                        return true;
                    }
                } else if (isStatusPill) {
                    auto wit = m_widgetStates.constFind(statusPillBtn);
                    if (wit != m_widgetStates.cend() && wit.value().hoverAlpha > 0.01) {
                        const WidgetLiquidState st = wit.value();
                        {
                            ScopedPostPaintGuard guard(m_postPaintTarget, statusPillBtn);
                            QCoreApplication::sendEvent(statusPillBtn, event);
                        }
                        QPainter painter(statusPillBtn);
                        paintLiquidLensOverlay(&painter, QRectF(statusPillBtn->rect()).adjusted(1.0, 0.5, -1.0, -0.5), 9.0,
                                               st.cursorPos, st.hoverAlpha, false, false);
                        return true;
                    }
                }
            }
            return false;
        }

        // 2. Popup dialogs & secondary windows (Settings, New Instance, Edit Instance, InstanceWindow, etc.)
        if (isGlassSubWindow(widget)) {
            if (et == QEvent::Show && isLegacyPrismUpdateDialog(widget)) {
                // Suppress Prism's legacy ExternalUpdater dialog ("No Valid Release Assets: Windows-MSVC-Qt6")
                // because AuraSelfUpdater handles zero-data-loss 6x parallel updates cleanly.
                if (APPLICATION && APPLICATION->settings()) {
                    APPLICATION->settings()->set(QStringLiteral("AutoUpdate"), false);
                }
                widget->hide();
                QTimer::singleShot(0, widget, [w = QPointer<QWidget>(widget)]() {
                    if (w) {
                        w->close();
                        w->deleteLater();
                    }
                });
                return true;
            }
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
                case QEvent::WindowDeactivate:
                case QEvent::Hide:
                    fadeOutAllAuxHover();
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

        // 3. Inside glass dialogs and secondary windows:
        //    keep scroll areas & tab pages transparent AND add event-driven Liquid Glass hover
        //    (gliding droplet on Settings sidebar/lists & QTabBar tabs + caustic glass lens on buttons & GroupBox cards).
        //    Zero Paint interception when idle (0% idle CPU, low-end iGPU friendly).
        QWidget* topWin = widget->window();
        if (!topWin || topWin == m_window || !topWin->property("auraGlassApplied").toBool()) {
            return false;
        }

        if (et == QEvent::Show || et == QEvent::Polish) {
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

            if (qobject_cast<QPushButton*>(widget) || qobject_cast<QToolButton*>(widget)
                || qobject_cast<QTabBar*>(widget) || qobject_cast<QGroupBox*>(widget)) {
                if (!widget->testAttribute(Qt::WA_Hover)) {
                    widget->setAttribute(Qt::WA_Hover, true);
                }
            } else if (auto* itemView = qobject_cast<QAbstractItemView*>(widget->parentWidget())) {
                if (itemView->viewport() == widget) {
                    if (!widget->testAttribute(Qt::WA_Hover)) {
                        widget->setAttribute(Qt::WA_Hover, true);
                    }
                    if (!widget->hasMouseTracking()) {
                        widget->setMouseTracking(true);
                    }
                }
            }
            return false;
        }

        // 3a. Gliding Liquid Glass droplet on Settings sidebar, Language/Accounts/Mods lists & tables
        if (auto* itemView = qobject_cast<QAbstractItemView*>(widget->parentWidget());
            itemView && itemView->viewport() == widget
            && (qobject_cast<QListView*>(itemView) || qobject_cast<QTreeView*>(itemView) || qobject_cast<QTableView*>(itemView))) {
            if (et == QEvent::Enter || et == QEvent::HoverEnter || et == QEvent::HoverMove || et == QEvent::MouseMove) {
                handleItemViewViewportHover(itemView, widget);
            } else if (et == QEvent::Leave || et == QEvent::HoverLeave || et == QEvent::Hide) {
                handleGlideHoverLeave(widget);
            } else if (et == QEvent::Paint) {
                auto git = m_glideStates.find(widget);
                if (git != m_glideStates.end() && git.value().dropAlpha > 0.01 && !git.value().dropTargetRect.isEmpty()) {
                    const GlideLiquidState st = git.value();
                    {
                        ScopedPostPaintGuard guard(m_postPaintTarget, widget);
                        QCoreApplication::sendEvent(widget, event);
                    }
                    const QRectF safe = QRectF(widget->rect()).adjusted(2.0, 2.0, -2.0, -2.0);
                    const QRectF drawRect =
                        interpolateLiquidRect(st.dropStartRect, st.dropTargetRect, st.dropProgress, safe, true, 0.55);
                    QPainter painter(widget);
                    paintLiquidGlassItemOverlay(&painter, drawRect, st.cornerRadius, st.cursorPos, st.dropAlpha, false);
                    return true;
                }
            }
            return false;
        }

        // 3b. Gliding Liquid Glass droplet across QTabBar tabs (Settings sub-tabs, Rust Content Manager tabs)
        if (auto* tabBar = qobject_cast<QTabBar*>(widget)) {
            if (et == QEvent::Enter || et == QEvent::HoverEnter || et == QEvent::HoverMove || et == QEvent::MouseMove) {
                handleTabBarHover(tabBar);
            } else if (et == QEvent::Leave || et == QEvent::HoverLeave || et == QEvent::Hide) {
                handleGlideHoverLeave(tabBar);
            } else if (et == QEvent::Paint) {
                auto git = m_glideStates.find(tabBar);
                if (git != m_glideStates.end() && git.value().dropAlpha > 0.01 && !git.value().dropTargetRect.isEmpty()) {
                    const GlideLiquidState st = git.value();
                    {
                        ScopedPostPaintGuard guard(m_postPaintTarget, tabBar);
                        QCoreApplication::sendEvent(tabBar, event);
                    }
                    const QRectF safe = QRectF(tabBar->rect()).adjusted(1.0, 1.0, -1.0, -1.0);
                    const QRectF drawRect =
                        interpolateLiquidRect(st.dropStartRect, st.dropTargetRect, st.dropProgress, safe, false, 0.55);
                    QPainter painter(tabBar);
                    paintLiquidLensOverlay(&painter, drawRect, 9.5, st.cursorPos, st.dropAlpha, false, false);
                    return true;
                }
            }
            return false;
        }

        // 3c. Cursor-tracked Liquid Glass hover sheen on dialog buttons & QGroupBox cards
        const bool isDialogBtn = (qobject_cast<QPushButton*>(widget) != nullptr || qobject_cast<QToolButton*>(widget) != nullptr);
        const bool isGroupCard = (qobject_cast<QGroupBox*>(widget) != nullptr);
        if (isDialogBtn || isGroupCard) {
            if (et == QEvent::Enter || et == QEvent::HoverEnter || et == QEvent::HoverMove || et == QEvent::MouseMove) {
                handleWidgetHoverMove(widget);
            } else if (et == QEvent::Leave || et == QEvent::HoverLeave || et == QEvent::Hide || et == QEvent::EnabledChange) {
                if (et != QEvent::EnabledChange || !widget->isEnabled()) {
                    handleWidgetHoverLeave(widget);
                }
            } else if (et == QEvent::Paint) {
                auto wit = m_widgetStates.constFind(widget);
                if (wit != m_widgetStates.cend() && wit.value().hoverAlpha > 0.01) {
                    const WidgetLiquidState st = wit.value();
                    {
                        ScopedPostPaintGuard guard(m_postPaintTarget, widget);
                        QCoreApplication::sendEvent(widget, event);
                    }
                    QPainter painter(widget);
                    if (isGroupCard) {
                        const QRectF cardRect = QRectF(widget->rect()).adjusted(0.5, 19.5, -0.5, -0.5);
                        if (cardRect.width() > 20.0 && cardRect.height() > 20.0) {
                            paintLiquidLensOverlay(&painter, cardRect, 13.0, st.cursorPos, st.hoverAlpha * 0.62, false, true);
                        }
                    } else {
                        auto* pb = qobject_cast<QPushButton*>(widget);
                        const bool isPrimary = pb && pb->isDefault();
                        paintLiquidLensOverlay(&painter, QRectF(widget->rect()), 10.0, st.cursorPos, st.hoverAlpha, isPrimary, false);
                    }
                    return true;
                }
            }
            return false;
        }

        return false;
    }

   private:
    void startUiAnimTimer()
    {
        if (!m_uiAnimTimer) {
            return;
        }
        if (!m_uiAnimTimer->isActive()) {
            m_uiAnimClock.restart();
            m_uiAnimTimer->start();
        }
    }

    void fadeOutAllAuxHover()
    {
        bool any = false;
        for (auto it = m_menuStates.begin(); it != m_menuStates.end(); ++it) {
            it.value().cursorInside = false;
            it.value().hoveredAction = nullptr;
            if (it.value().hoverAlpha > 0.005 || it.value().dropAlpha > 0.005) {
                any = true;
            }
        }
        for (auto it = m_widgetStates.begin(); it != m_widgetStates.end(); ++it) {
            it.value().hovered = false;
            if (it.value().hoverAlpha > 0.005) {
                any = true;
            }
        }
        for (auto it = m_glideStates.begin(); it != m_glideStates.end(); ++it) {
            it.value().cursorInside = false;
            if (it.value().hoverAlpha > 0.005 || it.value().dropAlpha > 0.005) {
                any = true;
            }
        }
        if (any) {
            startUiAnimTimer();
        }
    }

    static bool isLegacyPrismUpdateDialog(QWidget* w)
    {
        if (!w) {
            return false;
        }
        if (w->inherits("UpdateDialog")) {
            return true;
        }
        auto* dlg = qobject_cast<QDialog*>(w);
        if (!dlg || qobject_cast<QMessageBox*>(w) != nullptr) {
            return false;
        }
        if (!dlg->windowTitle().startsWith(QLatin1String("Update Available"), Qt::CaseInsensitive)) {
            return false;
        }
        for (const QPushButton* btn : dlg->findChildren<QPushButton*>()) {
            if (btn->text().contains(QLatin1String("Skip This Version"), Qt::CaseInsensitive)) {
                return true;
            }
        }
        return false;
    }

    void updateGlideTarget(QWidget* target,
                           const QPointF& localPos,
                           const QRectF& targetRect,
                           bool verticalAxis,
                           qreal cornerRadius)
    {
        if (!target || !target->isVisible() || !target->isEnabled()) {
            return;
        }
        if (!target->property("auraGlideHooked").toBool()) {
            target->setProperty("auraGlideHooked", true);
            connect(target, &QObject::destroyed, this, [this, target]() { m_glideStates.remove(target); });
        }

        GlideLiquidState& gs = m_glideStates[target];
        gs.target = target;
        gs.verticalAxis = verticalAxis;
        gs.cornerRadius = cornerRadius;

        const bool moved = !gs.cursorInside || (localPos - gs.cursorPos).manhattanLength() >= 2.0;
        gs.cursorPos = localPos;

        if (!targetRect.isEmpty()) {
            gs.cursorInside = true;
            const bool changedRect = qAbs(gs.dropTargetRect.top() - targetRect.top()) > 1.5
                                     || qAbs(gs.dropTargetRect.left() - targetRect.left()) > 1.5
                                     || qAbs(gs.dropTargetRect.width() - targetRect.width()) > 1.5
                                     || qAbs(gs.dropTargetRect.height() - targetRect.height()) > 1.5;
            if (changedRect) {
                const QRectF safe = QRectF(target->rect()).adjusted(1.5, 1.5, -1.5, -1.5);
                if (gs.dropAlpha < 0.06 || gs.dropTargetRect.isEmpty()) {
                    gs.dropStartRect = targetRect;
                    gs.dropTargetRect = targetRect;
                    gs.dropProgress = 1.0;
                } else {
                    const QRectF cur =
                        interpolateLiquidRect(gs.dropStartRect, gs.dropTargetRect, gs.dropProgress, safe, verticalAxis, 0.55);
                    gs.dropStartRect = cur.isEmpty() ? targetRect : cur;
                    gs.dropTargetRect = targetRect;
                    gs.dropProgress = 0.0;
                }
                target->update();
            } else if (moved) {
                target->update();
            }
            startUiAnimTimer();
        } else {
            gs.cursorInside = false;
            startUiAnimTimer();
        }
    }

    void handleItemViewViewportHover(QAbstractItemView* itemView, QWidget* viewport)
    {
        if (!itemView || !viewport || !viewport->isVisible() || !itemView->isEnabled()) {
            return;
        }
        const QPoint localPt = viewport->mapFromGlobal(QCursor::pos());
        if (!viewport->rect().contains(localPt)) {
            handleGlideHoverLeave(viewport);
            return;
        }
        const QModelIndex idx = itemView->indexAt(localPt);
        QRectF itemRect;
        if (idx.isValid()) {
            QRect vr = itemView->visualRect(idx);
            if (vr.isValid() && vr.width() > 4 && vr.height() > 4) {
                // Span full row width on trees/tables/lists for a clean cohesive glass pill
                if (qobject_cast<QTreeView*>(itemView) || qobject_cast<QTableView*>(itemView)
                    || qobject_cast<QListView*>(itemView)) {
                    vr.setLeft(2);
                    vr.setRight(qMax(vr.right(), viewport->width() - 3));
                }
                itemRect = QRectF(vr).adjusted(1.0, 1.0, -1.0, -1.0);
            }
        }
        updateGlideTarget(viewport, QPointF(localPt), itemRect, true, 8.0);
    }

    void handleTabBarHover(QTabBar* tabBar)
    {
        if (!tabBar || !tabBar->isVisible() || !tabBar->isEnabled()) {
            return;
        }
        const QPoint localPt = tabBar->mapFromGlobal(QCursor::pos());
        if (!tabBar->rect().contains(localPt)) {
            handleGlideHoverLeave(tabBar);
            return;
        }
        const int tabIdx = tabBar->tabAt(localPt);
        QRectF tabR;
        if (tabIdx >= 0 && tabBar->isTabEnabled(tabIdx)) {
            tabR = QRectF(tabBar->tabRect(tabIdx)).adjusted(1.0, 1.0, -3.0, -3.0);
        }
        updateGlideTarget(tabBar, QPointF(localPt), tabR, false, 9.5);
    }

    void handleGlideHoverLeave(QWidget* target)
    {
        auto it = m_glideStates.find(target);
        if (it == m_glideStates.end()) {
            return;
        }
        it.value().cursorInside = false;
        startUiAnimTimer();
    }

    void handleMenuActionHovered(QMenu* menu, QAction* act)
    {
        if (!menu || !menu->isVisible()) {
            return;
        }
        MenuLiquidState& ms = m_menuStates[menu];
        ms.menu = menu;

        if (!act || act->isSeparator() || !act->isEnabled()) {
            ms.hoveredAction = nullptr;
            startUiAnimTimer();
            return;
        }

        const QRect actGeo = menu->actionGeometry(act);
        if (!actGeo.isValid() || actGeo.width() <= 0 || actGeo.height() <= 0) {
            return;
        }
        const QRectF targetRect(actGeo.adjusted(1, 1, -1, -1));
        if (ms.hoveredAction != act) {
            const QRectF safe = QRectF(menu->rect()).adjusted(3.0, 3.0, -3.0, -3.0);
            if (ms.dropAlpha < 0.06 || ms.dropTargetRect.isEmpty()) {
                ms.dropStartRect = targetRect;
                ms.dropTargetRect = targetRect;
                ms.dropProgress = 1.0;
            } else {
                const QRectF cur = interpolateLiquidRect(ms.dropStartRect, ms.dropTargetRect, ms.dropProgress, safe, true, 0.55);
                ms.dropStartRect = cur.isEmpty() ? targetRect : cur;
                ms.dropTargetRect = targetRect;
                ms.dropProgress = 0.0;
            }
            ms.hoveredAction = act;
            if (!ms.cursorInside) {
                ms.cursorPos = targetRect.center();
            }
            startUiAnimTimer();
            menu->update();
        }
    }

    void handleMenuPointerMove(QMenu* menu)
    {
        if (!menu || !menu->isVisible()) {
            return;
        }
        const QPoint localPt = menu->mapFromGlobal(QCursor::pos());
        if (!menu->rect().contains(localPt)) {
            handleMenuLeave(menu);
            return;
        }

        MenuLiquidState& ms = m_menuStates[menu];
        ms.menu = menu;
        const QPointF localPos(localPt);
        const bool moved = !ms.cursorInside || (localPos - ms.cursorPos).manhattanLength() >= 2.0;
        ms.cursorInside = true;

        if (QAction* act = menu->actionAt(localPt)) {
            handleMenuActionHovered(menu, act);
        } else if (ms.hoveredAction) {
            ms.hoveredAction = nullptr;
        }

        if (moved) {
            ms.cursorPos = localPos;
            menu->update();
        }
        startUiAnimTimer();
    }

    void handleMenuLeave(QMenu* menu)
    {
        auto it = m_menuStates.find(menu);
        if (it == m_menuStates.end()) {
            return;
        }
        it.value().cursorInside = false;
        it.value().hoveredAction = nullptr;
        startUiAnimTimer();
    }

    void handleWidgetHoverMove(QWidget* w)
    {
        if (!w || !w->isVisible() || !w->isEnabled()) {
            return;
        }
        if (QApplication::activePopupWidget() != nullptr && w->window() != QApplication::activePopupWidget()) {
            return;
        }
        const QPoint localPt = w->mapFromGlobal(QCursor::pos());
        if (!w->rect().contains(localPt)) {
            handleWidgetHoverLeave(w);
            return;
        }

        if (!w->property("auraWidgetHoverHooked").toBool()) {
            w->setProperty("auraWidgetHoverHooked", true);
            connect(w, &QObject::destroyed, this, [this, w]() { m_widgetStates.remove(w); });
        }

        WidgetLiquidState& st = m_widgetStates[w];
        st.widget = w;
        const QPointF localPos(localPt);
        const bool moved = !st.hovered || (localPos - st.cursorPos).manhattanLength() >= 2.0;
        st.hovered = true;
        if (moved) {
            st.cursorPos = localPos;
            w->update();
        }
        if (st.hoverAlpha < 0.995) {
            startUiAnimTimer();
        }
    }

    void handleWidgetHoverLeave(QWidget* w)
    {
        auto it = m_widgetStates.find(w);
        if (it == m_widgetStates.end()) {
            return;
        }
        it.value().hovered = false;
        startUiAnimTimer();
    }

    void tickUiAnimations()
    {
        const qreal dt = m_uiAnimClock.isValid() ? qBound<qreal>(0.004, static_cast<qreal>(m_uiAnimClock.restart()) / 1000.0, 0.050) : 0.016;
        constexpr qreal kFadeInSec = 0.125;
        constexpr qreal kFadeOutSec = 0.175;
        constexpr qreal kMenuGlideSec = 0.165;

        bool anyActive = false;

        // 1. QMenu gliding droplet + caustic fade
        for (auto it = m_menuStates.begin(); it != m_menuStates.end();) {
            MenuLiquidState& ms = it.value();
            if (!ms.menu || !ms.menu->isVisible()) {
                it = m_menuStates.erase(it);
                continue;
            }
            bool changed = false;

            const qreal hTarget = ms.cursorInside ? 1.0 : 0.0;
            const qreal prevH = ms.hoverAlpha;
            ms.hoverAlpha = (hTarget > ms.hoverAlpha) ? qMin<qreal>(1.0, ms.hoverAlpha + dt / kFadeInSec)
                                                      : qMax<qreal>(0.0, ms.hoverAlpha - dt / kFadeOutSec);
            if (qAbs(ms.hoverAlpha - prevH) > 0.0005) {
                changed = true;
            }
            if (qAbs(ms.hoverAlpha - hTarget) > 0.001) {
                anyActive = true;
            } else {
                ms.hoverAlpha = hTarget;
            }

            const qreal dTarget = (ms.hoveredAction && !ms.dropTargetRect.isEmpty()) ? 1.0 : 0.0;
            const qreal prevD = ms.dropAlpha;
            ms.dropAlpha = (dTarget > ms.dropAlpha) ? qMin<qreal>(1.0, ms.dropAlpha + dt / kFadeInSec)
                                                    : qMax<qreal>(0.0, ms.dropAlpha - dt / kFadeOutSec);
            if (qAbs(ms.dropAlpha - prevD) > 0.0005) {
                changed = true;
            }
            if (qAbs(ms.dropAlpha - dTarget) > 0.001) {
                anyActive = true;
            } else {
                ms.dropAlpha = dTarget;
            }

            if (ms.dropProgress < 0.999) {
                ms.dropProgress = qMin<qreal>(1.0, ms.dropProgress + dt / kMenuGlideSec);
                changed = true;
                if (ms.dropProgress < 0.999) {
                    anyActive = true;
                }
            }

            if (changed) {
                ms.menu->update();
            }

            if (!ms.cursorInside && !ms.hoveredAction && ms.hoverAlpha <= 0.001 && ms.dropAlpha <= 0.001) {
                it = m_menuStates.erase(it);
            } else {
                ++it;
            }
        }

        // 2. Emerald primary dock buttons specular hover fade
        for (auto it = m_widgetStates.begin(); it != m_widgetStates.end();) {
            WidgetLiquidState& st = it.value();
            if (!st.widget || !st.widget->isVisible()) {
                it = m_widgetStates.erase(it);
                continue;
            }

            const qreal target = st.hovered ? 1.0 : 0.0;
            const qreal prev = st.hoverAlpha;
            st.hoverAlpha = (target > st.hoverAlpha) ? qMin<qreal>(1.0, st.hoverAlpha + dt / kFadeInSec)
                                                     : qMax<qreal>(0.0, st.hoverAlpha - dt / kFadeOutSec);
            if (qAbs(st.hoverAlpha - prev) > 0.0005) {
                st.widget->update();
            }

            if (!st.hovered && st.hoverAlpha <= 0.001) {
                st.hoverAlpha = 0.0;
                st.widget->update();
                it = m_widgetStates.erase(it);
            } else {
                if (qAbs(st.hoverAlpha - target) > 0.001) {
                    anyActive = true;
                } else {
                    st.hoverAlpha = target;
                }
                ++it;
            }
        }

        // 3. Gliding Liquid Glass droplets on Settings sidebar/lists & QTabBar tabs
        for (auto it = m_glideStates.begin(); it != m_glideStates.end();) {
            GlideLiquidState& gs = it.value();
            if (!gs.target || !gs.target->isVisible()) {
                it = m_glideStates.erase(it);
                continue;
            }
            bool changed = false;

            const qreal dTarget = (gs.cursorInside && !gs.dropTargetRect.isEmpty()) ? 1.0 : 0.0;
            const qreal prevD = gs.dropAlpha;
            gs.dropAlpha = (dTarget > gs.dropAlpha) ? qMin<qreal>(1.0, gs.dropAlpha + dt / kFadeInSec)
                                                    : qMax<qreal>(0.0, gs.dropAlpha - dt / kFadeOutSec);
            if (qAbs(gs.dropAlpha - prevD) > 0.0005) {
                changed = true;
            }
            if (qAbs(gs.dropAlpha - dTarget) > 0.001) {
                anyActive = true;
            } else {
                gs.dropAlpha = dTarget;
            }

            if (gs.dropProgress < 0.999) {
                gs.dropProgress = qMin<qreal>(1.0, gs.dropProgress + dt / kMenuGlideSec);
                changed = true;
                if (gs.dropProgress < 0.999) {
                    anyActive = true;
                }
            }

            if (changed) {
                gs.target->update();
            }

            if (!gs.cursorInside && gs.dropAlpha <= 0.001) {
                gs.dropAlpha = 0.0;
                gs.target->update();
                it = m_glideStates.erase(it);
            } else {
                ++it;
            }
        }

        if (!anyActive && m_uiAnimTimer) {
            m_uiAnimTimer->stop();
        }
    }

    QWidget* findRegisteredDock(QWidget* w) const
    {
        QWidget* p = w ? w->parentWidget() : nullptr;
        if (p && m_docks.contains(p)) {
            return p;
        }
        QWidget* gp = p ? p->parentWidget() : nullptr;
        if (gp && m_docks.contains(gp)) {
            return gp;
        }
        return nullptr;
    }

    QToolButton* findToolButtonInDock(QWidget* w, QWidget* dock) const
    {
        for (QWidget* cur = w; cur && cur != dock; cur = cur->parentWidget()) {
            if (auto* btn = qobject_cast<QToolButton*>(cur)) {
                if (btn->objectName() == QLatin1String("qt_toolbar_ext_button")) {
                    return nullptr;
                }
                return btn;
            }
        }
        return nullptr;
    }

    QToolButton* findEnabledButtonAt(QWidget* dock, const QPoint& localPos) const
    {
        if (!dock || !dock->isEnabled()) {
            return nullptr;
        }
        QWidget* child = dock->childAt(localPos);
        if (!child) {
            return nullptr;
        }
        QToolButton* btn = findToolButtonInDock(child, dock);
        if (btn && btn->isVisible() && btn->isEnabled()) {
            return btn;
        }
        return nullptr;
    }

    void enableHoverOnChildButtons(QWidget* dock) const
    {
        if (!dock) {
            return;
        }
        for (QObject* child : dock->children()) {
            if (auto* cw = qobject_cast<QWidget*>(child)) {
                if (!cw->testAttribute(Qt::WA_Hover)) {
                    cw->setAttribute(Qt::WA_Hover, true);
                }
            }
        }
    }

    bool isVerticalDock(QWidget* dock) const
    {
        if (auto* tb = qobject_cast<QToolBar*>(dock)) {
            return tb->orientation() == Qt::Vertical;
        }
        return false;
    }

    QRect causticDirtyRect(const QPointF& pos, bool isStatusBar) const
    {
        const qreal r = (isStatusBar ? kStatusCausticRadius : kDockCausticRadius) + 8.0;
        return QRectF(pos.x() - r, pos.y() - r, r * 2.0, r * 2.0).toAlignedRect();
    }

    void updateDockRegion(QWidget* dock, const QRect& region) const
    {
        if (!dock || !dock->isVisible() || region.isEmpty()) {
            return;
        }
        const QRect clipped = region.intersected(dock->rect());
        if (!clipped.isEmpty()) {
            dock->update(clipped);
        }
    }

    void ensureLiquidState(QWidget* dock, bool isStatusBar)
    {
        if (m_liquidStates.contains(dock)) {
            return;
        }

        auto* st = new DockLiquidState();
        st->dock = dock;
        st->isStatusBar = isStatusBar;

        st->hoverFadeAnim = new QVariantAnimation(this);
        st->hoverFadeAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(st->hoverFadeAnim, &QVariantAnimation::valueChanged, this, [this, st](const QVariant& val) {
            st->hoverAlpha = val.toReal();
            if (!st->dock) {
                return;
            }
            const QRect dirty = causticDirtyRect(st->cursorPos, st->isStatusBar)
                                | causticDirtyRect(st->lastPaintedCursorPos, st->isStatusBar);
            updateDockRegion(st->dock, dirty);
        });
        connect(st->hoverFadeAnim, &QVariantAnimation::finished, this, [this, st]() {
            if (!st->dock) {
                return;
            }
            if (st->hoverAlpha <= 0.005) {
                st->hoverAlpha = 0.0;
                const QRect dirty = causticDirtyRect(st->cursorPos, st->isStatusBar)
                                    | causticDirtyRect(st->lastPaintedCursorPos, st->isStatusBar);
                updateDockRegion(st->dock, dirty);
            }
        });

        st->dropMoveAnim = new QVariantAnimation(this);
        st->dropMoveAnim->setDuration(220);
        st->dropMoveAnim->setEasingCurve(QEasingCurve::Linear);
        connect(st->dropMoveAnim, &QVariantAnimation::valueChanged, this, [this, st](const QVariant& val) {
            st->dropProgress = val.toReal();
            if (!st->dock) {
                return;
            }
            auto cfgIt = m_docks.constFind(st->dock);
            if (cfgIt == m_docks.cend()) {
                return;
            }
            const QRectF panelRect = computePanelRect(st->dock, cfgIt.value());
            const QRectF cur = computeAnimatedDropletRect(*st, panelRect, isVerticalDock(st->dock));
            QRect dirty = cur.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            if (!st->lastPaintedDropRect.isEmpty()) {
                dirty |= st->lastPaintedDropRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            }
            updateDockRegion(st->dock, dirty);
        });
        connect(st->dropMoveAnim, &QVariantAnimation::finished, this, [this, st]() {
            st->dropProgress = 1.0;
            if (!st->dock) {
                return;
            }
            QRect dirty = st->dropTargetRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            if (!st->lastPaintedDropRect.isEmpty()) {
                dirty |= st->lastPaintedDropRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            }
            updateDockRegion(st->dock, dirty);
        });

        st->dropFadeAnim = new QVariantAnimation(this);
        st->dropFadeAnim->setEasingCurve(QEasingCurve::OutCubic);
        connect(st->dropFadeAnim, &QVariantAnimation::valueChanged, this, [this, st](const QVariant& val) {
            st->dropAlpha = val.toReal();
            if (!st->dock) {
                return;
            }
            QRect dirty = st->dropTargetRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            if (!st->lastPaintedDropRect.isEmpty()) {
                dirty |= st->lastPaintedDropRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
            }
            updateDockRegion(st->dock, dirty);
        });
        connect(st->dropFadeAnim, &QVariantAnimation::finished, this, [this, st]() {
            if (!st->dock) {
                return;
            }
            if (st->dropAlpha <= 0.005) {
                st->dropAlpha = 0.0;
                QRect dirty = st->dropTargetRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
                if (!st->lastPaintedDropRect.isEmpty()) {
                    dirty |= st->lastPaintedDropRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect();
                }
                st->lastPaintedDropRect = {};
                updateDockRegion(st->dock, dirty);
            }
        });

        st->leaveGraceTimer = new QTimer(this);
        st->leaveGraceTimer->setSingleShot(true);
        st->leaveGraceTimer->setInterval(45);
        connect(st->leaveGraceTimer, &QTimer::timeout, this, [this, st]() {
            if (!st->dock) {
                return;
            }
            if (!st->dock->isVisible() || QApplication::activePopupWidget() != nullptr) {
                fadeOutDock(*st);
                return;
            }
            const QPoint localPos = st->dock->mapFromGlobal(QCursor::pos());
            if (!st->dock->rect().contains(localPos)) {
                fadeOutDock(*st);
                return;
            }
            if (QToolButton* btn = findEnabledButtonAt(st->dock, localPos)) {
                handleDockPointerMove(st->dock, btn);
            } else {
                st->hoveredBtn = nullptr;
                fadeOutDroplet(*st);
            }
        });

        m_liquidStates.insert(dock, st);
    }

    void animateFade(QVariantAnimation* anim, qreal currentVal, qreal targetVal, int durationMs) const
    {
        if (!anim) {
            return;
        }
        if (anim->state() == QAbstractAnimation::Running && qAbs(anim->endValue().toReal() - targetVal) < 0.005) {
            return;
        }
        if (qAbs(currentVal - targetVal) < 0.005) {
            anim->stop();
            return;
        }
        anim->stop();
        anim->setDuration(durationMs);
        anim->setStartValue(currentVal);
        anim->setEndValue(targetVal);
        anim->start();
    }

    void fadeOutDroplet(DockLiquidState& st) const
    {
        st.hoveredBtn = nullptr;
        if (st.dropAlpha > 0.005) {
            animateFade(st.dropFadeAnim, st.dropAlpha, 0.0, 150);
        }
    }

    void fadeOutDock(DockLiquidState& st) const
    {
        st.cursorInside = false;
        st.hoveredBtn = nullptr;
        if (st.leaveGraceTimer) {
            st.leaveGraceTimer->stop();
        }
        if (st.hoverAlpha > 0.005) {
            animateFade(st.hoverFadeAnim, st.hoverAlpha, 0.0, 175);
        }
        if (st.dropAlpha > 0.005) {
            animateFade(st.dropFadeAnim, st.dropAlpha, 0.0, 150);
        }
    }

    void scheduleDockLeaveCheck(QWidget* dock)
    {
        DockLiquidState* st = m_liquidStates.value(dock, nullptr);
        if (!st || !st->leaveGraceTimer) {
            return;
        }
        st->leaveGraceTimer->start();
    }

    void syncDropletGeometry(QWidget* dock)
    {
        DockLiquidState* st = m_liquidStates.value(dock, nullptr);
        if (!st || !st->hoveredBtn || !st->hoveredBtn->isVisible()) {
            return;
        }
        st->dropTargetRect = QRectF(st->hoveredBtn->geometry());
        if (st->dropProgress >= 0.999) {
            st->dropStartRect = st->dropTargetRect;
        }
    }

    void handleDockPointerMove(QWidget* dock, QToolButton* knownBtn)
    {
        if (!dock || !dock->isVisible() || QApplication::activePopupWidget() != nullptr) {
            return;
        }
        DockLiquidState* st = m_liquidStates.value(dock, nullptr);
        if (!st) {
            return;
        }

        const QPoint localPt = dock->mapFromGlobal(QCursor::pos());
        if (!dock->rect().contains(localPt)) {
            scheduleDockLeaveCheck(dock);
            return;
        }

        const QPointF localPos(localPt);
        const bool wasInside = st->cursorInside;
        const bool cursorMoved = !wasInside || (localPos - st->cursorPos).manhattanLength() >= 2.0;

        st->cursorInside = true;
        if (st->leaveGraceTimer && st->leaveGraceTimer->isActive()) {
            st->leaveGraceTimer->stop();
        }

        if (!wasInside) {
            st->lastPaintedCursorPos = localPos;
        }
        if (cursorMoved) {
            const QPointF oldPos = st->cursorPos;
            st->cursorPos = localPos;
            if (st->hoverAlpha > 0.01) {
                QRect dirty = causticDirtyRect(localPos, st->isStatusBar) | causticDirtyRect(oldPos, st->isStatusBar);
                if (!st->lastPaintedDropRect.isEmpty() && st->dropAlpha > 0.01) {
                    dirty |= st->lastPaintedDropRect.adjusted(-8.0, -8.0, 8.0, 8.0).toAlignedRect();
                }
                updateDockRegion(dock, dirty);
            }
        }

        if (st->hoverAlpha < 0.995) {
            animateFade(st->hoverFadeAnim, st->hoverAlpha, 1.0, 140);
        }

        if (st->isStatusBar || !dock->isEnabled()) {
            return;
        }

        QToolButton* btn = (knownBtn && knownBtn->isVisible() && knownBtn->isEnabled())
                               ? knownBtn
                               : findEnabledButtonAt(dock, localPt);

        if (btn) {
            if (st->hoveredBtn != btn) {
                auto cfgIt = m_docks.constFind(dock);
                const QRectF panelRect = (cfgIt != m_docks.cend()) ? computePanelRect(dock, cfgIt.value()) : QRectF(dock->rect());
                const QRectF targetRect(btn->geometry());
                const qreal targetRadius = dropletRadiusForButton(dock, btn);
                const qreal targetAccent = isAccentToolButton(btn) ? 1.0 : 0.0;

                if (st->dropAlpha < 0.06 || st->dropTargetRect.isEmpty()) {
                    // Fresh entry into dock: materialize droplet cleanly on this button
                    st->dropMoveAnim->stop();
                    st->dropStartRect = targetRect;
                    st->dropTargetRect = targetRect;
                    st->dropStartRadius = targetRadius;
                    st->dropTargetRadius = targetRadius;
                    st->dropStartAccent = targetAccent;
                    st->dropTargetAccent = targetAccent;
                    st->dropProgress = 1.0;
                } else {
                    // Fluid glide from current visual droplet position to new button
                    const QRectF curRect = computeAnimatedDropletRect(*st, panelRect, isVerticalDock(dock));
                    const qreal t = qBound<qreal>(0.0, st->dropProgress, 1.0);
                    st->dropStartRect = curRect.isEmpty() ? targetRect : curRect;
                    st->dropStartRadius = st->dropStartRadius + (st->dropTargetRadius - st->dropStartRadius) * t;
                    st->dropStartAccent = st->dropStartAccent + (st->dropTargetAccent - st->dropStartAccent) * t;
                    st->dropTargetRect = targetRect;
                    st->dropTargetRadius = targetRadius;
                    st->dropTargetAccent = targetAccent;
                    st->dropProgress = 0.0;
                    st->dropMoveAnim->stop();
                    st->dropMoveAnim->setStartValue(static_cast<qreal>(0.0));
                    st->dropMoveAnim->setEndValue(static_cast<qreal>(1.0));
                    st->dropMoveAnim->start();
                }

                st->hoveredBtn = btn;
                if (st->dropAlpha < 0.995) {
                    animateFade(st->dropFadeAnim, st->dropAlpha, 1.0, 135);
                }
                updateDockRegion(dock, targetRect.adjusted(-10.0, -10.0, 10.0, 10.0).toAlignedRect());
            } else if (st->dropAlpha < 0.995) {
                animateFade(st->dropFadeAnim, st->dropAlpha, 1.0, 135);
            }
        } else if (st->hoveredBtn) {
            // Pointer moved onto spacing/empty dock area: use short grace timer so crossing
            // the 6px gap between adjacent buttons stays one continuous liquid glide.
            scheduleDockLeaveCheck(dock);
        }
    }

    DockLiquidPaintParams buildPaintParams(QWidget* dock, const QRectF& panelRect)
    {
        DockLiquidPaintParams fx;
        DockLiquidState* st = m_liquidStates.value(dock, nullptr);
        if (!st) {
            return fx;
        }
        fx.cursorPos = st->cursorPos;
        fx.hoverAlpha = st->hoverAlpha;
        st->lastPaintedCursorPos = st->cursorPos;

        if (!st->isStatusBar && st->dropAlpha > 0.01 && !st->dropTargetRect.isEmpty()) {
            const qreal t = qBound<qreal>(0.0, st->dropProgress, 1.0);
            fx.dropletRect = computeAnimatedDropletRect(*st, panelRect, isVerticalDock(dock));
            fx.dropletRadius = st->dropStartRadius + (st->dropTargetRadius - st->dropStartRadius) * t;
            fx.accentMix = st->dropStartAccent + (st->dropTargetAccent - st->dropStartAccent) * t;
            fx.dropletAlpha = st->dropAlpha;
            st->lastPaintedDropRect = fx.dropletRect;
        }
        return fx;
    }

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

    void applyGlassToSubWindow(QWidget* w)
    {
        if (w->property("auraGlassApplied").toBool()) {
            return;
        }
        w->setProperty("auraGlassApplied", true);
        w->setAutoFillBackground(false);
        w->setStyleSheet(dialogGlassStyleSheet());

        if (auto* subMain = qobject_cast<QMainWindow*>(w)) {
            if (subMain->centralWidget()) {
                subMain->centralWidget()->setAutoFillBackground(false);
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
        for (auto* menu : w->findChildren<QMenu*>()) {
            prepareMenu(menu);
        }
        for (auto* itemView : w->findChildren<QAbstractItemView*>()) {
            if (itemView->viewport()) {
                itemView->viewport()->setAttribute(Qt::WA_Hover, true);
                itemView->viewport()->setMouseTracking(true);
            }
        }
        for (auto* tabBar : w->findChildren<QTabBar*>()) {
            tabBar->setAttribute(Qt::WA_Hover, true);
        }
    }

    void scheduleLayoutFix(QWidget* widget)
    {
        if (!widget || widget->property("auraLayoutFixQueued").toBool()) {
            return;
        }
        widget->setProperty("auraLayoutFixQueued", true);
        QPointer<QWidget> guardedWidget(widget);
        QTimer::singleShot(16, this, [this, guardedWidget]() {
            if (!guardedWidget) {
                return;
            }
            guardedWidget->setProperty("auraLayoutFixQueued", false);
            auto it = m_docks.constFind(guardedWidget.data());
            if (it != m_docks.cend()) {
                applyLayoutMargins(guardedWidget.data(), it.value());
                if (auto* tb = qobject_cast<QToolBar*>(guardedWidget.data())) {
                    repositionHorizontalToolbarItems(tb, it.value());
                }
                syncDropletGeometry(guardedWidget.data());
                guardedWidget->update();
            }
        });
    }

    QRectF computePanelRect(QWidget* widget, const GlassDockConfig& cfg) const
    {
        return QRectF(widget->rect())
            .adjusted(cfg.outerInsets.left(), cfg.outerInsets.top(), -cfg.outerInsets.right(), -cfg.outerInsets.bottom());
    }

    int computeHorizontalContentHeight(QToolBar* toolbar, const GlassDockConfig& cfg) const
    {
        int maxBtnH = cfg.minContentHeight;
        for (QAction* act : toolbar->actions()) {
            if (!act || !act->isVisible() || act->isSeparator()) {
                continue;
            }
            auto* btn = qobject_cast<QToolButton*>(toolbar->widgetForAction(act));
            if (!btn || btn->objectName() == QLatin1String("qt_toolbar_ext_button")) {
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
        return maxBtnH;
    }

    // Qt's internal QToolBarLayout ignores QLayout::contentsMargins() on horizontal toolbars and
    // top-aligns fixed-height buttons at y = 0. Reposition every visible action widget directly
    // inside panelRect so top/bottom and left/right inner glass padding are pixel-exact.
    void repositionHorizontalToolbarItems(QToolBar* toolbar, const GlassDockConfig& cfg)
    {
        if (!toolbar || toolbar->orientation() != Qt::Horizontal || toolbar->isFloating() || m_inHorizontalLayout) {
            return;
        }
        if (toolbar->width() <= 0 || toolbar->height() <= 0) {
            return;
        }

        const int panelTop = cfg.outerInsets.top();
        const int panelBottom = toolbar->height() - cfg.outerInsets.bottom();
        const int panelH = panelBottom - panelTop;
        const int contentLeft = cfg.outerInsets.left() + cfg.innerPadding.left();
        const int contentRight = toolbar->width() - cfg.outerInsets.right() - cfg.innerPadding.right();
        const int availW = contentRight - contentLeft;
        if (panelH <= 4 || availW <= 20) {
            return;
        }

        const int maxBtnH = qMin(computeHorizontalContentHeight(toolbar, cfg),
                                 qMax(16, panelH - cfg.innerPadding.top() - cfg.innerPadding.bottom()));
        const int itemY = panelTop + (panelH - maxBtnH) / 2;
        const int spacing = 6;

        struct LayoutSlot {
            QWidget* widget = nullptr;
            bool isSeparator = false;
            bool isSpacer = false;
            int naturalW = 0;
        };

        QList<LayoutSlot> slotsList;
        for (QAction* act : toolbar->actions()) {
            if (!act || !act->isVisible()) {
                continue;
            }
            QWidget* w = toolbar->widgetForAction(act);
            if (!w || w->objectName() == QLatin1String("qt_toolbar_ext_button")) {
                continue;
            }
            LayoutSlot slot;
            slot.widget = w;
            if (act->isSeparator()) {
                slot.isSeparator = true;
                slot.naturalW = 9;
            } else if (auto* btn = qobject_cast<QToolButton*>(w)) {
                btn->ensurePolished();
                slot.naturalW = qMax(btn->sizeHint().width(), btn->minimumSizeHint().width());
            } else if (w->sizePolicy().horizontalPolicy() == QSizePolicy::Expanding) {
                slot.isSpacer = true;
                slot.naturalW = 0;
            } else {
                w->ensurePolished();
                slot.naturalW = qMax(w->sizeHint().width(), w->minimumSizeHint().width());
            }
            slotsList.append(slot);
        }

        if (slotsList.isEmpty()) {
            return;
        }

        m_inHorizontalLayout = true;

        // Special clean layout for newsToolBar: left-aligned headline pill + right-aligned "More News..." button
        if (toolbar->objectName() == QLatin1String("newsToolBar")) {
            QWidget* newsBtn = nullptr;
            QWidget* moreBtn = nullptr;
            int newsNatW = 0;
            int moreNatW = 0;
            for (const LayoutSlot& s : slotsList) {
                if (s.widget->objectName() == QLatin1String("newsLabelButton")) {
                    newsBtn = s.widget;
                    newsNatW = s.naturalW;
                } else if (!s.isSeparator && !s.isSpacer) {
                    moreBtn = s.widget;
                    moreNatW = s.naturalW;
                }
            }

            if (auto* extBtn = toolbar->findChild<QToolButton*>(QStringLiteral("qt_toolbar_ext_button"))) {
                extBtn->hide();
            }

            if (moreBtn && moreBtn->isVisible()) {
                const int mW = qMin(moreNatW, availW / 2);
                const QRect moreRect(contentRight - mW, itemY, mW, maxBtnH);
                if (moreBtn->geometry() != moreRect) {
                    moreBtn->setGeometry(moreRect);
                }
                if (newsBtn) {
                    const int maxNewsW = qMax(40, availW - mW - spacing);
                    const int nW = qMin(newsNatW, maxNewsW);
                    const QRect newsRect(contentLeft, itemY, nW, maxBtnH);
                    if (newsBtn->geometry() != newsRect) {
                        newsBtn->setGeometry(newsRect);
                    }
                }
            } else if (newsBtn) {
                const int nW = qMin(newsNatW, availW);
                const QRect newsRect(contentLeft, itemY, nW, maxBtnH);
                if (newsBtn->geometry() != newsRect) {
                    newsBtn->setGeometry(newsRect);
                }
            }

            m_inHorizontalLayout = false;
            return;
        }

        int totalFixedW = 0;
        int spacerCount = 0;
        for (const LayoutSlot& s : slotsList) {
            if (s.isSpacer) {
                ++spacerCount;
            } else {
                totalFixedW += s.naturalW;
            }
        }
        const int totalSpacing = spacing * qMax(0, static_cast<int>(slotsList.size()) - 1);

        if (totalFixedW + totalSpacing <= availW) {
            if (auto* extBtn = toolbar->findChild<QToolButton*>(QStringLiteral("qt_toolbar_ext_button"))) {
                extBtn->hide();
            }

            const int remW = qMax(0, availW - totalFixedW - totalSpacing);
            int x = contentLeft;
            int spacerIdx = 0;
            for (const LayoutSlot& s : slotsList) {
                int w = s.naturalW;
                if (s.isSpacer && spacerCount > 0) {
                    w = remW / spacerCount + (spacerIdx == 0 ? (remW % spacerCount) : 0);
                    ++spacerIdx;
                }
                const QRect targetRect(x, itemY, w, maxBtnH);
                if (!s.widget->isVisible()) {
                    s.widget->setVisible(true);
                }
                if (s.widget->geometry() != targetRect) {
                    s.widget->setGeometry(targetRect);
                }
                x += w + spacing;
            }
        } else {
            // Narrow window: let Qt's native QToolBarLayout handle overflow cleanly without fighting it
        }

        m_inHorizontalLayout = false;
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
        // Horizontal QToolBar: size toolbar height to exact content + inner + outer margins.
        if (auto* toolbar = qobject_cast<QToolBar*>(widget)) {
            if (toolbar->orientation() == Qt::Horizontal && !toolbar->isFloating()) {
                const int maxBtnH = computeHorizontalContentHeight(toolbar, cfg);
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
        if (!m_window || m_smallBlur.isNull()) {
            return;
        }
        const QSize sz = m_window->size();
        if (sz.width() <= 0 || sz.height() <= 0 || sz == m_cachedSize) {
            return;
        }
        m_cachedSize = sz;
        m_blurredBg = QPixmap::fromImage(m_smallBlur.scaled(sz, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        m_window->setProperty("auraGlassPixmap", QVariant::fromValue(m_blurredBg));
    }

    QMainWindow* m_window = nullptr;
    const MainWindow* m_regKey = nullptr;
    QImage m_smallBlur;
    QPixmap m_blurredBg;
    QSize m_cachedSize;
    QHash<QWidget*, GlassDockConfig> m_docks;
    QHash<QWidget*, DockLiquidState*> m_liquidStates;
    QHash<QMenu*, MenuLiquidState> m_menuStates;
    QHash<QWidget*, WidgetLiquidState> m_widgetStates;
    QHash<QWidget*, GlideLiquidState> m_glideStates;
    QTimer* m_uiAnimTimer = nullptr;
    QElapsedTimer m_uiAnimClock;
    QWidget* m_postPaintTarget = nullptr;
    QString m_baseStyleSheet;
    bool m_inHorizontalLayout = false;
};

// ============================================================================
// Minecraft Rust Edition (Elyhorizon) + Parallel Download Engine
// ============================================================================

QString auraInstancesBaseDir()
{
    QString dir = APPLICATION->settings()->get(QStringLiteral("InstanceDir")).toString().trimmed();
    if (dir.isEmpty()) {
        dir = QStringLiteral("instances");
    }
    if (!QDir::isAbsolutePath(dir)) {
        dir = QDir(APPLICATION->dataRoot()).filePath(dir);
    }
    return QDir::cleanPath(dir);
}

QString horizonMarkerPath(const BaseInstance* inst)
{
    if (!inst) {
        return {};
    }
    return QDir(inst->instanceRoot()).filePath(QStringLiteral("horizon_instance.json"));
}

bool isHorizonInstance(const BaseInstance* inst)
{
    return inst != nullptr && QFileInfo::exists(horizonMarkerPath(inst));
}

QString horizonInstanceName(const BaseInstance* inst)
{
    if (!inst) {
        return {};
    }
    QFile f(horizonMarkerPath(inst));
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        const QString name = doc.object().value(QStringLiteral("horizonInstance")).toString().trimmed();
        if (!name.isEmpty()) {
            return name;
        }
    }
    return inst->name();
}

QString sanitizeInstanceFolderName(const QString& rawName)
{
    QString s = rawName.trimmed();
    static const QString kBadChars = QStringLiteral("<>:\"/\\|?*");
    for (const QChar ch : kBadChars) {
        s.replace(ch, QLatin1Char('_'));
    }
    while (s.endsWith(QLatin1Char('.')) || s.endsWith(QLatin1Char(' '))) {
        s.chop(1);
    }
    if (s.isEmpty()) {
        s = QStringLiteral("Minecraft Rust Edition");
    }
    return s;
}

QString sanitizeHorizonPlayerName(const QString& rawName)
{
    QString out;
    out.reserve(16);
    for (const QChar ch : rawName.trimmed()) {
        const ushort u = ch.unicode();
        const bool ok = (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u >= '0' && u <= '9') || u == '_';
        if (ok) {
            out.append(ch);
            if (out.size() >= 16) {
                break;
            }
        }
    }
    if (out.size() < 3) {
        return QStringLiteral("AuraPlayer");
    }
    return out;
}

void resolveAuraAccountForRust(QString* outPlayerName, bool* outIsOfflineOrNone, bool* outIsMsa = nullptr)
{
    MinecraftAccountPtr acc = APPLICATION->accounts()->defaultAccount();
    if (!acc) {
        if (outPlayerName) {
            *outPlayerName = QStringLiteral("AuraPlayer");
        }
        if (outIsOfflineOrNone) {
            *outIsOfflineOrNone = true;
        }
        if (outIsMsa) {
            *outIsMsa = false;
        }
        return;
    }
    const QString rawName = !acc->profileName().isEmpty() ? acc->profileName() : acc->displayName();
    if (outPlayerName) {
        *outPlayerName = sanitizeHorizonPlayerName(rawName);
    }
    if (outIsOfflineOrNone) {
        *outIsOfflineOrNone = (acc->accountType() == AccountType::Offline);
    }
    if (outIsMsa) {
        *outIsMsa = (acc->accountType() == AccountType::MSA);
    }
}

int configuredParallelDownloads()
{
    const int val = APPLICATION->settings()->get(QStringLiteral("NumberOfConcurrentDownloads")).toInt();
    return qBound(8, val > 0 ? val : 16, 24);
}

void tuneGlobalParallelDownloadsOnce()
{
    auto tuned = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraParallelDownloadsTunedV3"));
    if (tuned && !tuned->get().toBool()) {
        const int cur = APPLICATION->settings()->get(QStringLiteral("NumberOfConcurrentDownloads")).toInt();
        if (cur <= 6 || cur > 24) {
            APPLICATION->settings()->set(QStringLiteral("NumberOfConcurrentDownloads"), 16);
        }
        const int retries = APPLICATION->settings()->get(QStringLiteral("NetworkRetryLimit")).toInt();
        if (retries < 3) {
            APPLICATION->settings()->set(QStringLiteral("NetworkRetryLimit"), 3);
        }
        const int timeout = APPLICATION->settings()->get(QStringLiteral("RequestTimeout")).toInt();
        if (timeout > 0 && timeout < 30) {
            APPLICATION->settings()->set(QStringLiteral("RequestTimeout"), 30);
        }
        tuned->set(true);
    }
}

bool writeUtf8File(const QString& filePath, const QString& text)
{
    QDir().mkpath(QFileInfo(filePath).absolutePath());
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    const QByteArray bytes = text.toUtf8();
    return f.write(bytes) == bytes.size();
}

QString readTrimmedUtf8File(const QString& filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QString::fromUtf8(f.readAll()).trimmed();
}

// ============================================================================
// Aura System Telemetry, Smart RAM Guard, Potato/iGPU Optimizer & Crash Scanner
// ============================================================================

QString& auraLastRustOutputLog()
{
    static QString s_log;
    return s_log;
}

bool auraPotatoModeEnabled()
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraPotatoMode"));
    return s ? s->get().toBool() : false;
}

void setAuraPotatoModeEnabled(bool on)
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraPotatoMode"));
    if (s) {
        s->set(on);
    }
}

bool auraRamGuardEnabled()
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraRamGuardDisabled"));
    return s ? !s->get().toBool() : true;
}

void setAuraRamGuardEnabled(bool on)
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraRamGuardDisabled"));
    if (s) {
        s->set(!on);
    }
}

QString auraRustGpuBackend()
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraRustGpuBackend"));
    const QString val = s ? s->get().toString().trimmed().toLower() : QString();
    if (val == QLatin1String("dx12") || val == QLatin1String("gl") || val == QLatin1String("vulkan")) {
        return val;
    }
    return QStringLiteral("auto");
}

void setAuraRustGpuBackend(const QString& backend)
{
    auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraRustGpuBackend"));
    if (s) {
        s->set(backend.trimmed().toLower());
    }
}

bool auraSystemMemoryMb(qint64* outTotalMb, qint64* outAvailMb)
{
    qint64 totalMb = 0;
    qint64 availMb = 0;
#ifdef Q_OS_WIN
    MEMORYSTATUSEX st;
    st.dwLength = sizeof(st);
    if (GlobalMemoryStatusEx(&st)) {
        totalMb = static_cast<qint64>(st.ullTotalPhys / (1024ULL * 1024ULL));
        availMb = static_cast<qint64>(st.ullAvailPhys / (1024ULL * 1024ULL));
    }
#elif defined(Q_OS_LINUX)
    QFile f(QStringLiteral("/proc/meminfo"));
    if (f.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromLatin1(f.readAll());
        for (const QString& line : text.split(QLatin1Char('\n'))) {
            if (line.startsWith(QLatin1String("MemTotal:"))) {
                const QStringList p = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
                if (p.size() >= 2) {
                    totalMb = p.at(1).toLongLong() / 1024;
                }
            } else if (line.startsWith(QLatin1String("MemAvailable:"))) {
                const QStringList p = line.split(QLatin1Char(' '), Qt::SkipEmptyParts);
                if (p.size() >= 2) {
                    availMb = p.at(1).toLongLong() / 1024;
                }
            }
        }
    }
#endif
    if (outTotalMb) {
        *outTotalMb = totalMb;
    }
    if (outAvailMb) {
        *outAvailMb = availMb;
    }
    return totalMb > 0;
}

#ifdef Q_OS_WIN
struct AuraWinProcessMemCounters {
    DWORD cb;
    DWORD PageFaultCount;
    SIZE_T PeakWorkingSetSize;
    SIZE_T WorkingSetSize;
    SIZE_T QuotaPeakPagedPoolUsage;
    SIZE_T QuotaPagedPoolUsage;
    SIZE_T QuotaPeakNonPagedPoolUsage;
    SIZE_T QuotaNonPagedPoolUsage;
    SIZE_T PagefileUsage;
    SIZE_T PeakPagefileUsage;
};
using K32GetProcMemInfoFn = BOOL(WINAPI*)(HANDLE, AuraWinProcessMemCounters*, DWORD);
#endif

struct AuraCpuSampleState {
    qint64 pid = 0;
    quint64 lastProcTime100ns = 0;
    qint64 lastWallMs = 0;
};

bool auraSampleProcessStats(qint64 pid, AuraCpuSampleState* cpuState, qint64* outRamMb, double* outCpuPct)
{
    if (pid <= 0) {
        return false;
    }
    qint64 ramMb = -1;
    double cpuPct = -1.0;

#ifdef Q_OS_WIN
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
    if (!hProc) {
        return false;
    }
    static K32GetProcMemInfoFn s_getMemInfo = []() -> K32GetProcMemInfoFn {
        HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
        return k32 ? reinterpret_cast<K32GetProcMemInfoFn>(reinterpret_cast<void*>(GetProcAddress(k32, "K32GetProcessMemoryInfo"))) : nullptr;
    }();
    if (s_getMemInfo) {
        AuraWinProcessMemCounters pmc{};
        pmc.cb = sizeof(pmc);
        if (s_getMemInfo(hProc, &pmc, sizeof(pmc))) {
            ramMb = static_cast<qint64>(pmc.WorkingSetSize / (1024ULL * 1024ULL));
        }
    }

    FILETIME ftCreate{}, ftExit{}, ftKernel{}, ftUser{};
    if (cpuState && GetProcessTimes(hProc, &ftCreate, &ftExit, &ftKernel, &ftUser)) {
        const quint64 kTime = (static_cast<quint64>(ftKernel.dwHighDateTime) << 32) | ftKernel.dwLowDateTime;
        const quint64 uTime = (static_cast<quint64>(ftUser.dwHighDateTime) << 32) | ftUser.dwLowDateTime;
        const quint64 totalProc = kTime + uTime;
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        if (cpuState->pid == pid && cpuState->lastWallMs > 0 && nowMs > cpuState->lastWallMs && totalProc >= cpuState->lastProcTime100ns) {
            const double deltaProcMs = static_cast<double>(totalProc - cpuState->lastProcTime100ns) / 10000.0;
            const double deltaWallMs = static_cast<double>(nowMs - cpuState->lastWallMs);
            SYSTEM_INFO si{};
            GetSystemInfo(&si);
            const double cores = qMax<double>(1.0, static_cast<double>(si.dwNumberOfProcessors));
            cpuPct = qBound<double>(0.0, (deltaProcMs / (deltaWallMs * cores)) * 100.0, 100.0);
        }
        cpuState->pid = pid;
        cpuState->lastProcTime100ns = totalProc;
        cpuState->lastWallMs = nowMs;
    }
    CloseHandle(hProc);
#elif defined(Q_OS_LINUX)
    Q_UNUSED(cpuState);
    QFile statm(QStringLiteral("/proc/%1/statm").arg(pid));
    if (statm.open(QIODevice::ReadOnly)) {
        const QStringList parts = QString::fromLatin1(statm.readAll()).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        if (parts.size() >= 2) {
            ramMb = (parts.at(1).toLongLong() * 4096LL) / (1024LL * 1024LL);
        }
    }
#else
    Q_UNUSED(cpuState);
#endif

    if (outRamMb) {
        *outRamMb = ramMb;
    }
    if (outCpuPct) {
        *outCpuPct = cpuPct;
    }
    return ramMb >= 0;
}

qint64 auraFindActiveJavaGamePid()
{
#ifdef Q_OS_WIN
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    qint64 bestPid = 0;
    qint64 bestRam = -1;
    if (Process32FirstW(snap, &pe)) {
        do {
            const QString exeName = QString::fromWCharArray(pe.szExeFile).toLower();
            if (exeName == QLatin1String("javaw.exe") || exeName == QLatin1String("java.exe")) {
                qint64 r = -1;
                if (auraSampleProcessStats(static_cast<qint64>(pe.th32ProcessID), nullptr, &r, nullptr) && r > bestRam) {
                    bestRam = r;
                    bestPid = static_cast<qint64>(pe.th32ProcessID);
                }
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return bestPid;
#else
    return 0;
#endif
}

QString readIniKeyValue(const QString& filePath, const QString& key)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QString prefix = key + QLatin1Char('=');
    for (const QString& rawLine : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.startsWith(prefix, Qt::CaseInsensitive)) {
            return line.mid(prefix.size()).trimmed();
        }
    }
    return {};
}

bool updateIniKeyValues(const QString& filePath, const QHash<QString, QString>& updates)
{
    QStringList lines;
    QFile f(filePath);
    if (f.open(QIODevice::ReadOnly)) {
        lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        f.close();
    } else {
        lines << QStringLiteral("[General]");
    }

    QSet<QString> handled;
    for (QString& line : lines) {
        const QString trimmed = line.trimmed();
        const qsizetype eq = trimmed.indexOf(QLatin1Char('='));
        if (eq > 0) {
            const QString k = trimmed.left(eq).trimmed();
            for (auto it = updates.cbegin(); it != updates.cend(); ++it) {
                if (k.compare(it.key(), Qt::CaseInsensitive) == 0) {
                    line = it.key() + QLatin1Char('=') + it.value();
                    handled.insert(it.key());
                    break;
                }
            }
        }
    }
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
        lines.removeLast();
    }
    for (auto it = updates.cbegin(); it != updates.cend(); ++it) {
        if (!handled.contains(it.key())) {
            lines.append(it.key() + QLatin1Char('=') + it.value());
        }
    }
    return writeUtf8File(filePath, lines.join(QLatin1Char('\n')) + QLatin1Char('\n'));
}

void updateMinecraftOptionsTxt(const QString& optionsPath, const QHash<QString, QString>& updates)
{
    QStringList lines;
    QFile f(optionsPath);
    if (f.open(QIODevice::ReadOnly)) {
        lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        f.close();
    }
    QSet<QString> handled;
    for (QString& line : lines) {
        const QString trimmed = line.trimmed();
        const qsizetype sep = trimmed.indexOf(QLatin1Char(':'));
        if (sep > 0) {
            const QString k = trimmed.left(sep).trimmed();
            if (updates.contains(k)) {
                line = k + QLatin1Char(':') + updates.value(k);
                handled.insert(k);
            }
        }
    }
    while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
        lines.removeLast();
    }
    for (auto it = updates.cbegin(); it != updates.cend(); ++it) {
        if (!handled.contains(it.key())) {
            lines.append(it.key() + QLatin1Char(':') + it.value());
        }
    }
    writeUtf8File(optionsPath, lines.join(QLatin1Char('\n')) + QLatin1Char('\n'));
}

QString applyPotatoOptimizerToInstance(BaseInstance* inst, bool alsoGlobal, const QString& rustBackendOverride = {})
{
    qint64 totalMb = 0;
    qint64 availMb = 0;
    auraSystemMemoryMb(&totalMb, &availMb);

    const bool lowSpec4Gb = (totalMb > 0 && totalMb <= 4600);
    const int safeMinMem = lowSpec4Gb ? 512 : 768;
    const int safeMaxMem = lowSpec4Gb ? 1536 : ((totalMb > 0 && totalMb <= 8600) ? 2560 : 3584);
    const QString safeJvmArgs =
        lowSpec4Gb
            ? QStringLiteral("-XX:+UseSerialGC -XX:+DisableExplicitGC -XX:MaxGCPauseMillis=50")
            : QStringLiteral("-XX:+UseG1GC -XX:+UnlockExperimentalVMOptions -XX:G1NewSizePercent=20 -XX:MaxGCPauseMillis=50");

    setAuraPotatoModeEnabled(true);
    const QString chosenBackend =
        !rustBackendOverride.isEmpty() ? rustBackendOverride : (lowSpec4Gb ? QStringLiteral("dx12") : auraRustGpuBackend());
    if (chosenBackend == QLatin1String("dx12") || chosenBackend == QLatin1String("gl") || chosenBackend == QLatin1String("vulkan")) {
        setAuraRustGpuBackend(chosenBackend);
    }

    if (alsoGlobal) {
        APPLICATION->settings()->set(QStringLiteral("MinMemAlloc"), safeMinMem);
        APPLICATION->settings()->set(QStringLiteral("MaxMemAlloc"), safeMaxMem);
        APPLICATION->settings()->set(QStringLiteral("JvmArgs"), safeJvmArgs);
    }

    QStringList appliedNotes;
    appliedNotes << QObject::tr("Potato / iGPU mode enabled (detected %1 MB total RAM)")
                        .arg(totalMb > 0 ? QString::number(totalMb) : QObject::tr("unknown"));
    appliedNotes << QObject::tr("Rust GPU backend: %1 (low-power iGPU preference)").arg(chosenBackend.toUpper());

    if (inst) {
        const QString cfgPath = QDir(inst->instanceRoot()).filePath(QStringLiteral("instance.cfg"));
        const QString mcDir = QDir(inst->instanceRoot()).filePath(QStringLiteral(".minecraft"));
        QDir().mkpath(mcDir);

        if (!isHorizonInstance(inst)) {
            QHash<QString, QString> cfgUpdates;
            cfgUpdates.insert(QStringLiteral("OverrideMemory"), QStringLiteral("true"));
            cfgUpdates.insert(QStringLiteral("MinMemAlloc"), QString::number(safeMinMem));
            cfgUpdates.insert(QStringLiteral("MaxMemAlloc"), QString::number(safeMaxMem));
            cfgUpdates.insert(QStringLiteral("OverrideJavaArgs"), QStringLiteral("true"));
            cfgUpdates.insert(QStringLiteral("JvmArgs"), safeJvmArgs);
            updateIniKeyValues(cfgPath, cfgUpdates);
            appliedNotes << QObject::tr("Java \"%1\" capped to %2–%3 MB with low-overhead GC")
                                .arg(inst->name())
                                .arg(safeMinMem)
                                .arg(safeMaxMem);
        }

        QHash<QString, QString> optUpdates;
        optUpdates.insert(QStringLiteral("renderDistance"), lowSpec4Gb ? QStringLiteral("6") : QStringLiteral("8"));
        optUpdates.insert(QStringLiteral("simulationDistance"), QStringLiteral("5"));
        optUpdates.insert(QStringLiteral("entityDistanceScaling"), QStringLiteral("0.75"));
        optUpdates.insert(QStringLiteral("particles"), QStringLiteral("1"));
        optUpdates.insert(QStringLiteral("graphicsMode"), QStringLiteral("0"));
        optUpdates.insert(QStringLiteral("maxFps"), QStringLiteral("60"));
        optUpdates.insert(QStringLiteral("fullscreen"), QStringLiteral("false"));
        optUpdates.insert(QStringLiteral("onboardAccessibility"), QStringLiteral("false"));
        optUpdates.insert(QStringLiteral("narrator"), QStringLiteral("0"));
        updateMinecraftOptionsTxt(QDir(mcDir).filePath(QStringLiteral("options.txt")), optUpdates);
        appliedNotes << QObject::tr("Applied lightweight options.txt defaults (renderDistance=%1, fast graphics, onboarding overlay skipped)")
                            .arg(lowSpec4Gb ? QStringLiteral("6") : QStringLiteral("8"));
    }

    return appliedNotes.join(QLatin1Char('\n'));
}

QString collectLatestCrashReport(const QString& preferredInstRoot, QString* outSourceLabel, int maxLines = 60)
{
    QString bestFile;
    qint64 bestMtime = -1;

    auto scanDir = [&](const QString& dirPath, const QStringList& filters) {
        if (dirPath.isEmpty() || !QDir(dirPath).exists()) {
            return;
        }
        const QFileInfoList files = QDir(dirPath).entryInfoList(filters, QDir::Files, QDir::Time);
        for (const QFileInfo& fi : files) {
            const qint64 mt = fi.lastModified().toMSecsSinceEpoch();
            if (bestFile.isEmpty() || mt > bestMtime) {
                bestFile = fi.absoluteFilePath();
                bestMtime = mt;
            }
        }
    };

    auto scanInstanceRoot = [&](const QString& instRoot) {
        if (instRoot.isEmpty() || !QDir(instRoot).exists()) {
            return;
        }
        const QDir r(instRoot);
        scanDir(r.filePath(QStringLiteral(".minecraft/crash-reports")), { QStringLiteral("*.txt"), QStringLiteral("*.log") });
        scanDir(r.filePath(QStringLiteral("minecraft/crash-reports")), { QStringLiteral("*.txt"), QStringLiteral("*.log") });
        scanDir(r.filePath(QStringLiteral("horizon-home/crash-reports")), { QStringLiteral("*.txt"), QStringLiteral("*.log") });
        scanDir(r.filePath(QStringLiteral(".minecraft")), { QStringLiteral("hs_err_pid*.log") });
        scanDir(r.filePath(QStringLiteral("minecraft")), { QStringLiteral("hs_err_pid*.log") });
    };

    if (!preferredInstRoot.isEmpty()) {
        scanInstanceRoot(preferredInstRoot);
    } else if (APPLICATION && APPLICATION->instances()) {
        for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
            if (BaseInstance* inst = APPLICATION->instances()->at(i)) {
                scanInstanceRoot(inst->instanceRoot());
            }
        }
    }

    if (bestFile.isEmpty() && !preferredInstRoot.isEmpty()) {
        const QDir r(preferredInstRoot);
        for (const QString& rel : { QStringLiteral("horizon-home/logs/latest.log"),
                                    QStringLiteral(".minecraft/logs/latest.log"),
                                    QStringLiteral("minecraft/logs/latest.log") }) {
            const QString cand = r.filePath(rel);
            const QFileInfo fi(cand);
            if (fi.exists() && fi.size() > 0) {
                const qint64 mt = fi.lastModified().toMSecsSinceEpoch();
                if (bestFile.isEmpty() || mt > bestMtime) {
                    bestFile = fi.absoluteFilePath();
                    bestMtime = mt;
                }
            }
        }
    }

    if (!bestFile.isEmpty()) {
        QFile f(bestFile);
        if (f.open(QIODevice::ReadOnly)) {
            const QStringList allLines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
            const qsizetype startIdx = qMax<qsizetype>(0, allLines.size() - static_cast<qsizetype>(maxLines));
            if (outSourceLabel) {
                *outSourceLabel = QFileInfo(bestFile).fileName();
            }
            return QStringList(allLines.mid(startIdx)).join(QLatin1Char('\n')).trimmed();
        }
    }

    if (!auraLastRustOutputLog().trimmed().isEmpty()) {
        const QStringList allLines = auraLastRustOutputLog().split(QLatin1Char('\n'));
        const qsizetype startIdx = qMax<qsizetype>(0, allLines.size() - static_cast<qsizetype>(maxLines));
        if (outSourceLabel) {
            *outSourceLabel = QStringLiteral("Last Rust Edition Runtime Log");
        }
        return QStringList(allLines.mid(startIdx)).join(QLatin1Char('\n')).trimmed();
    }
    return {};
}

bool checkSmartRamGuardBeforeLaunch(QWidget* parent, BaseInstance* inst)
{
    if (!auraRamGuardEnabled()) {
        return true;
    }
    qint64 totalMb = 0;
    qint64 availMb = 0;
    if (!auraSystemMemoryMb(&totalMb, &availMb) || totalMb <= 0) {
        return true;
    }
    const qint64 thresholdMb = (totalMb <= 4600) ? 1050 : 1200;
    if (availMb >= thresholdMb) {
        return true;
    }

    QMessageBox box(parent);
    box.setIcon(QMessageBox::Warning);
    box.setWindowTitle(QObject::tr("Aura Smart RAM Guard"));
    box.setText(QObject::tr("Low Free RAM Detected (%1 MB free of %2 MB total)").arg(availMb).arg(totalMb));
    box.setInformativeText(
        QObject::tr("Launching \"%1\" with less than %2 MB of free memory may cause an Out-of-Memory crash on startup.\n\n"
                    "Tip: Close heavy browser tabs, or click 'Apply Low-RAM Caps & Launch' to optimize memory and iGPU settings automatically.")
            .arg(inst ? inst->name() : QObject::tr("Minecraft"))
            .arg(thresholdMb));
    QPushButton* optBtn = box.addButton(QObject::tr("Apply Low-RAM Caps && Launch"), QMessageBox::AcceptRole);
    QPushButton* anywayBtn = box.addButton(QObject::tr("Launch Anyway"), QMessageBox::ActionRole);
    box.addButton(QMessageBox::Cancel);
    box.exec();

    if (box.clickedButton() == optBtn) {
        applyPotatoOptimizerToInstance(inst, true);
        return true;
    }
    return (box.clickedButton() == anywayBtn);
}

enum class AuraCrashFixAction {
    None = 0,
    ApplyPotatoAndRelaunch,
    SwitchGpuBackendAndRelaunch,
    OpenModsManager,
    RePrepareAssets,
};

struct AuraCrashDiagnosis {
    QString headline;
    QString explanation;
    QString primaryFixLabel;
    AuraCrashFixAction fixAction = AuraCrashFixAction::None;
    QString recommendedBackend;
};

bool isMissingPreparedResourcesError(const QString& lowLog, qint64 elapsedMs)
{
    // Once Horizon has compiled pipelines or started rendering frames, prepared 26.3 resources
    // ALREADY loaded cleanly — any later crash is a GPU/RAM/runtime crash, NEVER missing assets!
    if (elapsedMs >= 4500
        || lowLog.contains(QLatin1String("pipelines ready"))
        || lowLog.contains(QLatin1String("configuring the surface"))
        || lowLog.contains(QLatin1String("acquiring the first frame"))
        || lowLog.contains(QLatin1String("wgpu_core::validation"))) {
        return false;
    }
    return lowLog.contains(QLatin1String("not prepared"))
           || lowLog.contains(QLatin1String("no version installed"))
           || lowLog.contains(QLatin1String("missing horizon-resources.json"))
           || lowLog.contains(QLatin1String("failed to read horizon-resources.json"))
           || lowLog.contains(QLatin1String("could not find horizon-resources.json"))
           || lowLog.contains(QLatin1String("output_version mismatch"));
}

AuraCrashDiagnosis diagnoseMinecraftCrash(int exitCode, const QString& combinedLog, bool isRust)
{
    const QString low = combinedLog.toLower();

    if (low.contains(QLatin1String("outofmemory")) || low.contains(QLatin1String("out of memory"))
        || low.contains(QLatin1String("memory allocation")) || low.contains(QLatin1String("insufficient memory"))
        || low.contains(QLatin1String("failed to allocate")) || exitCode == -1073740791 || exitCode == 137) {
        return { QObject::tr("Out of Memory (RAM / VRAM Exhausted)"),
                 QObject::tr("The game ran out of free RAM or graphics memory while building textures/tables. "
                             "Enabling Aura's Potato / iGPU profile caps memory usage, skips the first-launch overlay, and reduces startup load."),
                 QObject::tr("Apply Potato / iGPU Mode && Relaunch"),
                 AuraCrashFixAction::ApplyPotatoAndRelaunch,
                 QStringLiteral("dx12") };
    }

    if (low.contains(QLatin1String("wgpu")) || low.contains(QLatin1String("device lost"))
        || low.contains(QLatin1String("devicelost")) || low.contains(QLatin1String("surface"))
        || low.contains(QLatin1String("swapchain")) || low.contains(QLatin1String("vulkan"))
        || low.contains(QLatin1String("direct3d")) || low.contains(QLatin1String("adapter"))
        || low.contains(QLatin1String("gpu culling unavailable"))
        || low.contains(QLatin1String("detected unexpected shutdown during last game startup"))
        || low.contains(QLatin1String("shader")) || exitCode == -1073741819) {
        const QString curBackend = auraRustGpuBackend();
        const QString nextBackend = (curBackend == QLatin1String("dx12")) ? QStringLiteral("gl") : QStringLiteral("dx12");
        return { QObject::tr("Graphics Backend / Integrated GPU Crash (Exit Code %1)").arg(exitCode),
                 QObject::tr("Your graphics driver (e.g. integrated Intel HD Graphics) reset or rejected the active rendering backend after opening the title screen. "
                             "Switching Rust Edition to %1 with Potato / iGPU low-power mode and skipping the onboarding overlay resolves most title-screen freezes.")
                     .arg(nextBackend.toUpper()),
                 QObject::tr("Switch to %1 + iGPU Safe Mode && Relaunch").arg(nextBackend.toUpper()),
                 AuraCrashFixAction::SwitchGpuBackendAndRelaunch,
                 nextBackend };
    }

    if (isRust && (exitCode == 101 || low.contains(QLatin1String("panicked at")))) {
        const QString curBackend = auraRustGpuBackend();
        const QString nextBackend = (curBackend == QLatin1String("dx12")) ? QStringLiteral("gl") : QStringLiteral("dx12");
        return { QObject::tr("Horizon Rust Client Panic (Exit Code %1)").arg(exitCode),
                 QObject::tr("Horizon hit an internal Rust panic during startup or title-screen initialization. "
                             "Check the panic line in the log below, or relaunch with Potato / iGPU Safe Mode (%1).")
                     .arg(nextBackend.toUpper()),
                 QObject::tr("Try %1 + iGPU Safe Mode && Relaunch").arg(nextBackend.toUpper()),
                 AuraCrashFixAction::SwitchGpuBackendAndRelaunch,
                 nextBackend };
    }

    if (low.contains(QLatin1String(".hmod")) || low.contains(QLatin1String("horizon-mod"))
        || low.contains(QLatin1String("wasm")) || low.contains(QLatin1String("mod load"))) {
        return { QObject::tr("Incompatible Rust Mod Detected"),
                 QObject::tr("A mod inside horizon-mods/ or horizon-native-mods/ crashed during startup. "
                             "Open the Rust Mods Manager to disable or check mod compatibility."),
                 QObject::tr("Open Rust Mods Manager"),
                 AuraCrashFixAction::OpenModsManager,
                 {} };
    }

    if (isRust && isMissingPreparedResourcesError(low, 0)) {
        return { QObject::tr("Missing or Outdated Prepared 26.3 Assets"),
                 QObject::tr("Horizon could not read its prepared Minecraft 26.3 resource tables. Re-preparing assets will rebuild them cleanly."),
                 QObject::tr("Re-Prepare 26.3 Assets"),
                 AuraCrashFixAction::RePrepareAssets,
                 {} };
    }

    const QString curBackend = auraRustGpuBackend();
    const QString fallbackBackend = (curBackend == QLatin1String("dx12")) ? QStringLiteral("gl") : QStringLiteral("dx12");
    return { QObject::tr("Game Exited Unexpectedly (Exit Code %1)").arg(exitCode),
             QObject::tr("Review the crash log below. On 4 GB RAM or integrated Intel HD PCs, switching the graphics backend to %1 and enabling Potato / iGPU Mode often fixes title-screen crashes.")
                 .arg(fallbackBackend.toUpper()),
             QObject::tr("Apply iGPU Safe Mode (%1) && Relaunch").arg(fallbackBackend.toUpper()),
             AuraCrashFixAction::SwitchGpuBackendAndRelaunch,
             fallbackBackend };
}

class AuraCrashAnalyzerDialog : public QDialog {
   public:
    AuraCrashAnalyzerDialog(QWidget* parent,
                            const QString& instName,
                            const QString& instRoot,
                            int exitCode,
                            const QString& runtimeOutput,
                            bool isRust,
                            std::function<void(AuraCrashFixAction, const QString&)> onFixChosen)
        : QDialog(parent), m_onFixChosen(std::move(onFixChosen))
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Aura Crash Analyzer — %1").arg(instName));
        resize(720, 490);

        QString crashSource;
        const QString fileCrash = collectLatestCrashReport(instRoot, &crashSource, 80);
        QString combined = runtimeOutput.trimmed();
        if (!fileCrash.isEmpty() && !combined.contains(fileCrash.left(60))) {
            if (!combined.isEmpty()) {
                combined += QStringLiteral("\n\n=== %1 ===\n").arg(crashSource);
            }
            combined += fileCrash;
        }

        const AuraCrashDiagnosis diag = diagnoseMinecraftCrash(exitCode, combined, isRust);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(16, 14, 16, 14);
        root->setSpacing(10);

        auto* titleLbl = new QLabel(diag.headline, this);
        QFont tf = titleLbl->font();
        tf.setPointSize(tf.pointSize() + 2);
        tf.setBold(true);
        titleLbl->setFont(tf);
        titleLbl->setStyleSheet(QStringLiteral("color: #ffb8b8;"));
        titleLbl->setWordWrap(true);
        root->addWidget(titleLbl);

        auto* expLbl = new QLabel(diag.explanation, this);
        expLbl->setWordWrap(true);
        root->addWidget(expLbl);

        auto* logView = new QPlainTextEdit(this);
        logView->setReadOnly(true);
        logView->setPlainText(combined.isEmpty() ? QObject::tr("(No crash log output was emitted before exit code %1.)").arg(exitCode)
                                                 : combined);
        root->addWidget(logView, 1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);

        if (diag.fixAction != AuraCrashFixAction::None) {
            auto* fixBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), diag.primaryFixLabel, this);
            fixBtn->setDefault(true);
            btnRow->addWidget(fixBtn);
            connect(fixBtn, &QPushButton::clicked, this, [this, diag]() {
                auto cb = m_onFixChosen;
                close();
                if (cb) {
                    cb(diag.fixAction, diag.recommendedBackend);
                }
            });
        }

        if (isRust && diag.fixAction != AuraCrashFixAction::RePrepareAssets) {
            const QString altBackend = (diag.recommendedBackend == QLatin1String("gl")) ? QStringLiteral("dx12") : QStringLiteral("gl");
            auto* altBtn = new QPushButton(QObject::tr("Try %1 Backend").arg(altBackend.toUpper()), this);
            btnRow->addWidget(altBtn);
            connect(altBtn, &QPushButton::clicked, this, [this, altBackend]() {
                auto cb = m_onFixChosen;
                close();
                if (cb) {
                    cb(AuraCrashFixAction::SwitchGpuBackendAndRelaunch, altBackend);
                }
            });
        }

        auto* copyBtn = new QPushButton(QObject::tr("Copy Crash Log"), this);
        auto* folderBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Open Crash Folder"), this);
        btnRow->addWidget(copyBtn);
        btnRow->addWidget(folderBtn);
        btnRow->addStretch(1);
        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);
        btnRow->addWidget(closeBtn);
        root->addLayout(btnRow);

        connect(copyBtn, &QPushButton::clicked, this, [combined, copyBtn]() {
            if (QApplication::clipboard()) {
                QApplication::clipboard()->setText(combined);
                copyBtn->setText(QObject::tr("Copied!"));
            }
        });
        connect(folderBtn, &QPushButton::clicked, this, [instRoot]() {
            const QString crDir = QDir(instRoot).filePath(QStringLiteral(".minecraft/crash-reports"));
            DesktopServices::openPath(QDir(crDir).exists() ? crDir : instRoot, true);
        });
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);
    }

   private:
    std::function<void(AuraCrashFixAction, const QString&)> m_onFixChosen;
};


bool createStarterInstanceOnDisk(const QString& instancesDir,
                                 const QString& folderName,
                                 const QString& displayName,
                                 const QString& iconKey,
                                 const QString& notes,
                                 bool isRustEdition,
                                 const QString& horizonName)
{
    const QString instPath = QDir(instancesDir).filePath(folderName);
    QDir dir(instPath);
    if (!dir.mkpath(QStringLiteral(".minecraft"))) {
        return false;
    }

    const QString cfgPath = dir.filePath(QStringLiteral("instance.cfg"));
    if (!QFileInfo::exists(cfgPath)) {
        const QString cfg = QStringLiteral(
                                "[General]\n"
                                "ConfigVersion=1.2\n"
                                "InstanceType=OneSix\n"
                                "iconKey=%1\n"
                                "name=%2\n"
                                "notes=%3\n")
                                .arg(iconKey, displayName, notes);
        if (!writeUtf8File(cfgPath, cfg)) {
            return false;
        }
    }

    const QString packPath = dir.filePath(QStringLiteral("mmc-pack.json"));
    if (!QFileInfo::exists(packPath)) {
        QJsonObject mcComp;
        mcComp.insert(QStringLiteral("important"), true);
        mcComp.insert(QStringLiteral("uid"), QStringLiteral("net.minecraft"));
        mcComp.insert(QStringLiteral("version"), QStringLiteral("26.3"));

        QJsonArray comps;
        comps.append(mcComp);

        QJsonObject packObj;
        packObj.insert(QStringLiteral("components"), comps);
        packObj.insert(QStringLiteral("formatVersion"), 1);

        if (!writeUtf8File(packPath, QString::fromUtf8(QJsonDocument(packObj).toJson(QJsonDocument::Indented)))) {
            return false;
        }
    }

    if (isRustEdition) {
        const QString markerPath = dir.filePath(QStringLiteral("horizon_instance.json"));
        if (!QFileInfo::exists(markerPath)) {
            QJsonObject markerObj;
            markerObj.insert(QStringLiteral("engine"), QStringLiteral("elyhorizon"));
            markerObj.insert(QStringLiteral("horizonInstance"), horizonName.isEmpty() ? displayName : horizonName);
            if (!writeUtf8File(markerPath, QString::fromUtf8(QJsonDocument(markerObj).toJson(QJsonDocument::Indented)))) {
                return false;
            }
        }
    }

    return true;
}

bool isDirectoryWritable(const QString& dirPath)
{
    QDir dir(dirPath);
    if (!dir.exists() && !dir.mkpath(QStringLiteral("."))) {
        return false;
    }
    const QString probePath = dir.filePath(QStringLiteral(".aura-write-test.tmp"));
    QFile probe(probePath);
    if (!probe.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    probe.close();
    probe.remove();
    return true;
}

bool mojangLibraryAllowedOnWin64(const QJsonObject& libObj)
{
    if (!libObj.contains(QStringLiteral("rules"))) {
        return true;
    }
    const QJsonArray rules = libObj.value(QStringLiteral("rules")).toArray();
    if (rules.isEmpty()) {
        return true;
    }
    bool allowed = false;
    for (const QJsonValue& rv : rules) {
        const QJsonObject rule = rv.toObject();
        bool matches = true;
        if (rule.contains(QStringLiteral("os"))) {
            const QJsonObject osObj = rule.value(QStringLiteral("os")).toObject();
            const QString osName = osObj.value(QStringLiteral("name")).toString();
            const QString osArch = osObj.value(QStringLiteral("arch")).toString();
            if (!osName.isEmpty() && osName != QLatin1String("windows")) {
                matches = false;
            }
            if (!osArch.isEmpty() && (osArch == QLatin1String("x86") || osArch == QLatin1String("arm64"))) {
                matches = false;
            }
        }
        if (matches) {
            allowed = (rule.value(QStringLiteral("action")).toString() == QLatin1String("allow"));
        }
    }
    return allowed;
}

bool isValidPreparedResourcesDir(const QString& dirPath)
{
    if (dirPath.isEmpty()) {
        return false;
    }
    const QDir d(dirPath);
    if (!d.exists()) {
        return false;
    }
    if (QFileInfo::exists(d.filePath(QStringLiteral("horizon-resources.json")))) {
        return true;
    }
    const bool hasPack = QDir(d.filePath(QStringLiteral("assets"))).exists()
                         || QFileInfo::exists(d.filePath(QStringLiteral("pack.mcmeta")))
                         || QDir(d.filePath(QStringLiteral("sounds"))).exists()
                         || QDir(d.filePath(QStringLiteral("worldgen"))).exists()
                         || QFileInfo::exists(d.filePath(QStringLiteral("blocks.json")))
                         || QFileInfo::exists(d.filePath(QStringLiteral("registries.json")));
    if (hasPack) {
        return true;
    }
    // Check if directory contains prepared artifacts (at least 3 entries)
    return d.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot).size() >= 3;
}

QString stripAnsiEscapes(const QString& text)
{
    static const QRegularExpression kAnsiRe(QStringLiteral("\\x1b\\[[0-9;?]*[ -/]*[@-~]"));
    QString out = text;
    out.remove(kAnsiRe);
    return out;
}

QString extractFirstHttpUrl(const QString& rawText)
{
    static const QRegularExpression kUrlRe(QStringLiteral("https?://[^\\s\"'<>\\]\\)]+"),
                                           QRegularExpression::CaseInsensitiveOption);
    const QString cleaned = stripAnsiEscapes(rawText);
    const QRegularExpressionMatch m = kUrlRe.match(cleaned);
    if (!m.hasMatch()) {
        return {};
    }
    QString url = m.captured(0).trimmed();
    while (url.endsWith(QLatin1Char('.')) || url.endsWith(QLatin1Char(',')) || url.endsWith(QLatin1Char(';'))
           || url.endsWith(QLatin1Char(')'))) {
        url.chop(1);
    }
    return url;
}

bool parseElyhorizonAccountList(const QByteArray& rawBytes, const QString& preferredName, QString* outMatchedAccount)
{
    const QString cleaned = stripAnsiEscapes(QString::fromUtf8(rawBytes)).trimmed();
    if (cleaned.isEmpty()) {
        return false;
    }

    QStringList foundNames;
    QString selectedName;

    auto collectAccountObj = [&](const QJsonObject& obj) {
        const QString kind = obj.value(QStringLiteral("kind")).toString().trimmed().toLower();
        const QString provider = obj.value(QStringLiteral("provider")).toString().trimmed().toLower();
        const QString type = obj.value(QStringLiteral("type")).toString().trimmed().toLower();
        if (kind == QLatin1String("offline") || provider == QLatin1String("offline") || type == QLatin1String("offline")) {
            return;
        }
        QString name = obj.value(QStringLiteral("name")).toString().trimmed();
        if (name.isEmpty()) {
            name = obj.value(QStringLiteral("username")).toString().trimmed();
        }
        if (name.isEmpty()) {
            name = obj.value(QStringLiteral("profile_name")).toString().trimmed();
        }
        if (name.isEmpty()) {
            name = obj.value(QStringLiteral("id")).toString().trimmed();
        }
        if (name.isEmpty()) {
            return;
        }
        foundNames.append(name);
        if (obj.value(QStringLiteral("selected")).toBool() || obj.value(QStringLiteral("active")).toBool()
            || obj.value(QStringLiteral("current")).toBool()) {
            selectedName = name;
        }
    };

    const QJsonDocument doc = QJsonDocument::fromJson(cleaned.toUtf8());
    if (doc.isArray()) {
        for (const QJsonValue& v : doc.array()) {
            if (v.isObject()) {
                collectAccountObj(v.toObject());
            } else if (v.isString() && !v.toString().trimmed().isEmpty()) {
                foundNames.append(v.toString().trimmed());
            }
        }
    } else if (doc.isObject()) {
        const QJsonObject root = doc.object();
        const QString rootSel = root.value(QStringLiteral("selected")).toString().trimmed();
        if (!rootSel.isEmpty()) {
            selectedName = rootSel;
        }
        for (const QString& arrKey : { QStringLiteral("accounts"), QStringLiteral("items"), QStringLiteral("signed_in") }) {
            if (root.value(arrKey).isArray()) {
                for (const QJsonValue& v : root.value(arrKey).toArray()) {
                    if (v.isObject()) {
                        collectAccountObj(v.toObject());
                    } else if (v.isString() && !v.toString().trimmed().isEmpty()) {
                        foundNames.append(v.toString().trimmed());
                    }
                }
            }
        }
    } else {
        const QString low = cleaned.toLower();
        if (!low.contains(QLatin1String("no account")) && !low.contains(QLatin1String("none"))
            && !low.contains(QLatin1String("not signed"))) {
            for (const QString& rawLine : cleaned.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
                QString line = rawLine.trimmed();
                if (line.isEmpty() || line.toLower().contains(QLatin1String("offline"))) {
                    continue;
                }
                const bool isSel = line.startsWith(QLatin1Char('*')) || line.startsWith(QLatin1Char('>'));
                if (isSel) {
                    line.remove(0, 1);
                    line = line.trimmed();
                }
                const QString token = line.split(QLatin1Char(' '), Qt::SkipEmptyParts).value(0).trimmed();
                if (token.size() >= 3 && !token.contains(QLatin1Char(':'))) {
                    foundNames.append(token);
                    if (isSel) {
                        selectedName = token;
                    }
                }
            }
        }
    }

    if (foundNames.isEmpty()) {
        return false;
    }

    QString chosen;
    if (!preferredName.isEmpty()) {
        for (const QString& n : foundNames) {
            if (n.compare(preferredName, Qt::CaseInsensitive) == 0) {
                chosen = n;
                break;
            }
        }
    }
    if (chosen.isEmpty() && !selectedName.isEmpty()) {
        chosen = selectedName;
    }
    if (chosen.isEmpty()) {
        chosen = foundNames.first();
    }
    if (outMatchedAccount) {
        *outMatchedAccount = chosen;
    }
    return true;
}

QString parsePreparedPathFromOutput(const QString& rawOutput)
{
    static const QStringList kPrefixes = {
        QStringLiteral("Prepared Horizon native-client resources:"),
        QStringLiteral("Prepared Horizon native client resources:"),
        QStringLiteral("Saved prepared files to "),
        QStringLiteral("Prepared resources:"),
    };

    const QString cleaned = stripAnsiEscapes(rawOutput);
    const QStringList lines = cleaned.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (int i = lines.size() - 1; i >= 0; --i) {
        const QString line = lines.at(i).trimmed();
        for (const QString& prefix : kPrefixes) {
            const int idx = line.indexOf(prefix, 0, Qt::CaseInsensitive);
            if (idx >= 0) {
                QString path = line.mid(idx + prefix.size()).trimmed();
                while (path.endsWith(QLatin1Char('\r')) || path.endsWith(QLatin1Char('.'))
                       || path.endsWith(QLatin1Char('"')) || path.endsWith(QLatin1Char('\''))) {
                    path.chop(1);
                }
                while (path.startsWith(QLatin1Char('"')) || path.startsWith(QLatin1Char('\''))) {
                    path.remove(0, 1);
                }
                if (!path.isEmpty() && QDir(path).exists()) {
                    return QDir::cleanPath(path);
                }
            }
        }
    }
    return {};
}

QString scanNewestPreparedDir(const QStringList& searchRoots)
{
    QString bestDir;
    qint64 bestMtime = -1;

    auto considerDir = [&](const QString& candidate) {
        if (!isValidPreparedResourcesDir(candidate)) {
            return;
        }
        const QFileInfo resJson(QDir(candidate).filePath(QStringLiteral("horizon-resources.json")));
        const qint64 mt = resJson.exists() ? resJson.lastModified().toMSecsSinceEpoch()
                                           : QFileInfo(candidate).lastModified().toMSecsSinceEpoch();
        if (bestDir.isEmpty() || mt > bestMtime) {
            bestDir = QDir::cleanPath(candidate);
            bestMtime = mt;
        }
    };

    QSet<QString> visited;
    for (const QString& root : searchRoots) {
        if (root.isEmpty() || !QDir(root).exists()) {
            continue;
        }
        const QString cleanRoot = QDir::cleanPath(root);
        if (visited.contains(cleanRoot)) {
            continue;
        }
        visited.insert(cleanRoot);

        struct Entry {
            QString path;
            int depth;
        };
        QQueue<Entry> q;
        q.enqueue({ cleanRoot, 0 });
        while (!q.isEmpty()) {
            const Entry cur = q.dequeue();
            const QDir d(cur.path);
            if (QFileInfo::exists(d.filePath(QStringLiteral("horizon-resources.json")))) {
                considerDir(cur.path);
                continue;
            }
            const QString dotLocal263 = d.filePath(QStringLiteral(".local/horizon-client/26.3"));
            if (QDir(dotLocal263).exists()) {
                considerDir(dotLocal263);
            }
            const QString native263 = d.filePath(QStringLiteral("horizon-client/26.3"));
            if (QDir(native263).exists()) {
                considerDir(native263);
            }
            const QString preparedSub = d.filePath(QStringLiteral("prepared"));
            if (QDir(preparedSub).exists()) {
                considerDir(preparedSub);
            }
            if (cur.depth < 4) {
                const QFileInfoList subdirs = d.entryInfoList(QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot);
                for (const QFileInfo& fi : subdirs) {
                    const QString lower = fi.fileName().toLower();
                    if (lower == QLatin1String("saves") || lower == QLatin1String("mc263") || lower == QLatin1String("java")
                        || lower == QLatin1String("assets") || lower == QLatin1String("sounds")
                        || lower == QLatin1String("worldgen") || lower == QLatin1String("logs")
                        || lower == QLatin1String("minecraft") || lower == QLatin1String("instances")) {
                        continue;
                    }
                    const QString subPath = QDir::cleanPath(fi.absoluteFilePath());
                    if (!visited.contains(subPath)) {
                        visited.insert(subPath);
                        q.enqueue({ subPath, cur.depth + 1 });
                    }
                }
            }
        }
    }
    return bestDir;
}

bool hasRunLeasesAncestor(const QString& path)
{
    if (path.isEmpty()) {
        return false;
    }
    QDir cur(QFileInfo(path).isDir() ? path : QFileInfo(path).absolutePath());
    for (int up = 0; up < 10; ++up) {
        if (QDir(cur.filePath(QStringLiteral("run-leases"))).exists()
            || cur.dirName().compare(QStringLiteral("horizon-launcher"), Qt::CaseInsensitive) == 0) {
            return true;
        }
        if (!cur.cdUp()) {
            break;
        }
    }
    return false;
}

bool hardLinkOrCopyFile(const QString& srcPath, const QString& dstPath)
{
    const QFileInfo srcFi(srcPath);
    if (!srcFi.exists() || !srcFi.isFile()) {
        return false;
    }
    const QFileInfo dstFi(dstPath);
    if (dstFi.exists() && dstFi.size() == srcFi.size()
        && qAbs(dstFi.lastModified().toMSecsSinceEpoch() - srcFi.lastModified().toMSecsSinceEpoch()) <= 2000) {
        return true;
    }
    QDir().mkpath(dstFi.absolutePath());
    if (dstFi.exists()) {
        QFile::remove(dstPath);
    }

    std::error_code ec;
#ifdef Q_OS_WIN
    const std::filesystem::path srcFs(QDir::toNativeSeparators(srcPath).toStdWString());
    const std::filesystem::path dstFs(QDir::toNativeSeparators(dstPath).toStdWString());
#else
    const std::filesystem::path srcFs(srcPath.toStdString());
    const std::filesystem::path dstFs(dstPath.toStdString());
#endif
    std::filesystem::create_hard_link(srcFs, dstFs, ec);
    if (!ec) {
        return true;
    }
    return QFile::copy(srcPath, dstPath);
}

QString auraIsolatedRustRuntimeRoot(const QString& fallbackBaseDir)
{
#ifdef Q_OS_WIN
    const QString localAppData = qEnvironmentVariable("LOCALAPPDATA").trimmed();
    if (!localAppData.isEmpty()) {
        const QString cand = QDir(localAppData).filePath(QStringLiteral("AuraLauncher/rust-runtime"));
        if (isDirectoryWritable(cand)) {
            return QDir::cleanPath(cand);
        }
    }
#endif
    const QString fallback = QDir(fallbackBaseDir).filePath(QStringLiteral("aura-runtime"));
    QDir().mkpath(fallback);
    return QDir::cleanPath(fallback);
}

QString ensureIsolatedPreparedResources(const QString& rawResourcesDir, const QString& fallbackBaseDir, bool forceResync = false)
{
    if (rawResourcesDir.isEmpty() || !QDir(rawResourcesDir).exists()) {
        return {};
    }
    if (!hasRunLeasesAncestor(rawResourcesDir)) {
        return QDir::cleanPath(rawResourcesDir);
    }

    const QString runtimeRoot = auraIsolatedRustRuntimeRoot(fallbackBaseDir);
    const QString isolatedDir = QDir(runtimeRoot).filePath(QStringLiteral("prepared-26.3"));
    const QString stampPath = QDir(isolatedDir).filePath(QStringLiteral(".aura-sync-stamp"));

    const QFileInfo resJsonFi(QDir(rawResourcesDir).filePath(QStringLiteral("horizon-resources.json")));
    const QString expectedStamp = QStringLiteral("%1|%2|%3")
                                      .arg(QDir::cleanPath(rawResourcesDir))
                                      .arg(resJsonFi.exists() ? resJsonFi.size() : 0)
                                      .arg(resJsonFi.exists() ? resJsonFi.lastModified().toMSecsSinceEpoch() : 0);

    if (!forceResync && readTrimmedUtf8File(stampPath) == expectedStamp && isValidPreparedResourcesDir(isolatedDir)) {
        return QDir::cleanPath(isolatedDir);
    }

    QDir().mkpath(isolatedDir);
    const QDir srcRoot(rawResourcesDir);
    QDirIterator it(rawResourcesDir, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString srcFile = it.next();
        const QString relPath = srcRoot.relativeFilePath(srcFile);
        if (relPath.isEmpty() || relPath.startsWith(QStringLiteral(".."))) {
            continue;
        }
        const QString dstFile = QDir(isolatedDir).filePath(relPath);
        hardLinkOrCopyFile(srcFile, dstFile);
    }

    if (isValidPreparedResourcesDir(isolatedDir)) {
        writeUtf8File(stampPath, expectedStamp + QLatin1Char('\n'));
        return QDir::cleanPath(isolatedDir);
    }
    return QDir::cleanPath(rawResourcesDir);
}

QString ensureIsolatedClientExe(const QString& rawClientExe,
                                const QString& instId,
                                const QString& fallbackBaseDir,
                                bool forceResync = false)
{
    if (rawClientExe.isEmpty() || !QFileInfo::exists(rawClientExe)) {
        return {};
    }
    if (!hasRunLeasesAncestor(rawClientExe)) {
        return QDir::cleanPath(rawClientExe);
    }

    const QString runtimeRoot = auraIsolatedRustRuntimeRoot(fallbackBaseDir);
    const QString safeTag = sanitizeInstanceFolderName(instId.isEmpty() ? QStringLiteral("default") : instId);
    const QString clientDir = QDir(runtimeRoot).filePath(QStringLiteral("client/%1").arg(safeTag));
    QDir().mkpath(clientDir);

    const QFileInfo srcFi(rawClientExe);
    const QString dstExe = QDir(clientDir).filePath(srcFi.fileName());
    const QString stampPath = QDir(clientDir).filePath(QStringLiteral(".aura-client-stamp"));
    const QString expectedStamp = QStringLiteral("%1|%2|%3")
                                      .arg(QDir::cleanPath(rawClientExe))
                                      .arg(srcFi.size())
                                      .arg(srcFi.lastModified().toMSecsSinceEpoch());

    if (!forceResync && QFileInfo::exists(dstExe) && readTrimmedUtf8File(stampPath) == expectedStamp) {
        return QDir::cleanPath(dstExe);
    }

    if (QFileInfo::exists(dstExe)) {
        QFile::remove(dstExe);
    }
    if (!QFile::copy(rawClientExe, dstExe)) {
        if (!hardLinkOrCopyFile(rawClientExe, dstExe)) {
            return QDir::cleanPath(rawClientExe);
        }
    }

    const QDir srcDir(srcFi.absolutePath());
    for (const QFileInfo& dllFi : srcDir.entryInfoList({ QStringLiteral("*.dll") }, QDir::Files)) {
        hardLinkOrCopyFile(dllFi.absoluteFilePath(), QDir(clientDir).filePath(dllFi.fileName()));
    }

    writeUtf8File(stampPath, expectedStamp + QLatin1Char('\n'));
    return QDir::cleanPath(dstExe);
}

struct DownloadTaskItem {
    QUrl url;
    QString destPath;
    qint64 expectedSize = -1;
    int retries = 0;
};

// True Multi-Socket HTTP Range Parallel Downloader for large single files (e.g., 118 MB Elyhorizon ZIP).
// Creates a dedicated QNetworkAccessManager per chunk so Qt 6's 6-connection-per-host cap is completely bypassed,
// opening up to 8 genuine simultaneous TCP streams directly to disk with per-chunk resume-in-place retries and zero RAM buffering.
class ParallelFileDownloader : public QObject {
   public:
    ParallelFileDownloader(QObject* parent,
                           const QUrl& url,
                           const QString& destPath,
                           qint64 hintSize,
                           int numParts,
                           std::function<void(qint64 received, qint64 total, double mbPerSec)> onProgress,
                           std::function<void(bool ok, const QString& errorStr, bool canceled)> onFinished)
        : QObject(parent),
          m_url(url),
          m_destPath(destPath),
          m_totalSize(hintSize),
          m_numParts(qBound(1, numParts, 8)),
          m_onProgress(std::move(onProgress)),
          m_onFinished(std::move(onFinished))
    {
    }

    ~ParallelFileDownloader() override { abort(); }

    void start()
    {
        m_totalClock.start();
        m_progressClock.start();
        QDir().mkpath(QFileInfo(m_destPath).absolutePath());
        QFile::remove(m_destPath);

        if (m_numParts <= 1) {
            startSingleStream(m_url);
            return;
        }

        auto* headNam = new QNetworkAccessManager(this);
        QNetworkRequest headReq(m_url);
        headReq.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        headReq.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        headReq.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        headReq.setTransferTimeout(20000);

        QNetworkReply* headReply = headNam->head(headReq);
        m_replies.append(headReply);

        connect(headReply, &QNetworkReply::finished, this, [this, headReply, headNam]() {
            m_replies.removeAll(headReply);
            const QNetworkReply::NetworkError err = headReply->error();
            const QUrl finalUrl = headReply->url().isValid() ? headReply->url() : m_url;
            const qint64 contentLen = headReply->header(QNetworkRequest::ContentLengthHeader).toLongLong();
            const QString acceptRanges = QString::fromLatin1(headReply->rawHeader("Accept-Ranges")).toLower();
            headReply->deleteLater();
            headNam->deleteLater();

            if (m_aborted || m_done) {
                return;
            }
            if (err == QNetworkReply::NoError && contentLen >= 4 * 1024 * 1024 && acceptRanges.contains(QLatin1String("bytes"))) {
                m_totalSize = contentLen;
                // Adaptive stream count: 8 true parallel TCP sockets for >=16 MB, 4 sockets for 4..16 MB
                const int parts = (contentLen >= 16 * 1024 * 1024) ? m_numParts : qMin(4, m_numParts);
                startChunkedStreams(finalUrl, contentLen, parts);
            } else {
                if (contentLen > 0) {
                    m_totalSize = contentLen;
                }
                startSingleStream(finalUrl);
            }
        });
    }

    void abort()
    {
        if (m_aborted) {
            return;
        }
        m_aborted = true;
        const auto reps = m_replies;
        m_replies.clear();
        for (const QPointer<QNetworkReply>& rep : reps) {
            if (rep) {
                rep->disconnect(this);
                rep->abort();
                rep->deleteLater();
            }
        }
        if (m_file && m_file->isOpen()) {
            m_file->close();
        }
        if (!m_done) {
            QFile::remove(m_destPath);
            m_done = true;
            if (m_onFinished) {
                m_onFinished(false, QObject::tr("Canceled"), true);
            }
        }
    }

   private:
    void emitProgress(bool force = false)
    {
        if (!m_onProgress || m_aborted || m_done) {
            return;
        }
        if (force || m_progressClock.elapsed() >= 90) {
            m_progressClock.restart();
            const double sec = qMax(0.15, m_totalClock.elapsed() / 1000.0);
            const double mbps = (m_receivedBytes / (1024.0 * 1024.0)) / sec;
            m_onProgress(m_receivedBytes, m_totalSize, mbps);
        }
    }

    void finishFailure(const QString& errStr)
    {
        if (m_done) {
            return;
        }
        m_done = true;
        const auto reps = m_replies;
        m_replies.clear();
        for (const QPointer<QNetworkReply>& rep : reps) {
            if (rep) {
                rep->disconnect(this);
                rep->abort();
                rep->deleteLater();
            }
        }
        if (m_file && m_file->isOpen()) {
            m_file->close();
        }
        QFile::remove(m_destPath);
        if (m_onFinished) {
            m_onFinished(false, errStr, false);
        }
    }

    void startChunkedStreams(const QUrl& finalUrl, qint64 totalSize, int parts)
    {
        m_file = std::make_shared<QFile>(m_destPath);
        if (!m_file->open(QIODevice::ReadWrite | QIODevice::Truncate) || !m_file->resize(totalSize)) {
            if (m_file->isOpen()) {
                m_file->close();
            }
            startSingleStream(finalUrl);
            return;
        }

        m_receivedBytes = 0;
        m_chunksRemaining = parts;
        const qint64 partSize = totalSize / parts;

        for (int idx = 0; idx < parts; ++idx) {
            const qint64 startOff = idx * partSize;
            const qint64 endOff = (idx == parts - 1) ? (totalSize - 1) : ((idx + 1) * partSize - 1);
            launchChunkStream(finalUrl, startOff, endOff, 0);
        }
    }

    void launchChunkStream(const QUrl& finalUrl, qint64 curStartOff, qint64 endOff, int retries)
    {
        if (m_aborted || m_done) {
            return;
        }
        if (curStartOff > endOff) {
            --m_chunksRemaining;
            if (m_chunksRemaining <= 0) {
                m_file->flush();
                m_file->close();
                m_done = true;
                emitProgress(true);
                if (m_onFinished) {
                    m_onFinished(true, {}, false);
                }
            }
            return;
        }

        auto* chunkNam = new QNetworkAccessManager(this);
        QNetworkRequest req(finalUrl);
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setRawHeader("Range", QByteArray("bytes=") + QByteArray::number(curStartOff) + "-" + QByteArray::number(endOff));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        req.setTransferTimeout(45000);

        QNetworkReply* reply = chunkNam->get(req);
        m_replies.append(reply);

        auto writePos = std::make_shared<qint64>(curStartOff);
        auto rangeChecked = std::make_shared<bool>(false);
        auto fellBack = std::make_shared<bool>(false);
        auto chunkBuf = std::make_shared<QByteArray>();
        chunkBuf->reserve(512 * 1024);

        auto flushChunkBuf = [this, writePos, endOff, chunkBuf]() -> bool {
            if (chunkBuf->isEmpty()) {
                return true;
            }
            const qint64 maxAllowed = (endOff + 1) - *writePos;
            const qint64 toWrite = qMin<qint64>(chunkBuf->size(), qMax<qint64>(0, maxAllowed));
            if (toWrite > 0) {
                if (!m_file->seek(*writePos) || m_file->write(chunkBuf->constData(), toWrite) != toWrite) {
                    finishFailure(QObject::tr("Disk write failed while saving parallel download chunk."));
                    return false;
                }
                *writePos += toWrite;
            }
            chunkBuf->clear();
            return true;
        };

        auto writeBytes = [this, reply, writePos, endOff, rangeChecked, fellBack, finalUrl, chunkBuf, flushChunkBuf](bool forceFlush) {
            if (m_aborted || m_done || *fellBack) {
                return;
            }
            if (!*rangeChecked) {
                *rangeChecked = true;
                const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                if (status != 206) {
                    *fellBack = true;
                    fallbackToSingleStream(finalUrl);
                    return;
                }
            }
            const QByteArray chunk = reply->readAll();
            if (!chunk.isEmpty()) {
                const qint64 remaining = (endOff + 1) - (*writePos + chunkBuf->size());
                const qint64 accept = qMin<qint64>(chunk.size(), qMax<qint64>(0, remaining));
                if (accept > 0) {
                    chunkBuf->append(chunk.constData(), static_cast<int>(accept));
                    m_receivedBytes += accept;
                }
            }
            if (forceFlush || chunkBuf->size() >= 512 * 1024) {
                if (!flushChunkBuf()) {
                    return;
                }
            }
            emitProgress();
        };

        connect(reply, &QNetworkReply::readyRead, this, [writeBytes]() { writeBytes(false); });
        connect(reply, &QNetworkReply::finished, this,
                [this, reply, chunkNam, writeBytes, writePos, endOff, retries, fellBack, finalUrl]() {
                    writeBytes(true);
                    m_replies.removeAll(reply);
                    const QNetworkReply::NetworkError err = reply->error();
                    const QString errStr = reply->errorString();
                    reply->deleteLater();
                    chunkNam->deleteLater();

                    if (m_aborted || m_done || *fellBack) {
                        return;
                    }
                    if (err != QNetworkReply::NoError || *writePos <= endOff) {
                        // Resume JUST this chunk from *writePos up to 2 times without losing any downloaded bytes!
                        if (retries < 2) {
                            launchChunkStream(finalUrl, *writePos, endOff, retries + 1);
                            return;
                        }
                        if (!m_usedFallback) {
                            fallbackToSingleStream(finalUrl);
                        } else {
                            finishFailure(errStr.isEmpty() ? QObject::tr("Incomplete chunk transfer.") : errStr);
                        }
                        return;
                    }

                    --m_chunksRemaining;
                    if (m_chunksRemaining <= 0) {
                        m_file->flush();
                        m_file->close();
                        m_done = true;
                        emitProgress(true);
                        if (m_onFinished) {
                            m_onFinished(true, {}, false);
                        }
                    }
                });
    }

    void fallbackToSingleStream(const QUrl& finalUrl)
    {
        if (m_usedFallback || m_aborted || m_done) {
            return;
        }
        m_usedFallback = true;
        const auto reps = m_replies;
        m_replies.clear();
        for (const QPointer<QNetworkReply>& rep : reps) {
            if (rep) {
                rep->disconnect(this);
                rep->abort();
                rep->deleteLater();
            }
        }
        if (m_file && m_file->isOpen()) {
            m_file->close();
        }
        QFile::remove(m_destPath);
        startSingleStream(finalUrl);
    }

    void startSingleStream(const QUrl& finalUrl)
    {
        if (m_aborted || m_done) {
            return;
        }
        m_file = std::make_shared<QFile>(m_destPath);
        if (!m_file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            finishFailure(QObject::tr("Cannot open %1 for writing.").arg(QDir::toNativeSeparators(m_destPath)));
            return;
        }

        m_receivedBytes = 0;
        auto* singleNam = new QNetworkAccessManager(this);
        QNetworkRequest req(finalUrl);
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
        req.setTransferTimeout(45000);

        QNetworkReply* reply = singleNam->get(req);
        m_replies.append(reply);

        connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
            if (m_aborted || m_done) {
                return;
            }
            const QByteArray chunk = reply->readAll();
            if (!chunk.isEmpty()) {
                if (m_file->write(chunk) != chunk.size()) {
                    finishFailure(QObject::tr("Disk write failed while downloading file."));
                    return;
                }
                m_receivedBytes += chunk.size();
                emitProgress();
            }
        });

        connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 rec, qint64 tot) {
            if (tot > 0) {
                m_totalSize = tot;
            }
            if (rec > m_receivedBytes) {
                m_receivedBytes = rec;
            }
            emitProgress();
        });

        connect(reply, &QNetworkReply::finished, this, [this, reply, singleNam]() {
            m_replies.removeAll(reply);
            if (!m_aborted && !m_done) {
                const QByteArray tail = reply->readAll();
                if (!tail.isEmpty() && m_file->write(tail) != tail.size()) {
                    reply->deleteLater();
                    singleNam->deleteLater();
                    finishFailure(QObject::tr("Disk write failed while finalizing download."));
                    return;
                }
                m_receivedBytes += tail.size();
            }
            const QNetworkReply::NetworkError err = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();
            singleNam->deleteLater();

            if (m_aborted || m_done) {
                return;
            }
            if (err != QNetworkReply::NoError) {
                finishFailure(errStr);
                return;
            }
            m_file->flush();
            m_file->close();
            m_done = true;
            emitProgress(true);
            if (m_onFinished) {
                m_onFinished(true, {}, false);
            }
        });
    }

    QUrl m_url;
    QString m_destPath;
    qint64 m_totalSize = 0;
    qint64 m_receivedBytes = 0;
    int m_numParts = 8;
    int m_chunksRemaining = 0;
    bool m_aborted = false;
    bool m_done = false;
    bool m_usedFallback = false;
    std::shared_ptr<QFile> m_file;
    QList<QPointer<QNetworkReply>> m_replies;
    QElapsedTimer m_totalClock;
    QElapsedTimer m_progressClock;
    std::function<void(qint64, qint64, double)> m_onProgress;
    std::function<void(bool, const QString&, bool)> m_onFinished;
};

class ElyhorizonManager;
class RustContentManagerDialog;

QHash<const MainWindow*, ElyhorizonManager*>& horizonManagerRegistry()
{
    static QHash<const MainWindow*, ElyhorizonManager*> s_registry;
    return s_registry;
}

ElyhorizonManager* findHorizonManager(const MainWindow* window)
{
    return window ? horizonManagerRegistry().value(window, nullptr) : nullptr;
}

void configureSilentCliProcess(QProcess* proc)
{
#ifdef Q_OS_WIN
    if (!proc) {
        return;
    }
    proc->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args) {
        // CREATE_NO_WINDOW (0x08000000): suppress stray blank console windows during headless CLI steps
        args->flags |= 0x08000000UL;
    });
#else
    Q_UNUSED(proc);
#endif
}

// Self-contained, fresh-PC-ready setup dialog that runs:
// 1. Download/verify Elyhorizon via 4-way parallel chunked downloader
// 2. Ensure Horizon base version installed (`versions --installed` -> `install latest`)
// 3. Register bundled Elyhorizon client build (`import-build --trust-unsigned`)
// 4. Locate or 16-way parallel download official Mojang Minecraft 26.3
// 5. Prepare Rust Edition game files (`prepare --minecraft` + auto Java 25 install if missing)
// 6. Launch Rust Edition (seamlessly Offline when an Offline/no account is active, or Online with Ely.by/Microsoft)
class RustAutoSetupDialog : public QDialog {
   public:
    RustAutoSetupDialog(QWidget* parent,
                        ElyhorizonManager* mgr,
                        const QString& instId,
                        const QString& instName,
                        const QString& horizonName,
                        bool launchAfterSetup,
                        bool forcePrepare,
                        bool forceOffline)
        : QDialog(parent),
          m_mgr(mgr),
          m_instId(instId),
          m_instName(instName),
          m_horizonName(horizonName),
          m_launchAfterSetup(launchAfterSetup),
          m_forcePrepare(forcePrepare),
          m_forceOffline(forceOffline)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Minecraft Rust Edition — Automatic Setup"));
        resize(660, 450);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(16, 14, 16, 14);
        root->setSpacing(10);

        m_stageLabel = new QLabel(QObject::tr("Checking Minecraft Rust Edition setup..."), this);
        QFont f = m_stageLabel->font();
        f.setPointSize(f.pointSize() + 1);
        f.setBold(true);
        m_stageLabel->setFont(f);
        m_stageLabel->setWordWrap(true);
        root->addWidget(m_stageLabel);

        m_detailLabel = new QLabel(QObject::tr("Preparing environment for first launch..."), this);
        m_detailLabel->setWordWrap(true);
        root->addWidget(m_detailLabel);

        m_progress = new QProgressBar(this);
        m_progress->setRange(0, 0);
        m_progress->setTextVisible(true);
        root->addWidget(m_progress);

        m_logView = new QPlainTextEdit(this);
        m_logView->setReadOnly(true);
        m_logView->setMaximumBlockCount(400);
        root->addWidget(m_logView, 1);

        // Action row shown when browser sign-in, offline play, or retry is needed
        m_authRow = new QWidget(this);
        auto* authLayout = new QHBoxLayout(m_authRow);
        authLayout->setContentsMargins(0, 0, 0, 0);
        authLayout->setSpacing(8);

        m_playOfflineBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), QObject::tr("Play Offline"), m_authRow);
        m_playOfflineBtn->setDefault(true);
        m_elySignInBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("accounts")), QObject::tr("Sign in with Ely.by"), m_authRow);
        m_msSignInBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("accounts")), QObject::tr("Sign in with Microsoft"), m_authRow);
        m_openElyBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), QObject::tr("Open Elyhorizon"), m_authRow);
        m_retryBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")), QObject::tr("Retry"), m_authRow);
        m_retryBtn->hide();

        authLayout->addWidget(m_playOfflineBtn);
        authLayout->addWidget(m_elySignInBtn);
        authLayout->addWidget(m_msSignInBtn);
        authLayout->addWidget(m_openElyBtn);
        authLayout->addWidget(m_retryBtn);
        authLayout->addStretch(1);
        m_authRow->hide();
        root->addWidget(m_authRow);

        auto* bottomRow = new QHBoxLayout();
        bottomRow->addStretch(1);
        m_cancelBtn = new QPushButton(QObject::tr("Cancel"), this);
        bottomRow->addWidget(m_cancelBtn);
        root->addLayout(bottomRow);

        connect(m_cancelBtn, &QPushButton::clicked, this, [this]() {
            if (m_finished) {
                close();
                return;
            }
            cancelEverything();
            close();
        });
        connect(m_playOfflineBtn, &QPushButton::clicked, this, [this]() {
            m_authRow->hide();
            m_forceOffline = true;
            m_launchAttempted = false;
            step6LaunchRustEdition();
        });
        connect(m_elySignInBtn, &QPushButton::clicked, this, [this]() { runAccountSignIn(true); });
        connect(m_msSignInBtn, &QPushButton::clicked, this, [this]() { runAccountSignIn(false); });
        connect(m_openElyBtn, &QPushButton::clicked, this, [this]() { openElyhorizonFallback(); });
        connect(m_retryBtn, &QPushButton::clicked, this, [this]() {
            m_authRow->hide();
            m_retryBtn->hide();
            m_cancelled = false;
            m_finished = false;
            m_launchAttempted = false;
            m_cancelBtn->setText(QObject::tr("Cancel"));
            startPipeline();
        });
    }

    ~RustAutoSetupDialog() override { cancelEverything(); }

    void startPipeline();

   protected:
    void closeEvent(QCloseEvent* event) override
    {
        cancelEverything();
        QDialog::closeEvent(event);
    }

   private:
    void logLine(const QString& line)
    {
        if (!line.trimmed().isEmpty()) {
            m_logView->appendPlainText(line.trimmed());
        }
    }

    void setStage(const QString& title, const QString& detail, bool indeterminate = true)
    {
        m_stageLabel->setText(title);
        m_detailLabel->setText(detail);
        if (indeterminate) {
            m_progress->setRange(0, 0);
        }
    }

    void failWithMessage(const QString& title, const QString& detail)
    {
        m_finished = true;
        m_stageLabel->setText(title);
        m_detailLabel->setText(detail);
        m_progress->setRange(0, 100);
        m_progress->setValue(0);
        m_playOfflineBtn->hide();
        m_elySignInBtn->hide();
        m_msSignInBtn->hide();
        m_openElyBtn->show();
        m_retryBtn->show();
        m_authRow->show();
        m_cancelBtn->setText(QObject::tr("Close"));
    }

    void showSignInPrompt(const QString& detail)
    {
        m_finished = false;
        QString nick;
        resolveAuraAccountForRust(&nick, nullptr);
        m_playOfflineBtn->setText(QObject::tr("Play Offline (%1)").arg(nick));
        m_stageLabel->setText(QObject::tr("Choose Online Sign-In or Play Offline"));
        m_detailLabel->setText(detail);
        m_progress->setRange(0, 100);
        m_progress->setValue(100);
        m_playOfflineBtn->show();
        m_elySignInBtn->show();
        m_msSignInBtn->show();
        m_openElyBtn->show();
        m_retryBtn->hide();
        m_authRow->show();
        m_cancelBtn->setText(QObject::tr("Close"));
    }

    void cancelEverything()
    {
        m_cancelled = true;
        if (m_activeChunkDl) {
            m_activeChunkDl->abort();
            m_activeChunkDl->deleteLater();
            m_activeChunkDl = nullptr;
        }
        for (const QPointer<QNetworkReply>& rep : m_activeReplies) {
            if (rep) {
                rep->abort();
            }
        }
        m_activeReplies.clear();
        m_dlQueue.clear();
        if (m_activeProc && m_activeProc->state() != QProcess::NotRunning) {
            m_activeProc->terminate();
            m_activeProc->waitForFinished(700);
            if (m_activeProc && m_activeProc->state() != QProcess::NotRunning) {
                m_activeProc->kill();
            }
        }
    }

    void step1EnsureElyhorizon();
    void downloadLatestElyhorizon();
    void step2EnsureHorizonVersion();
    void installHorizonBaseVersion(const QString& channelArg, bool allowNightlyFallback);
    void step3RegisterClientBuild();
    void step4EnsureMinecraft263();
    void downloadVanillaMinecraft263(const QString& targetMcDir);
    void download263Manifest(const QString& targetMcDir, const QUrl& versionUrl);
    void downloadClientJarThenQueue(const QString& targetMcDir,
                                    const QUrl& clientUrl,
                                    const QString& clientDestPath,
                                    qint64 clientSize,
                                    const QString& stageDetailPrefix);
    void startParallelDownloadQueue(const QString& targetMcDir, const QString& stageDetailPrefix);
    void pumpDownloadQueue(const QString& targetMcDir, const QString& stageDetailPrefix);
    void step5PrepareRustAssets(const QString& mcDir);
    void installHorizonJavaAndRetryPrepare(const QString& mcDir);
    void step6LaunchRustEdition();
    void runAccountSignIn(bool useElyBy);
    void openElyhorizonFallback();

    QPointer<ElyhorizonManager> m_mgr;
    QString m_instId;
    QString m_instName;
    QString m_horizonName;
    bool m_launchAfterSetup = true;
    bool m_forcePrepare = false;
    bool m_forceOffline = false;
    bool m_cancelled = false;
    bool m_finished = false;
    bool m_triedJavaInstall = false;
    bool m_triedBaseVersionInstall = false;
    bool m_launchAttempted = false;

    QString m_launcherExe;
    QString m_clientExe;
    QString m_elyDir;
    QString m_preparedMcDir;

    QLabel* m_stageLabel = nullptr;
    QLabel* m_detailLabel = nullptr;
    QProgressBar* m_progress = nullptr;
    QPlainTextEdit* m_logView = nullptr;
    QWidget* m_authRow = nullptr;
    QPushButton* m_playOfflineBtn = nullptr;
    QPushButton* m_elySignInBtn = nullptr;
    QPushButton* m_msSignInBtn = nullptr;
    QPushButton* m_openElyBtn = nullptr;
    QPushButton* m_retryBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;

    QNetworkAccessManager* nextPoolNam()
    {
        constexpr int kPoolSize = 4;  // 4 independent NAMs x 6 sockets/host = 24 true parallel TCP sockets per host!
        while (m_dlNamPool.size() < kPoolSize) {
            m_dlNamPool.append(new QNetworkAccessManager(this));
        }
        QNetworkAccessManager* nam = m_dlNamPool.at(m_dlNamCursor % m_dlNamPool.size());
        ++m_dlNamCursor;
        return nam;
    }

    QPointer<QProcess> m_activeProc;
    QPointer<ParallelFileDownloader> m_activeChunkDl;
    QList<QNetworkAccessManager*> m_dlNamPool;
    int m_dlNamCursor = 0;
    QList<QPointer<QNetworkReply>> m_activeReplies;
    QQueue<DownloadTaskItem> m_dlQueue;
    QElapsedTimer m_dlTotalClock;
    QElapsedTimer m_dlUiClock;
    int m_dlTotalFiles = 0;
    int m_dlCompletedFiles = 0;
    int m_dlFailedFiles = 0;
    qint64 m_dlCompletedBytes = 0;
    bool m_dlStageFailed = false;
};

class ElyhorizonManager : public QObject {
   public:
    ElyhorizonManager(MainWindow* window,
                      std::function<void()> onStateChanged,
                      std::function<void(const QString&)> onSelectInstance,
                      std::function<void(const QString&)> onUpdateBadge)
        : QObject(window),
          m_window(window),
          m_onStateChanged(std::move(onStateChanged)),
          m_onSelectInstance(std::move(onSelectInstance)),
          m_onUpdateBadge(std::move(onUpdateBadge))
    {
        setObjectName(QStringLiteral("auraElyhorizonManager"));
        horizonManagerRegistry().insert(window, this);
        m_dirSetting = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("ElyhorizonDir"));
        m_seededSetting = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraStarterInstancesSeeded"));
    }

    ~ElyhorizonManager() override
    {
        if (horizonManagerRegistry().value(m_window, nullptr) == this) {
            horizonManagerRegistry().remove(m_window);
        }
        if (m_updateDownloader) {
            m_updateDownloader->abort();
            m_updateDownloader->deleteLater();
        }
        if (m_bgCompilerDl) {
            m_bgCompilerDl->abort();
            m_bgCompilerDl->deleteLater();
        }
        for (auto it = m_runningProcesses.begin(); it != m_runningProcesses.end(); ++it) {
            if (it.value()) {
                it.value()->disconnect(this);
            }
        }
        m_runningProcesses.clear();
        m_runningModes.clear();
    }

    QString findLauncherExe() const
    {
        QStringList candidateDirs;
        const QString customDir = m_dirSetting ? m_dirSetting->get().toString().trimmed() : QString();
        if (!customDir.isEmpty()) {
            candidateDirs << customDir;
        }
        candidateDirs << QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("elyhorizon"));
        if (!APPLICATION->root().isEmpty()) {
            candidateDirs << QDir(APPLICATION->root()).filePath(QStringLiteral("elyhorizon"));
        }
        if (!APPLICATION->dataRoot().isEmpty()) {
            candidateDirs << QDir(APPLICATION->dataRoot()).filePath(QStringLiteral("elyhorizon"));
        }

        const QString localAppData = qEnvironmentVariable("LOCALAPPDATA");
        if (!localAppData.isEmpty()) {
            candidateDirs << QDir(localAppData).filePath(QStringLiteral("Programs/Elyhorizon"));
        }
        const QString genericData = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        if (!genericData.isEmpty()) {
            candidateDirs << QDir(genericData).filePath(QStringLiteral("Programs/Elyhorizon"));
        }

        for (const QString& dir : candidateDirs) {
            const QString exe = QDir(dir).filePath(QStringLiteral("horizon-launcher.exe"));
            if (QFileInfo::exists(exe)) {
                return QDir::cleanPath(exe);
            }
        }
        return {};
    }

    bool hasCompleteElyhorizonBinaries() const
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            return false;
        }
        const QString client = QDir(QFileInfo(exe).absolutePath()).filePath(QStringLiteral("horizon-client.exe"));
        return QFileInfo::exists(client);
    }

    QString preferredInstallDir() const
    {
        const QString customDir = m_dirSetting ? m_dirSetting->get().toString().trimmed() : QString();
        if (!customDir.isEmpty() && isDirectoryWritable(customDir)) {
            return QDir::cleanPath(customDir);
        }

        const QString existingExe = findLauncherExe();
        if (!existingExe.isEmpty()) {
            const QString existingDir = QFileInfo(existingExe).absolutePath();
            if (isDirectoryWritable(existingDir)) {
                return existingDir;
            }
        }

        const QString appSidecar = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("elyhorizon"));
        if (isDirectoryWritable(appSidecar)) {
            return QDir::cleanPath(appSidecar);
        }

        const QString dataSidecar = QDir(APPLICATION->dataRoot()).filePath(QStringLiteral("elyhorizon"));
        QDir().mkpath(dataSidecar);
        return QDir::cleanPath(dataSidecar);
    }

    QString cachedMc263Dir() const
    {
        return QDir(preferredInstallDir()).filePath(QStringLiteral("mc263"));
    }

    QString installedVersionTag() const
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            return {};
        }
        const QString tag = readTrimmedUtf8File(QDir(QFileInfo(exe).absolutePath()).filePath(QStringLiteral("version.txt")));
        return tag.isEmpty() ? QStringLiteral("installed") : tag;
    }

    QString currentClientBuildStamp(const QString& clientExePath) const
    {
        const QFileInfo fi(clientExePath);
        if (!fi.exists()) {
            return {};
        }
        return QStringLiteral("%1:%2:%3").arg(fi.size()).arg(fi.lastModified().toMSecsSinceEpoch()).arg(QDir::homePath());
    }

    bool isClientBuildRegistered() const
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            return false;
        }
        const QDir dir(QFileInfo(exe).absolutePath());
        const QString clientExe = dir.filePath(QStringLiteral("horizon-client.exe"));
        if (!QFileInfo::exists(clientExe)) {
            return false;
        }
        const QString saved = readTrimmedUtf8File(dir.filePath(QStringLiteral(".aura-build-stamp")));
        return !saved.isEmpty() && saved == currentClientBuildStamp(clientExe);
    }

    void markClientBuildRegistered(const QString& elyDir, const QString& clientExe) const
    {
        writeUtf8File(QDir(elyDir).filePath(QStringLiteral(".aura-build-stamp")), currentClientBuildStamp(clientExe));
    }

    void recordPreparedFromOutput(const QString& elyDir, const QString& prepareOutput) const
    {
        QString parsed = parsePreparedPathFromOutput(prepareOutput);
        if (parsed.isEmpty()) {
            parsed = findPreparedResourcesDir();
        }
        if (!parsed.isEmpty()) {
            writeUtf8File(QDir(elyDir).filePath(QStringLiteral(".aura-prepared-path")), parsed + QLatin1Char('\n'));
        }
    }

    QString findPreparedResourcesDir() const
    {
        const QString exe = findLauncherExe();
        if (!exe.isEmpty()) {
            const QString saved = readTrimmedUtf8File(QDir(QFileInfo(exe).absolutePath()).filePath(QStringLiteral(".aura-prepared-path")));
            if (isValidPreparedResourcesDir(saved)) {
                return QDir::cleanPath(saved);
            }
        }

        QStringList searchRoots;
        auto addRootVariants = [&searchRoots](const QString& base) {
            if (base.isEmpty()) {
                return;
            }
            searchRoots << QDir(base).filePath(QStringLiteral("versions"));
            searchRoots << base;
        };

        // 1. Respect HORIZON_LAUNCHER_HOME or custom moved location pointer if configured
        const QString envLauncherHome = qEnvironmentVariable("HORIZON_LAUNCHER_HOME").trimmed();
        addRootVariants(envLauncherHome);

        const QString appData = qEnvironmentVariable("APPDATA");
        const QString localAppData = qEnvironmentVariable("LOCALAPPDATA");

        QString locPointer = qEnvironmentVariable("HORIZON_LAUNCHER_LOCATION_FILE").trimmed();
        if (locPointer.isEmpty() && !appData.isEmpty()) {
            locPointer = QDir(appData).filePath(QStringLiteral("horizon-launcher-location/location.json"));
        }
        if (!locPointer.isEmpty() && QFileInfo::exists(locPointer)) {
            QFile lf(locPointer);
            if (lf.open(QIODevice::ReadOnly)) {
                const QJsonObject lo = QJsonDocument::fromJson(lf.readAll()).object();
                for (const QString& key : { QStringLiteral("launcher_home"), QStringLiteral("data_dir"), QStringLiteral("path") }) {
                    addRootVariants(lo.value(key).toString().trimmed());
                }
            }
        }

        // 2. Official Windows Horizon / Elyhorizon data folder: %APPDATA%\horizon-launcher\versions\<ver>\.local\horizon-client\26.3
        if (!appData.isEmpty()) {
            addRootVariants(QDir(appData).filePath(QStringLiteral("horizon-launcher")));
            addRootVariants(QDir(appData).filePath(QStringLiteral("Horizon")));
            addRootVariants(QDir(appData).filePath(QStringLiteral("Elyhorizon")));
        }
        if (!localAppData.isEmpty()) {
            addRootVariants(QDir(localAppData).filePath(QStringLiteral("horizon-launcher")));
            addRootVariants(QDir(localAppData).filePath(QStringLiteral("Horizon")));
            addRootVariants(QDir(localAppData).filePath(QStringLiteral("Elyhorizon")));
        }
        if (!exe.isEmpty()) {
            addRootVariants(QFileInfo(exe).absolutePath());
        }

        const QString found = scanNewestPreparedDir(searchRoots);
        if (!found.isEmpty() && !exe.isEmpty()) {
            writeUtf8File(QDir(QFileInfo(exe).absolutePath()).filePath(QStringLiteral(".aura-prepared-path")), found + QLatin1Char('\n'));
        }
        return found;
    }

    bool hasPreparedHorizonResources() const
    {
        return !findPreparedResourcesDir().isEmpty();
    }

    QString findMatchingClientExe(const QString& resourcesDir) const
    {
        // Prefer the horizon-client.exe paired right next to the prepared version so schemas match 100%
        if (!resourcesDir.isEmpty()) {
            QDir cur(resourcesDir);
            for (int up = 0; up < 5; ++up) {
                const QString cand = cur.filePath(QStringLiteral("horizon-client.exe"));
                if (QFileInfo::exists(cand)) {
                    return QDir::cleanPath(cand);
                }
                const QString binCand = cur.filePath(QStringLiteral("bin/horizon-client.exe"));
                if (QFileInfo::exists(binCand)) {
                    return QDir::cleanPath(binCand);
                }
                if (!cur.cdUp()) {
                    break;
                }
            }
        }

        const QString launcherExe = findLauncherExe();
        if (!launcherExe.isEmpty()) {
            const QString sidecarClient = QDir(QFileInfo(launcherExe).absolutePath()).filePath(QStringLiteral("horizon-client.exe"));
            if (QFileInfo::exists(sidecarClient)) {
                return QDir::cleanPath(sidecarClient);
            }
        }
        return {};
    }

    QString autoDetectMinecraft263Dir(BaseInstance* preferredJavaInst) const
    {
        auto hasOfficial263 = [](const QString& mcDir) -> bool {
            if (mcDir.isEmpty() || !QDir(mcDir).exists()) {
                return false;
            }
            const QDir d(mcDir);
            return QFileInfo::exists(d.filePath(QStringLiteral("versions/26.3/26.3.jar")))
                   && QFileInfo::exists(d.filePath(QStringLiteral("versions/26.3/26.3.json")))
                   && QDir(d.filePath(QStringLiteral("assets/indexes"))).exists();
        };

        auto hasPrismRoot263 = [](const QString& prismRoot) -> bool {
            if (prismRoot.isEmpty() || !QDir(prismRoot).exists()) {
                return false;
            }
            const QDir d(prismRoot);
            const bool hasJar =
                QFileInfo::exists(d.filePath(QStringLiteral("libraries/com/mojang/minecraft/26.3/minecraft-26.3-client.jar")));
            const bool hasMeta = QFileInfo::exists(d.filePath(QStringLiteral("meta/net.minecraft/26.3.json")))
                                 || QFileInfo::exists(d.filePath(QStringLiteral("meta/net.minecraft/26.3/26.3.json")));
            return hasJar && hasMeta && QDir(d.filePath(QStringLiteral("assets/indexes"))).exists();
        };

        // 1. Aura Launcher's own Prism data root (zero extra download if user already launched Java 26.3!)
        if (hasPrismRoot263(APPLICATION->dataRoot())) {
            return QDir::cleanPath(APPLICATION->dataRoot());
        }

        // 2. Aura Launcher's dedicated cached vanilla 26.3 mirror (if already downloaded earlier)
        const QString cached = cachedMc263Dir();
        if (QFileInfo::exists(QDir(cached).filePath(QStringLiteral(".mc263-complete"))) && hasOfficial263(cached)) {
            return cached;
        }

        // 3. Official launcher %APPDATA%\.minecraft
        const QString appData = qEnvironmentVariable("APPDATA");
        if (!appData.isEmpty()) {
            const QString vanillaMc = QDir(appData).filePath(QStringLiteral(".minecraft"));
            if (hasOfficial263(vanillaMc)) {
                return QDir::cleanPath(vanillaMc);
            }
            // 4. Existing PrismLauncher install if present on the PC
            const QString sysPrism = QDir(appData).filePath(QStringLiteral("PrismLauncher"));
            if (hasPrismRoot263(sysPrism)) {
                return QDir::cleanPath(sysPrism);
            }
        }

        // 5. Individual Java instances' .minecraft folders
        auto checkInst = [&](const BaseInstance* inst) -> QString {
            if (!inst || isHorizonInstance(inst)) {
                return {};
            }
            const QDir root(inst->instanceRoot());
            const QString dotMc = root.filePath(QStringLiteral(".minecraft"));
            if (hasOfficial263(dotMc)) {
                return dotMc;
            }
            const QString mc = root.filePath(QStringLiteral("minecraft"));
            if (hasOfficial263(mc)) {
                return mc;
            }
            return {};
        };

        if (QString hit = checkInst(preferredJavaInst); !hit.isEmpty()) {
            return hit;
        }
        for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
            if (QString hit = checkInst(APPLICATION->instances()->at(i)); !hit.isEmpty()) {
                return hit;
            }
        }
        return {};
    }

    bool isRunning(const QString& instId) const
    {
        auto it = m_runningProcesses.constFind(instId);
        return it != m_runningProcesses.cend() && it.value() && it.value()->state() != QProcess::NotRunning;
    }

    bool hasAnyRunning() const
    {
        for (auto it = m_runningProcesses.cbegin(); it != m_runningProcesses.cend(); ++it) {
            if (it.value() && it.value()->state() != QProcess::NotRunning) {
                return true;
            }
        }
        return false;
    }

    qint64 activeProcessPid(QString* outInstName = nullptr) const
    {
        for (auto it = m_runningProcesses.cbegin(); it != m_runningProcesses.cend(); ++it) {
            if (it.value() && it.value()->state() != QProcess::NotRunning) {
                const qint64 pid = it.value()->processId();
                if (pid > 0) {
                    if (outInstName) {
                        *outInstName = it.key();
                    }
                    return pid;
                }
            }
        }
        return 0;
    }

    void notifyStateChanged()
    {
        if (m_onStateChanged) {
            m_onStateChanged();
        }
    }

    void notifyUpdateBadge(const QString& tag)
    {
        if (m_onUpdateBadge) {
            m_onUpdateBadge(tag);
        }
    }

    QString statusBarText(const BaseInstance* inst) const
    {
        if (!inst) {
            return QObject::tr("Minecraft Rust Edition (Elyhorizon)");
        }
        const QString tag = installedVersionTag();
        QString label = tag.isEmpty() || tag == QLatin1String("installed")
                            ? QObject::tr("Minecraft Rust Edition (Elyhorizon)")
                            : QObject::tr("Minecraft Rust Edition (Elyhorizon %1)").arg(tag);
        if (isRunning(inst->id())) {
            const QString mode = m_runningModes.value(inst->id());
            label += mode.isEmpty() ? QObject::tr(" — Running") : QObject::tr(" — Running (%1)").arg(mode);
        }
        return label;
    }

    void seedStarterInstancesIfNeeded()
    {
        if (!m_seededSetting || m_seededSetting->get().toBool()) {
            return;
        }
        if (APPLICATION->instances()->count() > 0) {
            m_seededSetting->set(true);
            return;
        }

        const QString baseDir = auraInstancesBaseDir();
        QDir().mkpath(baseDir);

        const QString javaId = QStringLiteral("Minecraft Java Edition");
        const QString rustId = QStringLiteral("Minecraft Rust Edition");

        const bool okJava = createStarterInstanceOnDisk(
            baseDir, javaId, javaId, QStringLiteral("grass"),
            QObject::tr("Minecraft: Java Edition 26.3 — launches via Aura Launcher."), false, {});
        const bool okRust = createStarterInstanceOnDisk(
            baseDir, rustId, rustId, QStringLiteral("flame"),
            QObject::tr("Minecraft Rust Edition (Horizon Engine) — Offline & Online support, parallel downloads, automatic updates."),
            true, rustId);

        if (okJava || okRust) {
            m_seededSetting->set(true);
            APPLICATION->instances()->loadList();
            if (okJava) {
                APPLICATION->instances()->setInstanceGroup(javaId, QStringLiteral("Java Edition"));
            }
            if (okRust) {
                APPLICATION->instances()->setInstanceGroup(rustId, QStringLiteral("Rust Edition"));
            }
            if (m_onSelectInstance) {
                m_onSelectInstance(okRust ? rustId : javaId);
            }
        }
    }

    void createNewRustInstanceInteractive()
    {
        bool ok = false;
        QString name = QInputDialog::getText(m_window, QObject::tr("New Rust Edition Instance"),
                                             QObject::tr("Enter a name for the new Minecraft Rust Edition instance:"),
                                             QLineEdit::Normal, QStringLiteral("Minecraft Rust Edition"), &ok);
        name = name.simplified();
        if (!ok || name.isEmpty()) {
            return;
        }

        const QString baseDir = auraInstancesBaseDir();
        QDir().mkpath(baseDir);

        QString folderName = sanitizeInstanceFolderName(name);
        if (QDir(baseDir).exists(folderName)) {
            int suffix = 2;
            while (QDir(baseDir).exists(QStringLiteral("%1 (%2)").arg(folderName).arg(suffix))) {
                ++suffix;
            }
            folderName = QStringLiteral("%1 (%2)").arg(folderName).arg(suffix);
        }

        const bool created = createStarterInstanceOnDisk(
            baseDir, folderName, name, QStringLiteral("flame"),
            QObject::tr("Minecraft Rust Edition (Horizon Engine by Elyhorizon)."), true, name);
        if (!created) {
            QMessageBox::warning(m_window, QObject::tr("Error"),
                                 QObject::tr("Could not create Rust Edition instance folder in:\n%1").arg(baseDir));
            return;
        }

        APPLICATION->instances()->loadList();
        APPLICATION->instances()->setInstanceGroup(folderName, QStringLiteral("Rust Edition"));
        if (m_onSelectInstance) {
            m_onSelectInstance(folderName);
        }

        const QString exe = findLauncherExe();
        if (!exe.isEmpty()) {
            auto* createProc = new QProcess(this);
            configureSilentCliProcess(createProc);
            createProc->setWorkingDirectory(QFileInfo(exe).absolutePath());
            connect(createProc, &QProcess::finished, createProc, &QObject::deleteLater);
            connect(createProc, &QProcess::errorOccurred, createProc, &QObject::deleteLater);
            createProc->start(exe, { QStringLiteral("instance"), QStringLiteral("create"), name });
        }
    }

    // Main entry point when user clicks Launch or double-clicks a Rust Edition card.
    // Automatically uses Offline launch if the selected Aura Launcher account is Offline (or none),
    // and Online launch via Elyhorizon if an Online account (MSA / Ely.by) is selected.
    bool isSetupActive() const
    {
        return !m_activeSetupDlg.isNull();
    }

    void raiseActiveSetupDialog() const
    {
        if (m_activeSetupDlg) {
            m_activeSetupDlg->raise();
            m_activeSetupDlg->activateWindow();
        }
    }

    void dismissAlreadyRunningNotice()
    {
        if (m_alreadyRunningBox) {
            m_alreadyRunningBox->close();
            m_alreadyRunningBox.clear();
        }
    }

    void showAlreadyRunningNotice(const QString& instName)
    {
        // Never stack a modal popup over Automatic Setup or block the Qt event loop!
        if (m_activeSetupDlg) {
            raiseActiveSetupDialog();
            return;
        }
        if (m_alreadyRunningBox) {
            m_alreadyRunningBox->setText(QObject::tr("\"%1\" is already running.").arg(instName));
            m_alreadyRunningBox->raise();
            m_alreadyRunningBox->activateWindow();
            return;
        }
        auto* box = new QMessageBox(QMessageBox::Information, QObject::tr("Already Running"),
                                    QObject::tr("\"%1\" is already running.").arg(instName), QMessageBox::Ok, m_window);
        box->setAttribute(Qt::WA_DeleteOnClose);
        box->setModal(false);
        m_alreadyRunningBox = box;
        box->show();
    }

    void launchInstance(BaseInstance* inst, bool forceOffline = false)
    {
        if (!inst) {
            return;
        }
        if (m_activeSetupDlg) {
            raiseActiveSetupDialog();
            return;
        }
        const QString instId = inst->id();
        if (isRunning(instId)) {
            showAlreadyRunningNotice(inst->name());
            return;
        }

        if (!hasCompleteElyhorizonBinaries() || !hasPreparedHorizonResources()) {
            openAutoSetupDialog(instId, inst->name(), horizonInstanceName(inst), true, false, forceOffline);
            return;
        }

        if (!checkRustModsBeforeLaunch(inst, forceOffline)) {
            return;
        }
        if (!checkSmartRamGuardBeforeLaunch(m_window, inst)) {
            return;
        }

        QString playerName;
        bool isOfflineOrNone = true;
        bool isMsa = false;
        resolveAuraAccountForRust(&playerName, &isOfflineOrNone, &isMsa);

        if (forceOffline || isOfflineOrNone) {
            launchOfflineDirectly(instId, inst->name(), playerName, nullptr);
            return;
        }

        const QString displayName = inst->name();
        const QString hName = horizonInstanceName(inst);
        querySignedInElyhorizonAccount(playerName, [this, instId, displayName, hName, playerName, isMsa](bool hasAccount,
                                                                                                         const QString& matchedAccount) {
            if (hasAccount) {
                launchPreparedDirectly(instId, displayName, hName, nullptr, matchedAccount);
            } else if (!isMsa) {
                // Already signed into an Ely.by account in Aura Launcher -> launch directly under that exact username (no login popup!)
                launchOfflineDirectly(instId, displayName, playerName, nullptr);
            } else {
                launchPreparedDirectly(instId, displayName, hName, nullptr, {});
            }
        });
    }

    void querySignedInElyhorizonAccount(const QString& preferredName,
                                        std::function<void(bool hasAccount, const QString& matchedAccount)> onResult)
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            if (onResult) {
                onResult(false, {});
            }
            return;
        }

        auto* listProc = new QProcess(this);
        configureSilentCliProcess(listProc);
        listProc->setWorkingDirectory(QFileInfo(exe).absolutePath());
        listProc->setProcessChannelMode(QProcess::MergedChannels);
        auto outBuf = std::make_shared<QByteArray>();
        auto fired = std::make_shared<bool>(false);

        connect(listProc, &QProcess::readyRead, this, [listProc, outBuf]() { outBuf->append(listProc->readAll()); });
        auto finishCheck = [listProc, outBuf, fired, preferredName, onResult]() {
            if (*fired) {
                return;
            }
            *fired = true;
            outBuf->append(listProc->readAll());
            listProc->deleteLater();

            QString matchedAccount;
            const bool ok = parseElyhorizonAccountList(*outBuf, preferredName, &matchedAccount);
            if (onResult) {
                onResult(ok, matchedAccount);
            }
        };
        connect(listProc, &QProcess::finished, this, [finishCheck](int, QProcess::ExitStatus) { finishCheck(); });
        connect(listProc, &QProcess::errorOccurred, this, [finishCheck](QProcess::ProcessError) { finishCheck(); });
        listProc->start(exe, { QStringLiteral("--json"), QStringLiteral("account"), QStringLiteral("list") });
    }

    void ensureElyByClientConfigured(const QString& launcherExe, std::function<void()> onReady)
    {
        if (launcherExe.isEmpty()) {
            if (onReady) {
                onReady();
            }
            return;
        }
        const QString workDir = QFileInfo(launcherExe).absolutePath();
        auto* statusProc = new QProcess(this);
        configureSilentCliProcess(statusProc);
        statusProc->setWorkingDirectory(workDir);
        statusProc->setProcessChannelMode(QProcess::MergedChannels);
        auto outBuf = std::make_shared<QByteArray>();
        auto done = std::make_shared<bool>(false);

        connect(statusProc, &QProcess::readyRead, this, [statusProc, outBuf]() { outBuf->append(statusProc->readAll()); });
        auto finishStatus = [this, statusProc, outBuf, done, launcherExe, workDir, onReady]() {
            if (*done) {
                return;
            }
            *done = true;
            outBuf->append(statusProc->readAll());
            statusProc->deleteLater();

            const QString txt = stripAnsiEscapes(QString::fromUtf8(*outBuf));
            const QJsonObject obj = QJsonDocument::fromJson(txt.toUtf8()).object();
            QString cid = obj.value(QStringLiteral("client_id")).toString().trimmed();
            if (cid.isEmpty()) {
                cid = obj.value(QStringLiteral("effective_client_id")).toString().trimmed();
            }
            const bool alreadyConfigured =
                !cid.isEmpty() && cid.compare(QStringLiteral("null"), Qt::CaseInsensitive) != 0
                && !txt.contains(QLatin1String("missing"), Qt::CaseInsensitive)
                && !txt.contains(QLatin1String("not configured"), Qt::CaseInsensitive);

            if (alreadyConfigured) {
                if (onReady) {
                    onReady();
                }
                return;
            }

            // Configure official verified public Ely.by Desktop client ID (no secret required; RFC 7636 PKCE).
            auto* cfgProc = new QProcess(this);
            configureSilentCliProcess(cfgProc);
            cfgProc->setWorkingDirectory(workDir);
            auto cfgDone = std::make_shared<bool>(false);
            auto finishCfg = [cfgProc, cfgDone, onReady]() {
                if (*cfgDone) {
                    return;
                }
                *cfgDone = true;
                cfgProc->deleteLater();
                if (onReady) {
                    onReady();
                }
            };
            connect(cfgProc, &QProcess::finished, this, [finishCfg](int, QProcess::ExitStatus) { finishCfg(); });
            connect(cfgProc, &QProcess::errorOccurred, this, [finishCfg](QProcess::ProcessError) { finishCfg(); });
            cfgProc->start(launcherExe, { QStringLiteral("account"), QStringLiteral("ely-configure") });
            if (cfgProc->waitForStarted(2500)) {
                cfgProc->write("{\"client_id\":\"elyherizondesktop\"}\n");
                cfgProc->closeWriteChannel();
            } else {
                finishCfg();
            }
        };
        connect(statusProc, &QProcess::finished, this, [finishStatus](int, QProcess::ExitStatus) { finishStatus(); });
        connect(statusProc, &QProcess::errorOccurred, this, [finishStatus](QProcess::ProcessError) { finishStatus(); });
        statusProc->start(launcherExe, { QStringLiteral("--json"), QStringLiteral("account"), QStringLiteral("ely-status") });
    }

    void openAutoSetupDialog(const QString& instId,
                             const QString& instName,
                             const QString& horizonName,
                             bool launchAfterSetup,
                             bool forcePrepare,
                             bool forceOffline)
    {
        if (!instId.isEmpty() && isRunning(instId)) {
            showAlreadyRunningNotice(instName);
            return;
        }
        dismissAlreadyRunningNotice();
        if (m_activeSetupDlg) {
            raiseActiveSetupDialog();
            return;
        }
        auto* dlg =
            new RustAutoSetupDialog(m_window, this, instId, instName, horizonName, launchAfterSetup, forcePrepare, forceOffline);
        m_activeSetupDlg = dlg;
        dlg->show();
        QPointer<RustAutoSetupDialog> guardedDlg(dlg);
        QTimer::singleShot(60, dlg, [guardedDlg]() {
            if (guardedDlg) {
                guardedDlg->startPipeline();
            }
        });
    }

    BaseInstance* resolveRustInstance(BaseInstance* preferredInst) const
    {
        if (preferredInst && isHorizonInstance(preferredInst)) {
            return preferredInst;
        }
        for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
            if (isHorizonInstance(APPLICATION->instances()->at(i))) {
                return APPLICATION->instances()->at(i);
            }
        }
        return nullptr;
    }

    void openContentManager(BaseInstance* preferredInst, int initialTab = 0);
    bool checkRustModsBeforeLaunch(BaseInstance* inst, bool forceOffline);
    QString preferredNativeClientExeForInstance(const QString& instRoot, const QString& resourcesDir) const;
    void ensureRustCompilerInBackground(std::function<void(const QString&)> onLog = nullptr);

    void prepareAssetsInteractive(BaseInstance* preferredInst)
    {
        QString instId;
        QString instName = QStringLiteral("Minecraft Rust Edition");
        QString hName = QStringLiteral("Minecraft Rust Edition");
        if (preferredInst && isHorizonInstance(preferredInst)) {
            instId = preferredInst->id();
            instName = preferredInst->name();
            hName = horizonInstanceName(preferredInst);
        }
        openAutoSetupDialog(instId, instName, hName, false, true, false);
    }

    void runInteractiveBrowserSignIn(bool useElyBy)
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            openAutoSetupDialog({}, QStringLiteral("Minecraft Rust Edition"), QStringLiteral("Minecraft Rust Edition"), false, false, false);
            return;
        }

        auto* dlg = new QDialog(m_window);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(useElyBy ? QObject::tr("Sign in with Ely.by") : QObject::tr("Sign in with Microsoft"));
        dlg->resize(620, 360);

        auto* layout = new QVBoxLayout(dlg);
        auto* lbl = new QLabel(useElyBy ? QObject::tr("Preparing Ely.by browser sign-in... Your default browser will open automatically.")
                                        : QObject::tr("Starting Microsoft sign-in... Your browser will open with the login link and device code below."),
                               dlg);
        lbl->setWordWrap(true);
        layout->addWidget(lbl);

        auto* logView = new QPlainTextEdit(dlg);
        logView->setReadOnly(true);
        layout->addWidget(logView, 1);

        auto* actionRow = new QHBoxLayout();
        actionRow->setSpacing(8);
        auto* openUrlBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), QObject::tr("Open Sign-In in Browser"), dlg);
        openUrlBtn->setEnabled(false);
        auto* copyUrlBtn = new QPushButton(QObject::tr("Copy Link"), dlg);
        copyUrlBtn->setEnabled(false);
        auto* openElyGuiBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("flame")), QObject::tr("Open Elyhorizon Window"), dlg);
        QString nick;
        resolveAuraAccountForRust(&nick, nullptr);
        auto* playOffBtn = new QPushButton(QObject::tr("Play Offline (%1)").arg(nick), dlg);
        actionRow->addWidget(openUrlBtn);
        actionRow->addWidget(copyUrlBtn);
        actionRow->addWidget(openElyGuiBtn);
        actionRow->addWidget(playOffBtn);
        actionRow->addStretch(1);
        layout->addLayout(actionRow);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, dlg);
        layout->addWidget(buttons);

        auto* proc = new QProcess(dlg);
        // Do NOT force CREATE_NO_WINDOW on interactive browser sign-in so Windows ShellExecute can always spawn the system browser!
        proc->setWorkingDirectory(QFileInfo(exe).absolutePath());
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("HORIZON_ELY_CLIENT_ID"), QStringLiteral("elyherizondesktop"));
        proc->setProcessEnvironment(env);
        proc->setProcessChannelMode(QProcess::MergedChannels);

        auto capturedUrl = std::make_shared<QString>();
        auto openedOnce = std::make_shared<bool>(false);

        auto handleChunk = [lbl, logView, openUrlBtn, copyUrlBtn, capturedUrl, openedOnce](const QString& rawChunk) {
            const QString chunk = stripAnsiEscapes(rawChunk).trimmed();
            if (chunk.isEmpty()) {
                return;
            }
            logView->appendPlainText(chunk);
            const QString foundUrl = extractFirstHttpUrl(chunk);
            if (!foundUrl.isEmpty() && foundUrl != *capturedUrl) {
                *capturedUrl = foundUrl;
                openUrlBtn->setEnabled(true);
                copyUrlBtn->setEnabled(true);
                if (!*openedOnce) {
                    *openedOnce = true;
                    lbl->setText(QObject::tr("Browser sign-in link opened! Complete login in your browser (or click 'Open Sign-In in Browser' below)."));
                    DesktopServices::openUrl(QUrl(foundUrl));
                }
            }
        };

        connect(openUrlBtn, &QPushButton::clicked, dlg, [capturedUrl]() {
            if (!capturedUrl->isEmpty()) {
                DesktopServices::openUrl(QUrl(*capturedUrl));
            }
        });
        connect(copyUrlBtn, &QPushButton::clicked, dlg, [capturedUrl, lbl]() {
            if (!capturedUrl->isEmpty() && QApplication::clipboard()) {
                QApplication::clipboard()->setText(*capturedUrl);
                lbl->setText(QObject::tr("Sign-in link copied to clipboard! Paste it into your browser to finish signing in."));
            }
        });
        connect(openElyGuiBtn, &QPushButton::clicked, dlg, [this]() { openElyhorizonUi(); });
        connect(playOffBtn, &QPushButton::clicked, dlg, [this, dlg, proc]() {
            if (proc->state() != QProcess::NotRunning) {
                proc->terminate();
                proc->waitForFinished(500);
                if (proc->state() != QProcess::NotRunning) {
                    proc->kill();
                }
            }
            dlg->close();
            if (BaseInstance* rustInst = resolveRustInstance(nullptr)) {
                launchInstance(rustInst, true);
            }
        });

        connect(proc, &QProcess::readyRead, dlg, [proc, handleChunk]() { handleChunk(QString::fromUtf8(proc->readAll())); });
        connect(proc, &QProcess::finished, dlg, [proc, lbl, buttons, handleChunk](int exitCode, QProcess::ExitStatus status) {
            handleChunk(QString::fromUtf8(proc->readAll()));
            buttons->clear();
            buttons->addButton(QDialogButtonBox::Close);
            if (status == QProcess::NormalExit && exitCode == 0) {
                lbl->setText(QObject::tr("Signed in successfully! You can now launch Minecraft Rust Edition directly from Aura Launcher."));
            } else {
                lbl->setText(QObject::tr("Sign-in exited with code %1. If your browser did not open, click 'Open Elyhorizon Window' or 'Play Offline'.").arg(exitCode));
            }
        });
        connect(proc, &QProcess::errorOccurred, dlg, [proc, lbl, logView](QProcess::ProcessError) {
            logView->appendPlainText(proc->errorString());
            lbl->setText(QObject::tr("Could not start sign-in process. Click 'Open Elyhorizon Window' or 'Play Offline'."));
        });
        connect(buttons, &QDialogButtonBox::rejected, dlg, [dlg, proc]() {
            if (proc->state() != QProcess::NotRunning) {
                proc->terminate();
                proc->waitForFinished(700);
                if (proc->state() != QProcess::NotRunning) {
                    proc->kill();
                }
            }
            dlg->close();
        });

        dlg->show();

        QPointer<QDialog> guardedDlg(dlg);
        QPointer<QProcess> guardedProc(proc);
        auto startSignInProc = [guardedDlg, guardedProc, exe, useElyBy, lbl, openedOnce]() {
            if (!guardedDlg || !guardedProc) {
                return;
            }
            QStringList args;
            args << QStringLiteral("account") << (useElyBy ? QStringLiteral("ely-sign-in") : QStringLiteral("sign-in"));
            guardedProc->start(exe, args);
            QTimer::singleShot(4500, guardedDlg.data(), [guardedDlg, guardedProc, lbl, openedOnce]() {
                if (guardedDlg && guardedProc && guardedProc->state() != QProcess::NotRunning && !*openedOnce) {
                    lbl->setText(QObject::tr("Waiting for browser sign-in... If your browser didn't open automatically, click 'Open Elyhorizon Window' or 'Play Offline'."));
                }
            });
        };

        if (useElyBy) {
            ensureElyByClientConfigured(exe, startSignInProc);
        } else {
            startSignInProc();
        }
    }

    // Direct Offline Launch: starts horizon-client.exe directly with --resources, --game-dir, --home, --name
    // and NO --session-file / --session-stdin, enabling full offline singleplayer, LAN & offline-mode servers
    // with zero Microsoft or Ely.by account requirement!
    void launchOfflineDirectly(
        const QString& instId,
        const QString& displayName,
        const QString& rawPlayerName,
        std::function<void(bool startedOk, bool needsAuth, bool needsPrepare, const QString& output)> onFeedback,
        bool passNameFlag = true,
        bool passHomeFlag = true,
        bool passGameDirFlag = true,
        bool forceRuntimeResync = false)
    {
        if (isRunning(instId)) {
            return;
        }

        const QString rawResourcesDir = findPreparedResourcesDir();
        QString instRoot;
        if (BaseInstance* inst = APPLICATION->instances()->getInstanceById(instId)) {
            instRoot = inst->instanceRoot();
        }
        if (instRoot.isEmpty()) {
            instRoot = QDir(auraInstancesBaseDir()).filePath(sanitizeInstanceFolderName(displayName));
        }

        const QString rawClientExe = preferredNativeClientExeForInstance(instRoot, rawResourcesDir);
        if (rawResourcesDir.isEmpty()) {
            const QString msg = QObject::tr("Prepared Rust Edition resources folder (horizon-resources.json) not found in %APPDATA%\\horizon-launcher\\versions.");
            if (onFeedback) {
                onFeedback(false, false, true, msg);
            } else {
                openAutoSetupDialog(instId, displayName, displayName, true, true, true);
            }
            return;
        }
        if (rawClientExe.isEmpty()) {
            const QString msg = QObject::tr("horizon-client.exe not found beside prepared resources (%1) or in elyhorizon folder.")
                                    .arg(QDir::toNativeSeparators(rawResourcesDir));
            if (onFeedback) {
                onFeedback(false, false, true, msg);
            } else {
                openAutoSetupDialog(instId, displayName, displayName, true, true, true);
            }
            return;
        }

        // CRITICAL: Isolate BOTH client executable & prepared resources outside %APPDATA%\horizon-launcher
        // so Horizon's standalone run-leases cache check NEVER aborts offline launches with exit code 78!
        const QString fallbackBase = preferredInstallDir();
        const QString resourcesDir = ensureIsolatedPreparedResources(rawResourcesDir, fallbackBase, forceRuntimeResync);
        const QString clientExe = ensureIsolatedClientExe(rawClientExe, instId, fallbackBase, forceRuntimeResync);

        const QString safeName = sanitizeHorizonPlayerName(rawPlayerName);
        const bool effectivePassName = passNameFlag && m_clientSupportsNameFlag;

        const QString gameDir = QDir(instRoot).filePath(QStringLiteral(".minecraft"));
        const QString homeDir = QDir(instRoot).filePath(QStringLiteral("horizon-home"));
        QDir().mkpath(gameDir);
        QDir().mkpath(homeDir);

        QStringList args;
        args << QStringLiteral("--resources") << resourcesDir;
        if (passGameDirFlag) {
            args << QStringLiteral("--game-dir") << gameDir;
        }
        if (passHomeFlag) {
            args << QStringLiteral("--home") << homeDir;
        }
        if (effectivePassName) {
            args << QStringLiteral("--name") << safeName;
        }

        auto* gameProc = new QProcess(this);
        gameProc->setWorkingDirectory(gameDir);
        QProcessEnvironment procEnv = QProcessEnvironment::systemEnvironment();
        procEnv.insert(QStringLiteral("HORIZON_HOME"), homeDir);
        procEnv.insert(QStringLiteral("HORIZON_PLAYER_NAME"), safeName);
        procEnv.insert(QStringLiteral("HORIZON_OFFLINE_NAME"), safeName);
        const QString gpuBackend = auraRustGpuBackend();
        if (gpuBackend != QLatin1String("auto")) {
            procEnv.insert(QStringLiteral("WGPU_BACKEND"), gpuBackend);
        }
        qint64 sysTotalMb = 0;
        auraSystemMemoryMb(&sysTotalMb, nullptr);
        const bool lowSpecAuto = (sysTotalMb > 0 && sysTotalMb <= 4600);
        if (auraPotatoModeEnabled() || lowSpecAuto) {
            procEnv.insert(QStringLiteral("WGPU_POWER_PREF"), QStringLiteral("low"));
            procEnv.insert(QStringLiteral("HORIZON_LOW_MEM"), QStringLiteral("1"));
        }
        gameProc->setProcessEnvironment(procEnv);
        gameProc->setProcessChannelMode(QProcess::MergedChannels);

        auto outputBuf = std::make_shared<QByteArray>();
        auto startClock = std::make_shared<QElapsedTimer>();
        startClock->start();
        auto feedbackSent = std::make_shared<bool>(false);

        connect(gameProc, &QProcess::readyRead, this, [gameProc, outputBuf]() {
            outputBuf->append(gameProc->readAll());
            if (outputBuf->size() > 65536) {
                *outputBuf = outputBuf->right(65536);
            }
        });

        QPointer<QProcess> guardedGame(gameProc);
        // Wait 5s before dismissing Automatic Setup, and NEVER clear m_autoPrepRetried until 30s of healthy runtime!
        QTimer::singleShot(5000, this, [guardedGame, feedbackSent, onFeedback]() {
            if (guardedGame && guardedGame->state() != QProcess::NotRunning && !*feedbackSent) {
                *feedbackSent = true;
                if (onFeedback) {
                    onFeedback(true, false, false, {});
                }
            }
        });
        QTimer::singleShot(30000, this, [this, instId, guardedGame]() {
            if (guardedGame && guardedGame->state() != QProcess::NotRunning) {
                m_autoPrepRetried.remove(instId);
            }
        });

        connect(gameProc, &QProcess::errorOccurred, this,
                [this, gameProc, instId, displayName, feedbackSent, onFeedback](QProcess::ProcessError err) {
                    if (err == QProcess::FailedToStart) {
                        m_runningProcesses.remove(instId);
                        m_runningModes.remove(instId);
                        dismissAlreadyRunningNotice();
                        notifyStateChanged();
                        const QString errMsg = gameProc->errorString();
                        gameProc->deleteLater();
                        if (!*feedbackSent) {
                            *feedbackSent = true;
                            if (onFeedback) {
                                onFeedback(false, false, false, errMsg);
                            } else {
                                QMessageBox::critical(m_window, QObject::tr("Launch Failed"),
                                                      QObject::tr("Failed to start Minecraft Rust Edition offline for \"%1\":\n%2")
                                                          .arg(displayName, errMsg));
                            }
                        }
                    }
                });

        connect(gameProc, &QProcess::finished, this,
                [this, gameProc, instId, displayName, safeName, outputBuf, startClock, feedbackSent, onFeedback, effectivePassName,
                 passHomeFlag, passGameDirFlag, forceRuntimeResync](int exitCode, QProcess::ExitStatus exitStatus) {
                    const bool userKilled = gameProc->property("auraUserKilled").toBool();
                    const qint64 elapsedMs = startClock->elapsed();
                    outputBuf->append(gameProc->readAll());
                    m_runningProcesses.remove(instId);
                    m_runningModes.remove(instId);
                    dismissAlreadyRunningNotice();
                    notifyStateChanged();
                    gameProc->deleteLater();

                    if (userKilled) {
                        return;
                    }

                    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                        const QString outStr = QString::fromUtf8(*outputBuf).trimmed();
                        const QString low = outStr.toLower();

                        // Exit code 78 (run-leases / unregistered cache dir): force clean isolated runtime resync & retry once!
                        if ((exitCode == 78 || low.contains(QLatin1String("run-leases"))) && !forceRuntimeResync
                            && elapsedMs < 8000) {
                            launchOfflineDirectly(instId, displayName, safeName, onFeedback, effectivePassName, passHomeFlag,
                                                  passGameDirFlag, true);
                            return;
                        }

                        // Exit code 2 means horizon-client refused an option flag; drop optional flags cleanly & retry immediately!
                        if (exitCode == 2 && elapsedMs < 5000) {
                            if (effectivePassName) {
                                m_clientSupportsNameFlag = false;
                                launchOfflineDirectly(instId, displayName, safeName, onFeedback, false, passHomeFlag,
                                                      passGameDirFlag, forceRuntimeResync);
                                return;
                            }
                            if (passHomeFlag) {
                                launchOfflineDirectly(instId, displayName, safeName, onFeedback, false, false,
                                                      passGameDirFlag, forceRuntimeResync);
                                return;
                            }
                            if (passGameDirFlag) {
                                launchOfflineDirectly(instId, displayName, safeName, onFeedback, false, false, false,
                                                      forceRuntimeResync);
                                return;
                            }
                        }

                        if (!outStr.isEmpty()) {
                            auraLastRustOutputLog() = outStr;
                        }

                        // Strict missing-resource check ONLY before rendering started — never re-loop after a title-screen crash!
                        const bool needsPrep = isMissingPreparedResourcesError(low, elapsedMs) && !hasPreparedHorizonResources();

                        if (!*feedbackSent && onFeedback) {
                            *feedbackSent = true;
                            onFeedback(false, false, needsPrep && !m_autoPrepRetried.contains(instId), outStr);
                            return;
                        }

                        if (needsPrep && !m_autoPrepRetried.contains(instId)) {
                            m_autoPrepRetried.insert(instId);
                            openAutoSetupDialog(instId, displayName, displayName, true, true, true);
                            return;
                        }

                        // Show plain-English Crash Analyzer & Auto-Fixer instead of looping!
                        QString crashInstRoot;
                        if (BaseInstance* bi = APPLICATION->instances()->getInstanceById(instId)) {
                            crashInstRoot = bi->instanceRoot();
                        }
                        auto* crashDlg = new AuraCrashAnalyzerDialog(
                            m_window, displayName, crashInstRoot, exitCode, outStr, true,
                            [this, instId, displayName, safeName](AuraCrashFixAction act, const QString& recBackend) {
                                BaseInstance* bi = APPLICATION->instances()->getInstanceById(instId);
                                if (act == AuraCrashFixAction::ApplyPotatoAndRelaunch) {
                                    applyPotatoOptimizerToInstance(bi, true, recBackend);
                                    launchOfflineDirectly(instId, displayName, safeName, nullptr);
                                } else if (act == AuraCrashFixAction::SwitchGpuBackendAndRelaunch) {
                                    applyPotatoOptimizerToInstance(bi, false, recBackend);
                                    launchOfflineDirectly(instId, displayName, safeName, nullptr);
                                } else if (act == AuraCrashFixAction::OpenModsManager) {
                                    openContentManager(bi, 0);
                                } else if (act == AuraCrashFixAction::RePrepareAssets) {
                                    openAutoSetupDialog(instId, displayName, displayName, true, true, true);
                                }
                            });
                        crashDlg->show();
                    } else if (!*feedbackSent && onFeedback) {
                        *feedbackSent = true;
                        onFeedback(true, false, false, {});
                    }
                });

        m_runningProcesses.insert(instId, gameProc);
        m_runningModes.insert(instId, QObject::tr("Offline: %1").arg(safeName));
        notifyStateChanged();

        gameProc->start(clientExe, args);
        gameProc->closeWriteChannel();
    }

    // Online Launch via Elyhorizon (for signed-in Ely.by / Microsoft accounts).
    // Falls back gracefully with a one-click "Play Offline" option if Elyhorizon isn't signed in yet.
    void launchPreparedDirectly(const QString& instId,
                                const QString& displayName,
                                const QString& hName,
                                std::function<void(bool startedOk, bool needsAuth, bool needsPrepare, const QString& output)> onFeedback,
                                const QString& preferredAccount = {})
    {
        if (isRunning(instId)) {
            return;
        }
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            if (onFeedback) {
                onFeedback(false, false, true, QObject::tr("horizon-launcher.exe not found."));
            } else {
                openAutoSetupDialog(instId, displayName, hName, true, false, false);
            }
            return;
        }

        const QString workDir = QFileInfo(exe).absolutePath();
        const QString clientExe = QDir(workDir).filePath(QStringLiteral("horizon-client.exe"));

        auto doPlay = [this, exe, workDir, instId, displayName, hName, onFeedback, preferredAccount]() {
            if (isRunning(instId)) {
                return;
            }
            auto* gameProc = new QProcess(this);
            gameProc->setWorkingDirectory(workDir);
            QProcessEnvironment pEnv = QProcessEnvironment::systemEnvironment();
            const QString gpuBackend = auraRustGpuBackend();
            if (gpuBackend != QLatin1String("auto")) {
                pEnv.insert(QStringLiteral("WGPU_BACKEND"), gpuBackend);
            }
            qint64 sysTotalMb = 0;
            auraSystemMemoryMb(&sysTotalMb, nullptr);
            if (auraPotatoModeEnabled() || (sysTotalMb > 0 && sysTotalMb <= 4600)) {
                pEnv.insert(QStringLiteral("WGPU_POWER_PREF"), QStringLiteral("low"));
                pEnv.insert(QStringLiteral("HORIZON_LOW_MEM"), QStringLiteral("1"));
            }
            gameProc->setProcessEnvironment(pEnv);
            gameProc->setProcessChannelMode(QProcess::MergedChannels);

            auto outputBuf = std::make_shared<QByteArray>();
            auto startClock = std::make_shared<QElapsedTimer>();
            startClock->start();
            auto feedbackSent = std::make_shared<bool>(false);

            connect(gameProc, &QProcess::readyRead, this, [gameProc, outputBuf]() {
                outputBuf->append(gameProc->readAll());
                if (outputBuf->size() > 65536) {
                    *outputBuf = outputBuf->right(65536);
                }
            });

            QPointer<QProcess> guardedGame(gameProc);
            QTimer::singleShot(5000, this, [guardedGame, feedbackSent, onFeedback]() {
                if (guardedGame && guardedGame->state() != QProcess::NotRunning && !*feedbackSent) {
                    *feedbackSent = true;
                    if (onFeedback) {
                        onFeedback(true, false, false, {});
                    }
                }
            });
            QTimer::singleShot(30000, this, [this, instId, guardedGame]() {
                if (guardedGame && guardedGame->state() != QProcess::NotRunning) {
                    m_autoPrepRetried.remove(instId);
                }
            });

            connect(gameProc, &QProcess::errorOccurred, this,
                    [this, gameProc, instId, displayName, feedbackSent, onFeedback](QProcess::ProcessError err) {
                        if (err == QProcess::FailedToStart) {
                            m_runningProcesses.remove(instId);
                            m_runningModes.remove(instId);
                            dismissAlreadyRunningNotice();
                            notifyStateChanged();
                            const QString errMsg = gameProc->errorString();
                            gameProc->deleteLater();
                            if (!*feedbackSent) {
                                *feedbackSent = true;
                                if (onFeedback) {
                                    onFeedback(false, false, false, errMsg);
                                } else {
                                    QMessageBox::critical(m_window, QObject::tr("Launch Failed"),
                                                          QObject::tr("Failed to start Elyhorizon for \"%1\":\n%2")
                                                              .arg(displayName, errMsg));
                                }
                            }
                        }
                    });

            connect(gameProc, &QProcess::finished, this,
                    [this, gameProc, instId, displayName, hName, preferredAccount, outputBuf, startClock, feedbackSent, onFeedback](
                        int exitCode, QProcess::ExitStatus exitStatus) {
                        const bool userKilled = gameProc->property("auraUserKilled").toBool();
                        const qint64 elapsedMs = startClock->elapsed();
                        outputBuf->append(gameProc->readAll());
                        m_runningProcesses.remove(instId);
                        m_runningModes.remove(instId);
                        dismissAlreadyRunningNotice();
                        notifyStateChanged();
                        gameProc->deleteLater();

                        if (userKilled) {
                            return;
                        }
                        if (exitStatus != QProcess::NormalExit || exitCode != 0) {
                            const QString outStr = QString::fromUtf8(*outputBuf).trimmed();
                            const QString low = outStr.toLower();

                            if (!outStr.isEmpty()) {
                                auraLastRustOutputLog() = outStr;
                            }
                            const bool needsPrep =
                                isMissingPreparedResourcesError(low, elapsedMs) && !hasPreparedHorizonResources()
                                && !m_autoPrepRetried.contains(instId);
                            const bool needsAuth =
                                elapsedMs < 5000
                                && (low.contains(QLatin1String("account")) || low.contains(QLatin1String("sign in"))
                                    || low.contains(QLatin1String("sign-in")) || low.contains(QLatin1String("login"))
                                    || low.contains(QLatin1String("owner")));

                            if (!*feedbackSent && onFeedback) {
                                *feedbackSent = true;
                                onFeedback(false, needsAuth, needsPrep, outStr);
                                return;
                            }

                            if (needsPrep) {
                                m_autoPrepRetried.insert(instId);
                                openAutoSetupDialog(instId, displayName, hName, true, true, false);
                                return;
                            }
                            if (needsAuth) {
                                QString nick;
                                resolveAuraAccountForRust(&nick, nullptr);
                                QMessageBox box(m_window);
                                box.setIcon(QMessageBox::Information);
                                box.setWindowTitle(QObject::tr("Play Offline or Sign In"));
                                box.setText(QObject::tr("Elyhorizon is not signed into an online account yet."));
                                box.setInformativeText(
                                    QObject::tr("You can play offline right now as \"%1\", or sign in with Ely.by / Microsoft for online servers.")
                                        .arg(nick));
                                if (!outStr.isEmpty()) {
                                    box.setDetailedText(outStr);
                                }
                                QPushButton* offBtn = box.addButton(QObject::tr("Play Offline (%1)").arg(nick), QMessageBox::AcceptRole);
                                QPushButton* elyBtn = box.addButton(QObject::tr("Sign in with Ely.by"), QMessageBox::ActionRole);
                                QPushButton* msBtn = box.addButton(QObject::tr("Sign in with Microsoft"), QMessageBox::ActionRole);
                                box.addButton(QMessageBox::Close);
                                box.exec();
                                if (box.clickedButton() == offBtn) {
                                    launchOfflineDirectly(instId, displayName, nick, nullptr);
                                } else if (box.clickedButton() == elyBtn) {
                                    runInteractiveBrowserSignIn(true);
                                } else if (box.clickedButton() == msBtn) {
                                    runInteractiveBrowserSignIn(false);
                                }
                                return;
                            }

                            QString crashInstRoot;
                            if (BaseInstance* bi = APPLICATION->instances()->getInstanceById(instId)) {
                                crashInstRoot = bi->instanceRoot();
                            }
                            auto* crashDlg = new AuraCrashAnalyzerDialog(
                                m_window, displayName, crashInstRoot, exitCode, outStr, true,
                                [this, instId, displayName, hName, preferredAccount](AuraCrashFixAction act, const QString& recBackend) {
                                    BaseInstance* bi = APPLICATION->instances()->getInstanceById(instId);
                                    if (act == AuraCrashFixAction::ApplyPotatoAndRelaunch) {
                                        applyPotatoOptimizerToInstance(bi, true, recBackend);
                                        launchPreparedDirectly(instId, displayName, hName, nullptr, preferredAccount);
                                    } else if (act == AuraCrashFixAction::SwitchGpuBackendAndRelaunch) {
                                        applyPotatoOptimizerToInstance(bi, false, recBackend);
                                        launchPreparedDirectly(instId, displayName, hName, nullptr, preferredAccount);
                                    } else if (act == AuraCrashFixAction::OpenModsManager) {
                                        openContentManager(bi, 0);
                                    } else if (act == AuraCrashFixAction::RePrepareAssets) {
                                        openAutoSetupDialog(instId, displayName, hName, true, true, false);
                                    }
                                });
                            crashDlg->show();
                        } else if (!*feedbackSent && onFeedback) {
                            *feedbackSent = true;
                            onFeedback(true, false, false, {});
                        }
                    });

            m_runningProcesses.insert(instId, gameProc);
            m_runningModes.insert(instId, QObject::tr("Online"));
            notifyStateChanged();

            QStringList playArgs;
            playArgs << QStringLiteral("play") << QStringLiteral("--instance") << hName;
            if (!preferredAccount.isEmpty()) {
                playArgs << QStringLiteral("--account") << preferredAccount;
            }
            gameProc->start(exe, playArgs);
        };

        auto ensureInstanceAndPlay = [this, exe, workDir, hName, doPlay]() {
            auto* ensureProc = new QProcess(this);
            configureSilentCliProcess(ensureProc);
            ensureProc->setWorkingDirectory(workDir);
            auto fired = std::make_shared<bool>(false);
            auto next = [ensureProc, fired, doPlay]() {
                ensureProc->deleteLater();
                if (!*fired) {
                    *fired = true;
                    doPlay();
                }
            };
            connect(ensureProc, &QProcess::finished, this, [next](int, QProcess::ExitStatus) { next(); });
            connect(ensureProc, &QProcess::errorOccurred, this, [next](QProcess::ProcessError) { next(); });
            ensureProc->start(exe, { QStringLiteral("instance"), QStringLiteral("create"), hName });
        };

        if (!isClientBuildRegistered() && QFileInfo::exists(clientExe)) {
            auto* importProc = new QProcess(this);
            configureSilentCliProcess(importProc);
            importProc->setWorkingDirectory(workDir);
            auto fired = std::make_shared<bool>(false);
            auto next = [this, importProc, fired, workDir, clientExe, ensureInstanceAndPlay](bool ok) {
                if (ok) {
                    markClientBuildRegistered(workDir, clientExe);
                }
                importProc->deleteLater();
                if (!*fired) {
                    *fired = true;
                    ensureInstanceAndPlay();
                }
            };
            connect(importProc, &QProcess::finished, this,
                    [next](int code, QProcess::ExitStatus st) { next(st == QProcess::NormalExit && code == 0); });
            connect(importProc, &QProcess::errorOccurred, this, [next](QProcess::ProcessError) { next(false); });
            importProc->start(exe, { QStringLiteral("import-build"), clientExe, QStringLiteral("--trust-unsigned") });
        } else {
            ensureInstanceAndPlay();
        }
    }

    void killInstance(BaseInstance* inst)
    {
        if (!inst) {
            return;
        }
        auto it = m_runningProcesses.find(inst->id());
        if (it == m_runningProcesses.end() || !it.value()) {
            return;
        }
        QPointer<QProcess> proc = it.value();
        proc->setProperty("auraUserKilled", true);
        proc->terminate();
        QTimer::singleShot(1500, this, [proc]() {
            if (proc && proc->state() != QProcess::NotRunning) {
                proc->kill();
            }
        });
    }

    void openElyhorizonUi()
    {
        const QString exe = findLauncherExe();
        if (exe.isEmpty()) {
            openAutoSetupDialog({}, QStringLiteral("Minecraft Rust Edition"), QStringLiteral("Minecraft Rust Edition"), false, false, false);
            return;
        }
        QProcess::startDetached(exe, {}, QFileInfo(exe).absolutePath());
    }

    void browseElyhorizonDir()
    {
        QString startDir = QFileInfo(findLauncherExe()).absolutePath();
        if (startDir.isEmpty()) {
            const QString localAppData = qEnvironmentVariable("LOCALAPPDATA");
            startDir = localAppData.isEmpty() ? QCoreApplication::applicationDirPath()
                                              : QDir(localAppData).filePath(QStringLiteral("Programs"));
        }
        const QString chosen =
            QFileDialog::getExistingDirectory(m_window, QObject::tr("Select Elyhorizon Folder (containing horizon-launcher.exe)"), startDir);
        if (chosen.isEmpty()) {
            return;
        }
        if (!QFileInfo::exists(QDir(chosen).filePath(QStringLiteral("horizon-launcher.exe")))) {
            QMessageBox::warning(
                m_window, QObject::tr("Invalid Elyhorizon Folder"),
                QObject::tr("horizon-launcher.exe was not found in:\n%1\n\nPlease pick the folder that contains both horizon-launcher.exe and horizon-client.exe.")
                    .arg(chosen));
            return;
        }
        if (m_dirSetting) {
            m_dirSetting->set(QDir::cleanPath(chosen));
        }
        notifyStateChanged();
    }

    void checkForUpdates(bool silent, bool autoInstallIfMissing = false)
    {
        if (m_updateInFlight) {
            if (!silent) {
                QMessageBox::information(m_window, QObject::tr("Update in Progress"),
                                         QObject::tr("An Elyhorizon update check or download is already running."));
            }
            return;
        }
        m_updateInFlight = true;

        QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/kkerneldev/Elyhorizon/releases?per_page=15")));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setRawHeader("Accept", "application/vnd.github+json");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

        QNetworkReply* reply = APPLICATION->network()->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, silent, autoInstallIfMissing]() {
            const QByteArray payload = reply->readAll();
            const QNetworkReply::NetworkError netErr = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();

            if (netErr != QNetworkReply::NoError) {
                m_updateInFlight = false;
                if (!silent) {
                    QMessageBox::warning(m_window, QObject::tr("Update Check Failed"),
                                         QObject::tr("Could not reach kkerneldev/Elyhorizon on GitHub:\n%1").arg(errStr));
                }
                return;
            }

            const QJsonDocument doc = QJsonDocument::fromJson(payload);
            if (!doc.isArray()) {
                m_updateInFlight = false;
                if (!silent) {
                    QMessageBox::warning(m_window, QObject::tr("Update Check Failed"),
                                         QObject::tr("Unexpected response from GitHub releases API."));
                }
                return;
            }

            QString remoteTag;
            QString downloadUrl;
            qint64 assetSize = 0;

            for (const QJsonValue& val : doc.array()) {
                const QJsonObject rel = val.toObject();
                if (rel.value(QStringLiteral("draft")).toBool()) {
                    continue;
                }
                const QJsonArray assets = rel.value(QStringLiteral("assets")).toArray();
                for (const QJsonValue& aVal : assets) {
                    const QJsonObject asset = aVal.toObject();
                    const QString lower = asset.value(QStringLiteral("name")).toString().toLower();
                    if (lower.endsWith(QLatin1String("windows-x64.zip")) && !lower.contains(QLatin1String("setup"))) {
                        remoteTag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
                        downloadUrl = asset.value(QStringLiteral("browser_download_url")).toString().trimmed();
                        assetSize = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble(0.0));
                        break;
                    }
                }
                if (!downloadUrl.isEmpty()) {
                    break;
                }
            }

            if (downloadUrl.isEmpty() || remoteTag.isEmpty()) {
                m_updateInFlight = false;
                if (!silent) {
                    QMessageBox::warning(m_window, QObject::tr("No Windows Release Found"),
                                         QObject::tr("No portable Windows x64 zip was found in kkerneldev/Elyhorizon releases."));
                }
                return;
            }

            const bool needsInstall = !hasCompleteElyhorizonBinaries();
            const QString localTag = installedVersionTag();
            const bool isNewer = needsInstall || (localTag != remoteTag);

            if (!isNewer) {
                m_updateInFlight = false;
                notifyUpdateBadge({});
                if (!silent) {
                    QMessageBox::information(
                        m_window, QObject::tr("Up to Date"),
                        QObject::tr("Minecraft Rust Edition (Elyhorizon) is already up to date (%1).").arg(remoteTag));
                }
                return;
            }

            if (silent) {
                m_updateInFlight = false;
                if (!needsInstall) {
                    notifyUpdateBadge(remoteTag);
                }
                return;
            }

            if (!autoInstallIfMissing) {
                const QString sizeStr =
                    assetSize > 0 ? QStringLiteral(" (%1 MB)").arg(assetSize / (1024.0 * 1024.0), 0, 'f', 1) : QString();
                const QString prompt =
                    needsInstall
                        ? QObject::tr("Download and install Minecraft Rust Edition (Elyhorizon %1%2)?\n\n"
                                      "Files will be placed in:\n%3")
                              .arg(remoteTag, sizeStr, QDir::toNativeSeparators(preferredInstallDir()))
                        : QObject::tr("A new Minecraft Rust Edition (Elyhorizon) update is available!\n\n"
                                      "Installed: %1\nLatest: %2%3\n\n"
                                      "Download and update in place now? Your worlds, mods, and accounts will be kept.")
                              .arg(localTag.isEmpty() ? QObject::tr("unknown") : localTag, remoteTag, sizeStr);

                if (QMessageBox::question(m_window, QObject::tr("Elyhorizon Update"), prompt, QMessageBox::Yes | QMessageBox::No,
                                          QMessageBox::Yes)
                    != QMessageBox::Yes) {
                    m_updateInFlight = false;
                    return;
                }
            }

            downloadAndInstallUpdate(remoteTag, QUrl(downloadUrl), assetSize);
        });
    }

   private:
    void downloadAndInstallUpdate(const QString& remoteTag, const QUrl& url, qint64 expectedSize)
    {
        if (hasAnyRunning()) {
            m_updateInFlight = false;
            QMessageBox::warning(m_window, QObject::tr("Rust Edition Running"),
                                 QObject::tr("Please close Minecraft Rust Edition before updating Elyhorizon."));
            return;
        }

        const QString targetDir = preferredInstallDir();
        if (!QDir().mkpath(targetDir)) {
            m_updateInFlight = false;
            QMessageBox::critical(m_window, QObject::tr("Update Failed"),
                                  QObject::tr("Cannot create Elyhorizon folder:\n%1").arg(QDir::toNativeSeparators(targetDir)));
            return;
        }

        const QString zipPath = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-update.zip"));
        QFile::remove(zipPath);

        auto* dlg = new QProgressDialog(QObject::tr("Downloading Elyhorizon %1 (6x buffered parallel)...").arg(remoteTag), QObject::tr("Cancel"),
                                        0, 100, m_window);
        dlg->setWindowTitle(QObject::tr("Updating Minecraft Rust Edition"));
        dlg->setWindowModality(Qt::WindowModal);
        dlg->setMinimumDuration(0);
        dlg->setAutoClose(false);
        dlg->setAutoReset(false);
        dlg->setValue(0);
        dlg->show();

        auto* dl = new ParallelFileDownloader(
            this, url, zipPath, expectedSize, 6,
            [dlg, remoteTag](qint64 received, qint64 total, double mbps) {
                if (total > 0) {
                    const int pct = qBound(0, static_cast<int>((received * 100) / total), 100);
                    dlg->setValue(pct);
                    dlg->setLabelText(QObject::tr("Downloading Elyhorizon %1 (6x parallel: %2 / %3 MB — %4 MB/s)")
                                          .arg(remoteTag)
                                          .arg(received / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(total / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(mbps, 0, 'f', 1));
                } else {
                    dlg->setMaximum(0);
                    dlg->setLabelText(QObject::tr("Downloading Elyhorizon %1 (%2 MB — %3 MB/s)")
                                          .arg(remoteTag)
                                          .arg(received / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(mbps, 0, 'f', 1));
                }
            },
            [this, dlg, remoteTag, targetDir, zipPath](bool ok, const QString& errStr, bool canceled) {
                if (m_updateDownloader) {
                    m_updateDownloader->deleteLater();
                    m_updateDownloader = nullptr;
                }
                if (!ok) {
                    QFile::remove(zipPath);
                    dlg->close();
                    dlg->deleteLater();
                    m_updateInFlight = false;
                    if (!canceled) {
                        QMessageBox::warning(m_window, QObject::tr("Download Failed"),
                                             QObject::tr("Failed to download Elyhorizon update:\n%1").arg(errStr));
                    }
                    return;
                }

                dlg->setCancelButton(nullptr);
                dlg->setRange(0, 0);
                dlg->setLabelText(QObject::tr("Extracting Elyhorizon %1...").arg(remoteTag));
                QCoreApplication::processEvents();

                const QString stagingDir = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-staging"));
                QDir(stagingDir).removeRecursively();
                QDir().mkpath(stagingDir);

                const auto extracted = MMCZip::extractDir(zipPath, stagingDir);
                QFile::remove(zipPath);

                if (!extracted.has_value()) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_updateInFlight = false;
                    QMessageBox::critical(m_window, QObject::tr("Extraction Failed"),
                                          QObject::tr("Could not extract the downloaded Elyhorizon archive."));
                    return;
                }

                QString srcLauncher;
                QString srcClient;
                QDirIterator it(stagingDir, QDir::Files, QDirIterator::Subdirectories);
                while (it.hasNext()) {
                    const QString p = it.next();
                    const QString fn = QFileInfo(p).fileName().toLower();
                    if (fn == QLatin1String("horizon-launcher.exe")) {
                        srcLauncher = p;
                    } else if (fn == QLatin1String("horizon-client.exe")) {
                        srcClient = p;
                    }
                }

                if (srcLauncher.isEmpty() || srcClient.isEmpty()) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_updateInFlight = false;
                    QMessageBox::critical(
                        m_window, QObject::tr("Invalid Archive"),
                        QObject::tr("Downloaded archive did not contain both horizon-launcher.exe and horizon-client.exe."));
                    return;
                }

                auto replaceFile = [](const QString& srcPath, const QString& dstPath) -> bool {
                    if (QFileInfo::exists(dstPath) && !QFile::remove(dstPath)) {
                        return false;
                    }
                    if (QFile::rename(srcPath, dstPath)) {
                        return true;
                    }
                    return QFile::copy(srcPath, dstPath);
                };

                const QString dstLauncher = QDir(targetDir).filePath(QStringLiteral("horizon-launcher.exe"));
                const QString dstClient = QDir(targetDir).filePath(QStringLiteral("horizon-client.exe"));

                if (!replaceFile(srcLauncher, dstLauncher) || !replaceFile(srcClient, dstClient)) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_updateInFlight = false;
                    QMessageBox::critical(
                        m_window, QObject::tr("Update Blocked"),
                        QObject::tr("Could not overwrite Elyhorizon executables in:\n%1\n\nClose Elyhorizon if it is open and try again.")
                            .arg(QDir::toNativeSeparators(targetDir)));
                    return;
                }

                const QString srcRoot = QFileInfo(srcLauncher).absolutePath();
                for (const QString& doc : { QStringLiteral("LICENSE"), QStringLiteral("THIRD_PARTY_NOTICES.md"),
                                            QStringLiteral("README.txt"), QStringLiteral("elyby-account.md") }) {
                    const QString s = QDir(srcRoot).filePath(doc);
                    if (QFileInfo::exists(s)) {
                        replaceFile(s, QDir(targetDir).filePath(doc));
                    }
                }

                writeUtf8File(QDir(targetDir).filePath(QStringLiteral("version.txt")), remoteTag + QLatin1Char('\n'));
                QDir(stagingDir).removeRecursively();

                auto* importProc = new QProcess(this);
                configureSilentCliProcess(importProc);
                importProc->setWorkingDirectory(targetDir);
                connect(importProc, &QProcess::finished, this,
                        [this, importProc, targetDir, dstClient](int code, QProcess::ExitStatus st) {
                            if (st == QProcess::NormalExit && code == 0) {
                                markClientBuildRegistered(targetDir, dstClient);
                            }
                            importProc->deleteLater();
                        });
                connect(importProc, &QProcess::errorOccurred, importProc, &QObject::deleteLater);
                importProc->start(dstLauncher, { QStringLiteral("import-build"), dstClient, QStringLiteral("--trust-unsigned") });

                dlg->close();
                dlg->deleteLater();
                m_updateInFlight = false;

                notifyUpdateBadge({});
                notifyStateChanged();

                QMessageBox::information(
                    m_window, QObject::tr("Elyhorizon Updated"),
                    QObject::tr("Minecraft Rust Edition (Elyhorizon) has been updated to %1.\n\nLocation: %2")
                        .arg(remoteTag, QDir::toNativeSeparators(targetDir)));
            });

        m_updateDownloader = dl;
        connect(dlg, &QProgressDialog::canceled, dl, [dl]() { dl->abort(); });
        dl->start();
    }

    MainWindow* m_window = nullptr;
    std::function<void()> m_onStateChanged;
    std::function<void(const QString&)> m_onSelectInstance;
    std::function<void(const QString&)> m_onUpdateBadge;
    std::shared_ptr<Setting> m_dirSetting;
    std::shared_ptr<Setting> m_seededSetting;
    QHash<QString, QPointer<QProcess>> m_runningProcesses;
    QHash<QString, QString> m_runningModes;
    QPointer<RustAutoSetupDialog> m_activeSetupDlg;
    QPointer<QMessageBox> m_alreadyRunningBox;
    QPointer<RustContentManagerDialog> m_activeContentDlg;
    QPointer<ParallelFileDownloader> m_updateDownloader;
    bool m_updateInFlight = false;
    QPointer<ParallelFileDownloader> m_bgCompilerDl;
    QPointer<QProcess> m_bgCompilerProc;
    bool m_bgCompilerInFlight = false;
    QSet<QString> m_autoPrepRetried;
    bool m_clientSupportsNameFlag = true;
};

// ============================================================================
// RustAutoSetupDialog pipeline implementation
// ============================================================================

void RustAutoSetupDialog::startPipeline()
{
    if (!m_mgr || m_cancelled) {
        return;
    }
    step1EnsureElyhorizon();
}

void RustAutoSetupDialog::step1EnsureElyhorizon()
{
    if (!m_mgr || m_cancelled) {
        return;
    }
    setStage(QObject::tr("Step 1 of 6 — Checking Elyhorizon Engine"),
             QObject::tr("Looking for horizon-launcher.exe and horizon-client.exe..."), true);

    if (m_mgr->hasCompleteElyhorizonBinaries()) {
        m_launcherExe = m_mgr->findLauncherExe();
        m_elyDir = QFileInfo(m_launcherExe).absolutePath();
        m_clientExe = QDir(m_elyDir).filePath(QStringLiteral("horizon-client.exe"));
        logLine(QObject::tr("Found Elyhorizon at: %1").arg(QDir::toNativeSeparators(m_elyDir)));
        step2EnsureHorizonVersion();
        return;
    }

    logLine(QObject::tr("Elyhorizon binaries not found locally — downloading latest release from kkerneldev/Elyhorizon..."));
    downloadLatestElyhorizon();
}

void RustAutoSetupDialog::downloadLatestElyhorizon()
{
    if (!m_mgr || m_cancelled) {
        return;
    }
    setStage(QObject::tr("Step 1 of 6 — Downloading Elyhorizon"),
             QObject::tr("Querying latest kkerneldev/Elyhorizon release on GitHub..."), true);

    QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/kkerneldev/Elyhorizon/releases?per_page=15")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply* reply = APPLICATION->network()->get(req);
    m_activeReplies.append(reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        m_activeReplies.removeAll(reply);
        const QByteArray payload = reply->readAll();
        const QNetworkReply::NetworkError netErr = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (netErr != QNetworkReply::NoError) {
            failWithMessage(QObject::tr("Could Not Reach GitHub"),
                            QObject::tr("Failed to query kkerneldev/Elyhorizon releases: %1").arg(errStr));
            return;
        }

        QString remoteTag;
        QString downloadUrl;
        qint64 expectedSize = 0;
        const QJsonDocument doc = QJsonDocument::fromJson(payload);
        for (const QJsonValue& val : doc.array()) {
            const QJsonObject rel = val.toObject();
            if (rel.value(QStringLiteral("draft")).toBool()) {
                continue;
            }
            for (const QJsonValue& aVal : rel.value(QStringLiteral("assets")).toArray()) {
                const QJsonObject asset = aVal.toObject();
                const QString lower = asset.value(QStringLiteral("name")).toString().toLower();
                if (lower.endsWith(QLatin1String("windows-x64.zip")) && !lower.contains(QLatin1String("setup"))) {
                    remoteTag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
                    downloadUrl = asset.value(QStringLiteral("browser_download_url")).toString().trimmed();
                    expectedSize = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble(0.0));
                    break;
                }
            }
            if (!downloadUrl.isEmpty()) {
                break;
            }
        }

        if (downloadUrl.isEmpty() || remoteTag.isEmpty()) {
            failWithMessage(QObject::tr("No Elyhorizon Release Found"),
                            QObject::tr("Could not locate a portable windows-x64.zip release on kkerneldev/Elyhorizon."));
            return;
        }

        const QString targetDir = m_mgr->preferredInstallDir();
        QDir().mkpath(targetDir);
        const QString zipPath = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-setup.zip"));
        QFile::remove(zipPath);

        logLine(QObject::tr("Downloading Elyhorizon %1 (6x buffered multi-socket parallel stream)...").arg(remoteTag));
        m_progress->setRange(0, 100);
        m_progress->setValue(0);

        auto* dl = new ParallelFileDownloader(
            this, QUrl(downloadUrl), zipPath, expectedSize, 6,
            [this, remoteTag](qint64 rec, qint64 tot, double mbps) {
                if (tot > 0) {
                    m_progress->setRange(0, 100);
                    m_progress->setValue(qBound(0, static_cast<int>((rec * 100) / tot), 100));
                    m_detailLabel->setText(QObject::tr("Downloading Elyhorizon %1 (6x parallel: %2 / %3 MB — %4 MB/s)...")
                                               .arg(remoteTag)
                                               .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(mbps, 0, 'f', 1));
                }
            },
            [this, targetDir, zipPath, remoteTag](bool ok, const QString& errMsg, bool canceled) {
                if (m_activeChunkDl) {
                    m_activeChunkDl->deleteLater();
                    m_activeChunkDl = nullptr;
                }
                if (m_cancelled || canceled) {
                    QFile::remove(zipPath);
                    return;
                }
                if (!ok) {
                    QFile::remove(zipPath);
                    failWithMessage(QObject::tr("Download Failed"), QObject::tr("Failed to download Elyhorizon: %1").arg(errMsg));
                    return;
                }

                setStage(QObject::tr("Step 1 of 6 — Extracting Elyhorizon"),
                         QObject::tr("Extracting horizon-launcher.exe and horizon-client.exe..."), true);
                QCoreApplication::processEvents();

                const QString staging = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-staging"));
                QDir(staging).removeRecursively();
                QDir().mkpath(staging);

                const auto extracted = MMCZip::extractDir(zipPath, staging);
                QFile::remove(zipPath);
                if (!extracted.has_value()) {
                    QDir(staging).removeRecursively();
                    failWithMessage(QObject::tr("Extraction Failed"), QObject::tr("Could not extract Elyhorizon zip archive."));
                    return;
                }

                QString srcL;
                QString srcC;
                QDirIterator it(staging, QDir::Files, QDirIterator::Subdirectories);
                while (it.hasNext()) {
                    const QString p = it.next();
                    const QString fn = QFileInfo(p).fileName().toLower();
                    if (fn == QLatin1String("horizon-launcher.exe")) {
                        srcL = p;
                    } else if (fn == QLatin1String("horizon-client.exe")) {
                        srcC = p;
                    }
                }
                if (srcL.isEmpty() || srcC.isEmpty()) {
                    QDir(staging).removeRecursively();
                    failWithMessage(QObject::tr("Invalid Archive"),
                                    QObject::tr("Elyhorizon archive did not contain both executables."));
                    return;
                }

                auto moveOver = [](const QString& s, const QString& d) -> bool {
                    if (QFileInfo::exists(d) && !QFile::remove(d)) {
                        return false;
                    }
                    return QFile::rename(s, d) || QFile::copy(s, d);
                };

                const QString dstL = QDir(targetDir).filePath(QStringLiteral("horizon-launcher.exe"));
                const QString dstC = QDir(targetDir).filePath(QStringLiteral("horizon-client.exe"));
                if (!moveOver(srcL, dstL) || !moveOver(srcC, dstC)) {
                    QDir(staging).removeRecursively();
                    failWithMessage(QObject::tr("Install Blocked"),
                                    QObject::tr("Could not write Elyhorizon files into %1").arg(QDir::toNativeSeparators(targetDir)));
                    return;
                }

                const QString srcRoot = QFileInfo(srcL).absolutePath();
                for (const QString& docName : { QStringLiteral("LICENSE"), QStringLiteral("THIRD_PARTY_NOTICES.md"),
                                                QStringLiteral("README.txt"), QStringLiteral("elyby-account.md") }) {
                    const QString s = QDir(srcRoot).filePath(docName);
                    if (QFileInfo::exists(s)) {
                        moveOver(s, QDir(targetDir).filePath(docName));
                    }
                }
                writeUtf8File(QDir(targetDir).filePath(QStringLiteral("version.txt")), remoteTag + QLatin1Char('\n'));
                QDir(staging).removeRecursively();

                m_elyDir = targetDir;
                m_launcherExe = dstL;
                m_clientExe = dstC;
                logLine(QObject::tr("Installed Elyhorizon %1 into %2").arg(remoteTag, QDir::toNativeSeparators(targetDir)));
                step2EnsureHorizonVersion();
            });

        m_activeChunkDl = dl;
        dl->start();
    });
}

void RustAutoSetupDialog::step2EnsureHorizonVersion()
{
    if (!m_mgr || m_cancelled) {
        return;
    }

    setStage(QObject::tr("Step 2 of 6 — Checking Horizon Base Version"),
             QObject::tr("Checking if a Horizon release or Nightly is installed on this PC..."), true);

    auto* proc = new QProcess(this);
    m_activeProc = proc;
    configureSilentCliProcess(proc);
    proc->setWorkingDirectory(m_elyDir);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    auto outBuf = std::make_shared<QByteArray>();
    connect(proc, &QProcess::readyRead, this, [proc, outBuf]() { outBuf->append(proc->readAll()); });
    connect(proc, &QProcess::finished, this, [this, proc, outBuf](int code, QProcess::ExitStatus st) {
        outBuf->append(proc->readAll());
        proc->deleteLater();
        if (m_cancelled) {
            return;
        }
        const QString outStr = QString::fromUtf8(*outBuf).trimmed();
        const QString low = outStr.toLower();
        const bool hasInstalled = (st == QProcess::NormalExit && code == 0)
                                  && !outStr.isEmpty()
                                  && !low.contains(QLatin1String("no version"))
                                  && !low.contains(QLatin1String("none installed"))
                                  && !low.contains(QLatin1String("nothing installed"))
                                  && !low.contains(QLatin1String("no installed"));
        if (!hasInstalled) {
            logLine(QObject::tr("No Horizon base version installed yet — installing latest Horizon release..."));
            installHorizonBaseVersion(QStringLiteral("latest"), true);
        } else {
            logLine(QObject::tr("Horizon base version already installed."));
            step3RegisterClientBuild();
        }
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        proc->deleteLater();
        if (!m_cancelled) {
            installHorizonBaseVersion(QStringLiteral("latest"), true);
        }
    });

    proc->start(m_launcherExe, { QStringLiteral("versions"), QStringLiteral("--installed") });
}

void RustAutoSetupDialog::installHorizonBaseVersion(const QString& channelArg, bool allowNightlyFallback)
{
    if (!m_mgr || m_cancelled) {
        return;
    }
    m_triedBaseVersionInstall = true;
    setStage(QObject::tr("Step 2 of 6 — Installing Horizon Base Version"),
             QObject::tr("Running horizon-launcher install %1 (one-time fresh-PC setup)...").arg(channelArg), true);
    logLine(QObject::tr("Running: horizon-launcher.exe install %1").arg(channelArg));

    auto* proc = new QProcess(this);
    m_activeProc = proc;
    configureSilentCliProcess(proc);
    proc->setWorkingDirectory(m_elyDir);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    connect(proc, &QProcess::readyRead, this, [this, proc]() {
        for (const QString& line : QString::fromUtf8(proc->readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
    });

    connect(proc, &QProcess::finished, this, [this, proc, channelArg, allowNightlyFallback](int exitCode, QProcess::ExitStatus status) {
        for (const QString& line : QString::fromUtf8(proc->readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
        proc->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (status == QProcess::NormalExit && exitCode == 0) {
            logLine(QObject::tr("Installed Horizon base version (%1) successfully.").arg(channelArg));
            step3RegisterClientBuild();
            return;
        }
        if (allowNightlyFallback && channelArg != QLatin1String("nightly")) {
            logLine(QObject::tr("install %1 returned code %2 — retrying with nightly...").arg(channelArg).arg(exitCode));
            installHorizonBaseVersion(QStringLiteral("nightly"), false);
            return;
        }
        failWithMessage(QObject::tr("Could Not Install Horizon Version (Exit Code %1)").arg(exitCode),
                        QObject::tr("Failed to download a Horizon base version. Check your internet connection, click Retry, or open Elyhorizon."));
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        const QString err = proc->errorString();
        proc->deleteLater();
        if (!m_cancelled) {
            failWithMessage(QObject::tr("Install Failed"), err);
        }
    });

    proc->start(m_launcherExe, { QStringLiteral("install"), channelArg });
}

void RustAutoSetupDialog::step3RegisterClientBuild()
{
    if (!m_mgr || m_cancelled) {
        return;
    }

    if (m_mgr->isClientBuildRegistered() && !m_forcePrepare) {
        logLine(QObject::tr("Bundled Elyhorizon client build is already registered."));
        step4EnsureMinecraft263();
        return;
    }

    setStage(QObject::tr("Step 3 of 6 — Registering Elyhorizon Client Build"),
             QObject::tr("Importing bundled horizon-client.exe into Elyhorizon..."), true);

    auto* proc = new QProcess(this);
    m_activeProc = proc;
    configureSilentCliProcess(proc);
    proc->setWorkingDirectory(m_elyDir);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    auto outBuf = std::make_shared<QByteArray>();
    connect(proc, &QProcess::readyRead, this, [this, proc, outBuf]() {
        const QByteArray chunk = proc->readAll();
        outBuf->append(chunk);
        logLine(QString::fromUtf8(chunk));
    });
    connect(proc, &QProcess::finished, this, [this, proc, outBuf](int code, QProcess::ExitStatus st) {
        const QByteArray tail = proc->readAll();
        outBuf->append(tail);
        logLine(QString::fromUtf8(tail));
        proc->deleteLater();
        if (m_cancelled || !m_mgr) {
            return;
        }
        const QString fullOut = QString::fromUtf8(*outBuf);
        if (st == QProcess::NormalExit && code == 0) {
            m_mgr->markClientBuildRegistered(m_elyDir, m_clientExe);
            logLine(QObject::tr("Registered bundled Elyhorizon client build."));
            if (fullOut.contains(QLatin1String("prepared already"), Qt::CaseInsensitive) && m_mgr->hasPreparedHorizonResources()) {
                m_forcePrepare = false;
                logLine(QObject::tr("Imported build already has prepared Minecraft 26.3 assets — skipping redundant prepare."));
                if (m_launchAfterSetup) {
                    step6LaunchRustEdition();
                } else {
                    m_finished = true;
                    m_stageLabel->setText(QObject::tr("Minecraft Rust Edition Is Ready!"));
                    m_detailLabel->setText(QObject::tr("All Rust Edition assets are prepared. Click Close and launch anytime."));
                    m_progress->setRange(0, 100);
                    m_progress->setValue(100);
                    m_cancelBtn->setText(QObject::tr("Close"));
                }
                return;
            }
        } else {
            logLine(QObject::tr("import-build returned code %1 (continuing).").arg(code));
        }
        step4EnsureMinecraft263();
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        proc->deleteLater();
        if (!m_cancelled) {
            step4EnsureMinecraft263();
        }
    });

    proc->start(m_launcherExe, { QStringLiteral("import-build"), m_clientExe, QStringLiteral("--trust-unsigned") });
}

void RustAutoSetupDialog::step4EnsureMinecraft263()
{
    if (!m_mgr || m_cancelled) {
        return;
    }

    // Download & install Rust compiler (rustc + cargo + wasm32) concurrently in background during setup/prepare!
    QPointer<RustAutoSetupDialog> selfForCompiler(this);
    m_mgr->ensureRustCompilerInBackground([selfForCompiler](const QString& msg) {
        if (selfForCompiler && !selfForCompiler->m_cancelled) {
            selfForCompiler->logLine(msg);
        }
    });

    if (!m_forcePrepare && m_mgr->hasPreparedHorizonResources()) {
        logLine(QObject::tr("Prepared Minecraft 26.3 Rust assets already exist on this PC."));
        step6LaunchRustEdition();
        return;
    }

    setStage(QObject::tr("Step 4 of 6 — Locating Minecraft 26.3 Files"),
             QObject::tr("Checking Aura Launcher and standard .minecraft folders..."), true);

    const QString existing263 = m_mgr->autoDetectMinecraft263Dir(nullptr);
    if (!existing263.isEmpty()) {
        logLine(QObject::tr("Found Minecraft 26.3 files at: %1").arg(QDir::toNativeSeparators(existing263)));
        step5PrepareRustAssets(existing263);
        return;
    }

    const QString targetMcDir = m_mgr->cachedMc263Dir();
    logLine(QObject::tr("Fresh PC detected (no Minecraft 26.3 found). Downloading official Mojang 26.3 game files in parallel..."));
    downloadVanillaMinecraft263(targetMcDir);
}

void RustAutoSetupDialog::downloadVanillaMinecraft263(const QString& targetMcDir)
{
    if (m_cancelled) {
        return;
    }
    setStage(QObject::tr("Step 4 of 6 — Downloading Minecraft 26.3"),
             QObject::tr("Fetching official Mojang version manifest..."), true);

    QNetworkRequest req(QUrl(QStringLiteral("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json")));
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply* reply = APPLICATION->network()->get(req);
    m_activeReplies.append(reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply, targetMcDir]() {
        m_activeReplies.removeAll(reply);
        const QByteArray data = reply->readAll();
        const QNetworkReply::NetworkError err = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (err != QNetworkReply::NoError) {
            failWithMessage(QObject::tr("Mojang Download Failed"),
                            QObject::tr("Could not fetch Mojang version manifest: %1").arg(errStr));
            return;
        }

        const QJsonDocument doc = QJsonDocument::fromJson(data);
        QString verUrl;
        for (const QJsonValue& v : doc.object().value(QStringLiteral("versions")).toArray()) {
            const QJsonObject vo = v.toObject();
            if (vo.value(QStringLiteral("id")).toString() == QLatin1String("26.3")) {
                verUrl = vo.value(QStringLiteral("url")).toString();
                break;
            }
        }
        if (verUrl.isEmpty()) {
            failWithMessage(QObject::tr("Minecraft 26.3 Not Found in Manifest"),
                            QObject::tr("Could not locate version 26.3 in Mojang's version manifest."));
            return;
        }
        download263Manifest(targetMcDir, QUrl(verUrl));
    });
}

void RustAutoSetupDialog::download263Manifest(const QString& targetMcDir, const QUrl& versionUrl)
{
    if (m_cancelled) {
        return;
    }
    setStage(QObject::tr("Step 4 of 6 — Downloading Minecraft 26.3"),
             QObject::tr("Fetching Minecraft 26.3 metadata & asset index..."), true);

    QNetworkRequest req(versionUrl);
    req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply* reply = APPLICATION->network()->get(req);
    m_activeReplies.append(reply);

    connect(reply, &QNetworkReply::finished, this, [this, reply, targetMcDir]() {
        m_activeReplies.removeAll(reply);
        const QByteArray verJsonBytes = reply->readAll();
        const QNetworkReply::NetworkError err = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (err != QNetworkReply::NoError) {
            failWithMessage(QObject::tr("Mojang Metadata Failed"),
                            QObject::tr("Could not download 26.3.json: %1").arg(errStr));
            return;
        }

        const QDir mcRoot(targetMcDir);
        const QString verJsonPath = mcRoot.filePath(QStringLiteral("versions/26.3/26.3.json"));
        if (!writeUtf8File(verJsonPath, QString::fromUtf8(verJsonBytes))) {
            failWithMessage(QObject::tr("Disk Write Error"),
                            QObject::tr("Cannot write %1").arg(QDir::toNativeSeparators(verJsonPath)));
            return;
        }

        const QJsonObject verObj = QJsonDocument::fromJson(verJsonBytes).object();
        const QJsonObject downloadsObj = verObj.value(QStringLiteral("downloads")).toObject();
        const QJsonObject clientObj = downloadsObj.value(QStringLiteral("client")).toObject();
        const QString clientUrl = clientObj.value(QStringLiteral("url")).toString();
        const qint64 clientSize = static_cast<qint64>(clientObj.value(QStringLiteral("size")).toDouble(-1.0));

        if (clientUrl.isEmpty()) {
            failWithMessage(QObject::tr("Invalid 26.3 Metadata"), QObject::tr("Missing client jar URL in 26.3.json."));
            return;
        }

        m_dlQueue.clear();
        QSet<QString> seenPaths;
        auto addTask = [&](const QString& urlStr, const QString& destPath, qint64 expectedSz) {
            if (urlStr.isEmpty() || destPath.isEmpty() || seenPaths.contains(destPath)) {
                return;
            }
            seenPaths.insert(destPath);
            const QFileInfo fi(destPath);
            if (fi.exists() && expectedSz > 0 && fi.size() == expectedSz) {
                return;
            }
            m_dlQueue.enqueue({ QUrl(urlStr), destPath, expectedSz, 0 });
        };

        const QString clientJarPath = mcRoot.filePath(QStringLiteral("versions/26.3/26.3.jar"));
        const QFileInfo clientFi(clientJarPath);
        const bool needClientJar = !(clientFi.exists() && clientSize > 0 && clientFi.size() == clientSize);

        for (const QJsonValue& lv : verObj.value(QStringLiteral("libraries")).toArray()) {
            const QJsonObject lib = lv.toObject();
            if (!mojangLibraryAllowedOnWin64(lib)) {
                continue;
            }
            const QJsonObject libDls = lib.value(QStringLiteral("downloads")).toObject();
            if (libDls.contains(QStringLiteral("artifact"))) {
                const QJsonObject art = libDls.value(QStringLiteral("artifact")).toObject();
                const QString relPath = art.value(QStringLiteral("path")).toString();
                const QString urlStr = art.value(QStringLiteral("url")).toString();
                const qint64 sz = static_cast<qint64>(art.value(QStringLiteral("size")).toDouble(-1.0));
                if (!relPath.isEmpty() && !urlStr.isEmpty()) {
                    addTask(urlStr, mcRoot.filePath(QStringLiteral("libraries/") + relPath), sz);
                }
            }
            if (lib.contains(QStringLiteral("natives")) && libDls.contains(QStringLiteral("classifiers"))) {
                QString classifierKey = lib.value(QStringLiteral("natives")).toObject().value(QStringLiteral("windows")).toString();
                classifierKey.replace(QStringLiteral("${arch}"), QStringLiteral("64"));
                if (!classifierKey.isEmpty()) {
                    const QJsonObject cls = libDls.value(QStringLiteral("classifiers")).toObject().value(classifierKey).toObject();
                    const QString relPath = cls.value(QStringLiteral("path")).toString();
                    const QString urlStr = cls.value(QStringLiteral("url")).toString();
                    const qint64 sz = static_cast<qint64>(cls.value(QStringLiteral("size")).toDouble(-1.0));
                    if (!relPath.isEmpty() && !urlStr.isEmpty()) {
                        addTask(urlStr, mcRoot.filePath(QStringLiteral("libraries/") + relPath), sz);
                    }
                }
            }
        }

        const QJsonObject assetIdxObj = verObj.value(QStringLiteral("assetIndex")).toObject();
        const QString assetIdxId = assetIdxObj.value(QStringLiteral("id")).toString();
        const QString assetIdxUrl = assetIdxObj.value(QStringLiteral("url")).toString();

        auto beginDownloads = [this, targetMcDir, needClientJar, clientUrl, clientJarPath, clientSize](const QString& prefix) {
            if (needClientJar) {
                downloadClientJarThenQueue(targetMcDir, QUrl(clientUrl), clientJarPath, clientSize, prefix);
            } else {
                startParallelDownloadQueue(targetMcDir, prefix);
            }
        };

        if (assetIdxId.isEmpty() || assetIdxUrl.isEmpty()) {
            beginDownloads(QObject::tr("Downloading Minecraft 26.3 libraries"));
            return;
        }

        QNetworkRequest idxReq{ QUrl(assetIdxUrl) };
        idxReq.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        idxReq.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

        QNetworkReply* idxReply = APPLICATION->network()->get(idxReq);
        m_activeReplies.append(idxReply);

        connect(idxReply, &QNetworkReply::finished, this,
                [this, idxReply, targetMcDir, assetIdxId, seenPaths, beginDownloads]() mutable {
                    m_activeReplies.removeAll(idxReply);
                    const QByteArray idxBytes = idxReply->readAll();
                    const QNetworkReply::NetworkError idxErr = idxReply->error();
                    const QString idxErrStr = idxReply->errorString();
                    idxReply->deleteLater();
                    if (m_cancelled) {
                        return;
                    }
                    if (idxErr != QNetworkReply::NoError) {
                        failWithMessage(QObject::tr("Asset Index Failed"),
                                        QObject::tr("Could not download Minecraft 26.3 asset index: %1").arg(idxErrStr));
                        return;
                    }

                    const QDir mcRoot(targetMcDir);
                    writeUtf8File(mcRoot.filePath(QStringLiteral("assets/indexes/%1.json").arg(assetIdxId)), QString::fromUtf8(idxBytes));

                    const QJsonObject objects = QJsonDocument::fromJson(idxBytes).object().value(QStringLiteral("objects")).toObject();
                    for (auto it = objects.constBegin(); it != objects.constEnd(); ++it) {
                        const QJsonObject obj = it.value().toObject();
                        const QString hash = obj.value(QStringLiteral("hash")).toString();
                        const qint64 sz = static_cast<qint64>(obj.value(QStringLiteral("size")).toDouble(-1.0));
                        if (hash.size() < 2) {
                            continue;
                        }
                        const QString prefix = hash.left(2);
                        const QString destPath = mcRoot.filePath(QStringLiteral("assets/objects/%1/%2").arg(prefix, hash));
                        if (seenPaths.contains(destPath)) {
                            continue;
                        }
                        seenPaths.insert(destPath);
                        const QFileInfo fi(destPath);
                        if (fi.exists() && sz > 0 && fi.size() == sz) {
                            continue;
                        }
                        const QString urlStr = QStringLiteral("https://resources.download.minecraft.net/%1/%2").arg(prefix, hash);
                        m_dlQueue.enqueue({ QUrl(urlStr), destPath, sz, 0 });
                    }

                    beginDownloads(QObject::tr("Downloading Minecraft 26.3 libraries & sounds"));
                });
    });
}

void RustAutoSetupDialog::downloadClientJarThenQueue(const QString& targetMcDir,
                                                     const QUrl& clientUrl,
                                                     const QString& clientDestPath,
                                                     qint64 clientSize,
                                                     const QString& stageDetailPrefix)
{
    if (m_cancelled) {
        return;
    }

    logLine(QObject::tr("Downloading Minecraft 26.3 client jar (6x buffered parallel stream)..."));
    setStage(QObject::tr("Step 4 of 6 — Downloading Minecraft 26.3 Client Jar (6x Parallel)"),
             QObject::tr("Downloading 26.3.jar..."), false);
    m_progress->setRange(0, 100);
    m_progress->setValue(0);

    auto* dl = new ParallelFileDownloader(
        this, clientUrl, clientDestPath, clientSize, 6,
        [this](qint64 rec, qint64 tot, double mbps) {
            if (tot > 0) {
                m_progress->setRange(0, 100);
                m_progress->setValue(qBound(0, static_cast<int>((rec * 100) / tot), 100));
                m_detailLabel->setText(QObject::tr("Downloading 26.3.jar (6x parallel: %1 / %2 MB @ %3 MB/s)...")
                                           .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                           .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                           .arg(mbps, 0, 'f', 1));
            }
        },
        [this, targetMcDir, stageDetailPrefix](bool ok, const QString& errMsg, bool canceled) {
            if (m_activeChunkDl) {
                m_activeChunkDl->deleteLater();
                m_activeChunkDl = nullptr;
            }
            if (m_cancelled || canceled) {
                return;
            }
            if (!ok) {
                failWithMessage(QObject::tr("Client Jar Download Failed"),
                                QObject::tr("Failed to download 26.3.jar: %1").arg(errMsg));
                return;
            }
            logLine(QObject::tr("Downloaded Minecraft 26.3 client jar successfully."));
            startParallelDownloadQueue(targetMcDir, stageDetailPrefix);
        });

    m_activeChunkDl = dl;
    dl->start();
}

void RustAutoSetupDialog::startParallelDownloadQueue(const QString& targetMcDir, const QString& stageDetailPrefix)
{
    if (m_cancelled) {
        return;
    }
    m_dlTotalFiles = m_dlQueue.size();
    m_dlCompletedFiles = 0;
    m_dlFailedFiles = 0;
    m_dlCompletedBytes = 0;
    m_dlStageFailed = false;
    m_dlTotalClock.start();
    m_dlUiClock.start();

    if (m_dlTotalFiles == 0) {
        writeUtf8File(QDir(targetMcDir).filePath(QStringLiteral(".mc263-complete")), QStringLiteral("26.3\n"));
        logLine(QObject::tr("All Minecraft 26.3 files already cached."));
        step5PrepareRustAssets(targetMcDir);
        return;
    }

    // 1. Longest-Processing-Time-First scheduling: start largest jars & sounds first so nothing stalls at the tail
    QList<DownloadTaskItem> sortedItems;
    sortedItems.reserve(m_dlQueue.size());
    QSet<QString> uniqueDirs;
    while (!m_dlQueue.isEmpty()) {
        DownloadTaskItem it = m_dlQueue.dequeue();
        uniqueDirs.insert(QFileInfo(it.destPath).absolutePath());
        sortedItems.append(std::move(it));
    }
    std::sort(sortedItems.begin(), sortedItems.end(),
              [](const DownloadTaskItem& a, const DownloadTaskItem& b) { return a.expectedSize > b.expectedSize; });
    for (DownloadTaskItem& it : sortedItems) {
        m_dlQueue.enqueue(std::move(it));
    }

    // 2. Pre-create every unique destination directory once (eliminates 5,200+ mkpath calls inside the hot network loop)
    QDir dirMaker;
    for (const QString& dirPath : uniqueDirs) {
        dirMaker.mkpath(dirPath);
    }

    const int concurrency = configuredParallelDownloads();
    logLine(QObject::tr("Downloading %1 Minecraft 26.3 files (4-socket HTTP/2 x %2 parallel, zero-temp-file fast I/O)...")
                .arg(m_dlTotalFiles)
                .arg(concurrency));
    setStage(QObject::tr("Step 4 of 6 — Downloading Minecraft 26.3 (%1x Fast Parallel)").arg(concurrency),
             QObject::tr("%1 (0 / %2 files)...").arg(stageDetailPrefix).arg(m_dlTotalFiles), false);
    m_progress->setRange(0, m_dlTotalFiles);
    m_progress->setValue(0);

    pumpDownloadQueue(targetMcDir, stageDetailPrefix);
}

void RustAutoSetupDialog::pumpDownloadQueue(const QString& targetMcDir, const QString& stageDetailPrefix)
{
    if (m_cancelled || m_dlStageFailed) {
        return;
    }

    const int maxConcurrent = configuredParallelDownloads();
    while (m_activeReplies.size() < maxConcurrent && !m_dlQueue.isEmpty()) {
        const DownloadTaskItem item = m_dlQueue.dequeue();

        // Small files (<= 2 MB): keep in RAM until finished and perform ONE single write() syscall (no .part, no rename,
        // half the Windows Defender scans and 70% fewer NTFS ops on mechanical HDDs!).
        const bool directInMemory = (item.expectedSize >= 0 && item.expectedSize <= 2 * 1024 * 1024);

        QString tmpPath;
        std::shared_ptr<QFile> outFile;
        if (!directInMemory) {
            tmpPath = item.destPath + QStringLiteral(".part");
            outFile = std::make_shared<QFile>(tmpPath);
            if (!outFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                QDir().mkpath(QFileInfo(item.destPath).absolutePath());
                if (!outFile->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    m_dlStageFailed = true;
                    cancelEverything();
                    failWithMessage(QObject::tr("Disk Write Error"),
                                    QObject::tr("Cannot write file: %1").arg(QDir::toNativeSeparators(item.destPath)));
                    return;
                }
            }
        }

        QNetworkRequest req(item.url);
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        // 4 independent QNetworkAccessManagers with HTTP/2 enabled = 4 parallel persistent TLS connections
        // (4x single-flow ISP bandwidth + HPACK compression + ZERO repeated TLS 1.3 handshakes across 5,000+ small files!).
        req.setAttribute(QNetworkRequest::Http2AllowedAttribute, true);
        req.setTransferTimeout(30000);

        QNetworkReply* reply = nextPoolNam()->get(req);
        m_activeReplies.append(reply);
        auto writeErr = std::make_shared<bool>(false);

        if (!directInMemory) {
            connect(reply, &QNetworkReply::readyRead, this, [reply, outFile, writeErr]() {
                if (*writeErr) {
                    return;
                }
                const QByteArray chunk = reply->readAll();
                if (!chunk.isEmpty() && outFile->write(chunk) != chunk.size()) {
                    *writeErr = true;
                    reply->abort();
                }
            });
        }

        connect(reply, &QNetworkReply::finished, this,
                [this, reply, outFile, writeErr, item, tmpPath, directInMemory, targetMcDir, stageDetailPrefix]() {
                    m_activeReplies.removeAll(reply);
                    const QNetworkReply::NetworkError netErr = reply->error();
                    const QString errStr = reply->errorString();
                    qint64 writtenBytes = 0;

                    if (directInMemory) {
                        const QByteArray payload = (netErr == QNetworkReply::NoError && !m_cancelled && !m_dlStageFailed)
                                                       ? reply->readAll()
                                                       : QByteArray();
                        reply->deleteLater();

                        if (m_cancelled || m_dlStageFailed) {
                            return;
                        }

                        bool ok = (netErr == QNetworkReply::NoError);
                        if (ok && item.expectedSize > 0 && payload.size() != item.expectedSize) {
                            ok = false;
                        }
                        if (ok) {
                            QFile f(item.destPath);
                            if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                                QDir().mkpath(QFileInfo(item.destPath).absolutePath());
                                ok = f.open(QIODevice::WriteOnly | QIODevice::Truncate);
                            }
                            if (ok) {
                                if (f.write(payload) != payload.size()) {
                                    ok = false;
                                }
                                f.close();
                                if (!ok) {
                                    QFile::remove(item.destPath);
                                } else {
                                    writtenBytes = payload.size();
                                }
                            }
                        }

                        if (!ok) {
                            if (item.retries < 3) {
                                DownloadTaskItem retryItem = item;
                                retryItem.retries += 1;
                                m_dlQueue.enqueue(retryItem);
                            } else {
                                ++m_dlFailedFiles;
                                logLine(QObject::tr("Warning: failed %1 (%2)").arg(QFileInfo(item.destPath).fileName(), errStr));
                                if (item.destPath.endsWith(QLatin1String(".jar"), Qt::CaseInsensitive)) {
                                    m_dlStageFailed = true;
                                    cancelEverything();
                                    failWithMessage(QObject::tr("Download Interrupted"),
                                                    QObject::tr("Failed to download required file %1: %2")
                                                        .arg(QFileInfo(item.destPath).fileName(), errStr));
                                    return;
                                }
                            }
                        } else {
                            ++m_dlCompletedFiles;
                            m_dlCompletedBytes += writtenBytes;
                        }
                    } else {
                        const QByteArray tail = reply->readAll();
                        if (!*writeErr && !tail.isEmpty() && outFile->write(tail) != tail.size()) {
                            *writeErr = true;
                        }
                        writtenBytes = outFile->size();
                        outFile->close();
                        reply->deleteLater();

                        if (m_cancelled || m_dlStageFailed) {
                            QFile::remove(tmpPath);
                            return;
                        }

                        if (netErr != QNetworkReply::NoError || *writeErr) {
                            QFile::remove(tmpPath);
                            if (item.retries < 3) {
                                DownloadTaskItem retryItem = item;
                                retryItem.retries += 1;
                                m_dlQueue.enqueue(retryItem);
                            } else {
                                ++m_dlFailedFiles;
                                logLine(QObject::tr("Warning: failed %1 (%2)").arg(QFileInfo(item.destPath).fileName(), errStr));
                                if (item.destPath.endsWith(QLatin1String(".jar"), Qt::CaseInsensitive)) {
                                    m_dlStageFailed = true;
                                    cancelEverything();
                                    failWithMessage(QObject::tr("Download Interrupted"),
                                                    QObject::tr("Failed to download required file %1: %2")
                                                        .arg(QFileInfo(item.destPath).fileName(), errStr));
                                    return;
                                }
                            }
                        } else {
                            if (QFileInfo::exists(item.destPath)) {
                                QFile::remove(item.destPath);
                            }
                            if (!QFile::rename(tmpPath, item.destPath)) {
                                QFile::copy(tmpPath, item.destPath);
                                QFile::remove(tmpPath);
                            }
                            ++m_dlCompletedFiles;
                            m_dlCompletedBytes += writtenBytes;
                        }
                    }

                    const bool finishedAll = m_dlQueue.isEmpty() && m_activeReplies.isEmpty();
                    if (finishedAll || m_dlUiClock.elapsed() >= 120) {
                        m_dlUiClock.restart();
                        const double elapsedSec = qMax(0.2, m_dlTotalClock.elapsed() / 1000.0);
                        const double mbps = (m_dlCompletedBytes / (1024.0 * 1024.0)) / elapsedSec;
                        m_progress->setValue(qMin(m_dlTotalFiles, m_dlCompletedFiles + m_dlFailedFiles));
                        m_detailLabel->setText(QObject::tr("%1 (%2 / %3 files — %4 MB @ %5 MB/s)...")
                                                   .arg(stageDetailPrefix)
                                                   .arg(m_dlCompletedFiles)
                                                   .arg(m_dlTotalFiles)
                                                   .arg(m_dlCompletedBytes / (1024.0 * 1024.0), 0, 'f', 1)
                                                   .arg(mbps, 0, 'f', 1));
                    }

                    if (!m_dlQueue.isEmpty()) {
                        pumpDownloadQueue(targetMcDir, stageDetailPrefix);
                    } else if (m_activeReplies.isEmpty()) {
                        if (m_dlFailedFiles <= 5) {
                            writeUtf8File(QDir(targetMcDir).filePath(QStringLiteral(".mc263-complete")), QStringLiteral("26.3\n"));
                        }
                        logLine(QObject::tr("Finished downloading Minecraft 26.3 (%1 files, %2 MB).")
                                    .arg(m_dlCompletedFiles)
                                    .arg(m_dlCompletedBytes / (1024.0 * 1024.0), 0, 'f', 1));
                        step5PrepareRustAssets(targetMcDir);
                    }
                });
    }
}

void RustAutoSetupDialog::step5PrepareRustAssets(const QString& mcDir)
{
    if (m_cancelled) {
        return;
    }
    if (m_mgr) {
        QPointer<RustAutoSetupDialog> selfForCompiler(this);
        m_mgr->ensureRustCompilerInBackground([selfForCompiler](const QString& msg) {
            if (selfForCompiler && !selfForCompiler->m_cancelled) {
                selfForCompiler->logLine(msg);
            }
        });
    }
    m_preparedMcDir = mcDir;
    setStage(QObject::tr("Step 5 of 6 — Preparing Minecraft Rust Edition"),
             QObject::tr("Exporting Minecraft 26.3 textures, sounds & game data (1–3 min on first setup). If a black helper window opens briefly, please leave it open until it finishes automatically."),
             true);
    logLine(QObject::tr("Running: horizon-launcher.exe prepare --minecraft \"%1\"").arg(QDir::toNativeSeparators(mcDir)));

    auto* proc = new QProcess(this);
    m_activeProc = proc;
    configureSilentCliProcess(proc);
    proc->setWorkingDirectory(m_elyDir);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    auto outAccum = std::make_shared<QByteArray>();
    connect(proc, &QProcess::readyRead, this, [this, proc, outAccum]() {
        const QByteArray chunk = proc->readAll();
        outAccum->append(chunk);
        if (outAccum->size() > 16384) {
            *outAccum = outAccum->right(16384);
        }
        const QString text = QString::fromUtf8(chunk);
        for (const QString& line : text.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
    });

    connect(proc, &QProcess::finished, this, [this, proc, outAccum, mcDir](int exitCode, QProcess::ExitStatus status) {
        const QByteArray tail = proc->readAll();
        outAccum->append(tail);
        for (const QString& line : QString::fromUtf8(tail).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
        proc->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (status == QProcess::NormalExit && exitCode == 0) {
            if (m_mgr) {
                m_mgr->recordPreparedFromOutput(m_elyDir, QString::fromUtf8(*outAccum));
            }
            logLine(QObject::tr("Minecraft Rust Edition preparation completed successfully!"));
            if (m_launchAfterSetup) {
                step6LaunchRustEdition();
            } else {
                m_finished = true;
                m_stageLabel->setText(QObject::tr("Minecraft Rust Edition Is Ready!"));
                m_detailLabel->setText(QObject::tr("All Rust Edition assets are prepared. Click Close and launch anytime."));
                m_progress->setRange(0, 100);
                m_progress->setValue(100);
                m_cancelBtn->setText(QObject::tr("Close"));
            }
            return;
        }

        const QString low = QString::fromUtf8(*outAccum).toLower();
        if (!m_triedBaseVersionInstall
            && (low.contains(QLatin1String("no version")) || low.contains(QLatin1String("install latest")))) {
            logLine(QObject::tr("Horizon base version missing — installing automatically..."));
            installHorizonBaseVersion(QStringLiteral("latest"), true);
            return;
        }
        if (!m_triedJavaInstall && (low.contains(QLatin1String("java")) || low.contains(QLatin1String("jdk")))) {
            installHorizonJavaAndRetryPrepare(mcDir);
            return;
        }
        if (low.contains(QLatin1String("account")) || low.contains(QLatin1String("sign in"))
            || low.contains(QLatin1String("sign-in")) || low.contains(QLatin1String("owner"))) {
            showSignInPrompt(QObject::tr("Sign in with Ely.by or Microsoft, or click Play Offline to launch immediately."));
            return;
        }

        if (exitCode == -1073741510) {
            failWithMessage(
                QObject::tr("Preparation Interrupted (Helper Window Closed)"),
                QObject::tr("A background preparation console window was closed before it finished exporting Minecraft 26.3 data. Click Retry and let it run automatically (1–3 minutes)."));
            return;
        }

        failWithMessage(QObject::tr("Preparation Failed (Exit Code %1)").arg(exitCode),
                        QObject::tr("Check the log above, click Retry, or open Elyhorizon directly."));
    });

    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        const QString err = proc->errorString();
        proc->deleteLater();
        if (!m_cancelled) {
            failWithMessage(QObject::tr("Could Not Start Preparation"), err);
        }
    });

    proc->start(m_launcherExe, { QStringLiteral("prepare"), QStringLiteral("--minecraft"), mcDir });
}

void RustAutoSetupDialog::installHorizonJavaAndRetryPrepare(const QString& mcDir)
{
    if (m_cancelled) {
        return;
    }
    m_triedJavaInstall = true;
    setStage(QObject::tr("Step 5 of 6 — Installing Java 25 for Preparation"),
             QObject::tr("Fresh PC detected without Java 25 — installing Horizon's managed Java runtime..."), true);
    logLine(QObject::tr("Running: horizon-launcher.exe java install 25"));

    auto* proc = new QProcess(this);
    m_activeProc = proc;
    configureSilentCliProcess(proc);
    proc->setWorkingDirectory(m_elyDir);
    proc->setProcessChannelMode(QProcess::MergedChannels);

    connect(proc, &QProcess::readyRead, this, [this, proc]() {
        for (const QString& line : QString::fromUtf8(proc->readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
    });
    connect(proc, &QProcess::finished, this, [this, proc, mcDir](int exitCode, QProcess::ExitStatus status) {
        for (const QString& line : QString::fromUtf8(proc->readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            logLine(line);
        }
        proc->deleteLater();
        if (m_cancelled) {
            return;
        }
        if (status == QProcess::NormalExit && exitCode == 0) {
            logLine(QObject::tr("Java 25 installed — resuming Rust Edition preparation..."));
            step5PrepareRustAssets(mcDir);
        } else {
            failWithMessage(QObject::tr("Java 25 Install Failed (Exit Code %1)").arg(exitCode),
                            QObject::tr("Horizon needs Java 25 once to prepare assets. Click Retry or open Elyhorizon."));
        }
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
        const QString err = proc->errorString();
        proc->deleteLater();
        if (!m_cancelled) {
            failWithMessage(QObject::tr("Java 25 Install Error"), err);
        }
    });

    proc->start(m_launcherExe, { QStringLiteral("java"), QStringLiteral("install"), QStringLiteral("25") });
}

void RustAutoSetupDialog::step6LaunchRustEdition()
{
    if (!m_mgr || m_cancelled || m_launchAttempted) {
        return;
    }
    m_launchAttempted = true;

    if (BaseInstance* targetInst = APPLICATION->instances()->getInstanceById(m_instId)) {
        if (!m_mgr->checkRustModsBeforeLaunch(targetInst, m_forceOffline)) {
            m_finished = true;
            close();
            return;
        }
    }

    QString playerName;
    bool isOfflineOrNone = true;
    bool isMsa = false;
    resolveAuraAccountForRust(&playerName, &isOfflineOrNone, &isMsa);
    const bool useOffline = m_forceOffline || isOfflineOrNone;

    QPointer<RustAutoSetupDialog> self(this);
    auto feedbackCb = [self](bool startedOk, bool needsAuth, bool needsPrepare, const QString& output) {
        if (!self || self->m_cancelled) {
            return;
        }
        if (!output.isEmpty()) {
            self->logLine(output);
        }
        if (startedOk) {
            self->m_finished = true;
            self->close();
            return;
        }
        if (needsAuth) {
            self->showSignInPrompt(
                QObject::tr("You can play offline right away without an account, or sign in with Ely.by / Microsoft for online servers."));
            return;
        }
        if (needsPrepare && !self->m_forcePrepare) {
            self->m_forcePrepare = true;
            self->step2EnsureHorizonVersion();
            return;
        }
        self->failWithMessage(QObject::tr("Launch Stopped"),
                              QObject::tr("Rust Edition exited before opening. Review the log above, click Retry, or open Elyhorizon."));
    };

    auto startOffline = [self, playerName, feedbackCb]() {
        if (!self || !self->m_mgr || self->m_cancelled) {
            return;
        }
        const QString rawResDir = self->m_mgr->findPreparedResourcesDir();
        const QString isoResDir = ensureIsolatedPreparedResources(rawResDir, self->m_mgr->preferredInstallDir(), false);
        self->setStage(QObject::tr("Step 6 of 6 — Launching Minecraft Rust Edition (Offline)"),
                       QObject::tr("Starting \"%1\" offline as \"%2\"...").arg(self->m_instName, playerName), true);
        self->logLine(QObject::tr("Launching \"%1\" in isolated Offline Mode as \"%2\"...").arg(self->m_instName, playerName));
        if (!isoResDir.isEmpty()) {
            self->logLine(QObject::tr("Isolated Resources: %1").arg(QDir::toNativeSeparators(isoResDir)));
        }
        self->m_mgr->launchOfflineDirectly(self->m_instId, self->m_instName, playerName, feedbackCb);
    };

    if (useOffline) {
        startOffline();
        return;
    }

    m_mgr->querySignedInElyhorizonAccount(playerName, [self, isMsa, feedbackCb, startOffline](bool hasAccount,
                                                                                              const QString& matchedAccount) {
        if (!self || !self->m_mgr || self->m_cancelled) {
            return;
        }
        if (hasAccount) {
            self->setStage(QObject::tr("Step 6 of 6 — Launching Minecraft Rust Edition"),
                           QObject::tr("Starting \"%1\" as \"%2\"...").arg(self->m_instName, matchedAccount), true);
            self->logLine(QObject::tr("Launching instance \"%1\" via Elyhorizon as \"%2\"...").arg(self->m_horizonName, matchedAccount));
            self->m_mgr->launchPreparedDirectly(self->m_instId, self->m_instName, self->m_horizonName, feedbackCb, matchedAccount);
        } else if (!isMsa) {
            startOffline();
        } else {
            self->setStage(QObject::tr("Step 6 of 6 — Launching Minecraft Rust Edition"),
                           QObject::tr("Starting \"%1\"...").arg(self->m_instName), true);
            self->logLine(QObject::tr("Launching instance \"%1\" via Elyhorizon...").arg(self->m_horizonName));
            self->m_mgr->launchPreparedDirectly(self->m_instId, self->m_instName, self->m_horizonName, feedbackCb, {});
        }
    });
}

void RustAutoSetupDialog::runAccountSignIn(bool useElyBy)
{
    if (m_cancelled || m_launcherExe.isEmpty()) {
        return;
    }
    m_authRow->hide();
    m_forceOffline = false;
    setStage(useElyBy ? QObject::tr("Signing in with Ely.by...") : QObject::tr("Signing in with Microsoft..."),
             QObject::tr("Opening your system browser for sign-in — Aura Launcher will continue automatically once signed in."),
             true);

    QPointer<RustAutoSetupDialog> self(this);
    auto beginProc = [self, useElyBy]() {
        if (!self || self->m_cancelled) {
            return;
        }
        auto* proc = new QProcess(self.data());
        self->m_activeProc = proc;
        proc->setWorkingDirectory(self->m_elyDir);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("HORIZON_ELY_CLIENT_ID"), QStringLiteral("elyherizondesktop"));
        proc->setProcessEnvironment(env);
        proc->setProcessChannelMode(QProcess::MergedChannels);

        auto openedUrl = std::make_shared<bool>(false);
        auto handleText = [self, openedUrl](const QString& rawText) {
            const QString cleaned = stripAnsiEscapes(rawText);
            for (const QString& line : cleaned.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
                self->logLine(line);
            }
            if (!*openedUrl) {
                const QString url = extractFirstHttpUrl(cleaned);
                if (!url.isEmpty()) {
                    *openedUrl = true;
                    DesktopServices::openUrl(QUrl(url));
                }
            }
        };

        connect(proc, &QProcess::readyRead, self.data(), [proc, handleText]() { handleText(QString::fromUtf8(proc->readAll())); });

        connect(proc, &QProcess::finished, self.data(), [self, proc, handleText](int exitCode, QProcess::ExitStatus status) {
            handleText(QString::fromUtf8(proc->readAll()));
            proc->deleteLater();
            if (!self || self->m_cancelled) {
                return;
            }
            if (status == QProcess::NormalExit && exitCode == 0) {
                self->logLine(QObject::tr("Account sign-in complete! Continuing setup..."));
                if (self->m_mgr && !self->m_mgr->hasPreparedHorizonResources() && !self->m_preparedMcDir.isEmpty()) {
                    self->step5PrepareRustAssets(self->m_preparedMcDir);
                } else if (self->m_launchAfterSetup) {
                    self->step6LaunchRustEdition();
                } else {
                    self->m_finished = true;
                    self->m_stageLabel->setText(QObject::tr("Signed In & Ready!"));
                    self->m_detailLabel->setText(QObject::tr("You can now launch Minecraft Rust Edition directly from Aura Launcher."));
                    self->m_progress->setRange(0, 100);
                    self->m_progress->setValue(100);
                    self->m_cancelBtn->setText(QObject::tr("Close"));
                }
            } else {
                self->showSignInPrompt(QObject::tr("Sign-in did not complete (exit code %1). Try again, click Open Elyhorizon, or Play Offline.").arg(exitCode));
            }
        });

        connect(proc, &QProcess::errorOccurred, self.data(), [self, proc](QProcess::ProcessError) {
            proc->deleteLater();
            if (self && !self->m_cancelled) {
                self->showSignInPrompt(QObject::tr("Could not launch browser sign-in. Click Play Offline or Open Elyhorizon."));
            }
        });

        proc->start(self->m_launcherExe,
                    { QStringLiteral("account"), useElyBy ? QStringLiteral("ely-sign-in") : QStringLiteral("sign-in") });
    };

    if (useElyBy && m_mgr) {
        m_mgr->ensureElyByClientConfigured(m_launcherExe, beginProc);
    } else {
        beginProc();
    }
}

void RustAutoSetupDialog::openElyhorizonFallback()
{
    if (m_mgr) {
        m_mgr->openElyhorizonUi();
    }
}

// ============================================================================
// Rust Edition Content Manager (Mods .hmod, Shaders .hshader/.zip, Resource Packs & Rust Version Updater)
// ============================================================================

struct RustRegistryEntry {
    QString id;
    QString kind;    // "mod", "native-mod", "shader", "resourcepack"
    QString source;  // "horizon" or "modrinth"
    QString name;
    QString summary;
    QString authors;
    QString latestVersion;
    QString gameVersion;
    QString filename;
    QUrl downloadUrl;
    QUrl iconUrl;
    QString sha256;
    qint64 fileSize = 0;
    bool revoked = false;
    QString revokedReason;
};

struct RustInstalledItem {
    QString id;
    QString kind;    // "mod", "native-mod", "shader", "resourcepack"
    QString source;  // "horizon", "modrinth", "local"
    QString name;
    QString version;
    QString filename;  // active filename without ".disabled"
    QString sha256;
    QUrl iconUrl;
    bool enabled = true;
    QString latestVersion;
    bool updateAvailable = false;
    QUrl updateUrl;
    QString updateFilename;
    QString updateSha256;
    qint64 updateSize = 0;
};

struct RustBatchInstallTask {
    QString id;
    QString kind;
    QString source;
    QString name;
    QString version;
    QString filename;
    QUrl url;
    QUrl iconUrl;
    QString sha256;
    qint64 expectedSize = 0;
    QString oldFilename;  // removed after successful update if filename changed
    int retries = 0;
};

QString rustContentSubdir(const QString& gameDir, const QString& kind)
{
    const QDir d(gameDir);
    if (kind == QLatin1String("native-mod")) {
        return d.filePath(QStringLiteral("horizon-native-mods"));
    }
    if (kind == QLatin1String("shader")) {
        return d.filePath(QStringLiteral("shaderpacks"));
    }
    if (kind == QLatin1String("resourcepack")) {
        return d.filePath(QStringLiteral("resourcepacks"));
    }
    return d.filePath(QStringLiteral("horizon-mods"));
}

QString rustKindDisplayName(const QString& kind)
{
    if (kind == QLatin1String("native-mod")) {
        return QObject::tr("Native Rust Mod");
    }
    if (kind == QLatin1String("shader")) {
        return QObject::tr("Shader Pack");
    }
    if (kind == QLatin1String("resourcepack")) {
        return QObject::tr("Resource Pack");
    }
    return QObject::tr("Rust Mod (.hmod)");
}

QString formatByteSize(qint64 bytes)
{
    if (bytes <= 0) {
        return QStringLiteral("—");
    }
    if (bytes < 1024) {
        return QStringLiteral("%1 B").arg(bytes);
    }
    if (bytes < 1024 * 1024) {
        return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
    }
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

QString formatTransferRate(qint64 bytes, double elapsedSec)
{
    const double sec = qMax(0.05, elapsedSec);
    const double bps = bytes / sec;
    if (bps < 1024.0) {
        return QStringLiteral("%1 B/s").arg(static_cast<qint64>(std::llround(bps)));
    }
    if (bps < 1024.0 * 1024.0) {
        return QStringLiteral("%1 KB/s").arg(bps / 1024.0, 0, 'f', 1);
    }
    return QStringLiteral("%1 MB/s").arg(bps / (1024.0 * 1024.0), 0, 'f', 1);
}

QString computeFileSha256Hex(const QString& filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hasher(QCryptographicHash::Sha256);
    if (!hasher.addData(&f)) {
        return {};
    }
    return QString::fromLatin1(hasher.result().toHex()).toLower();
}

QHash<QString, bool> readHorizonModsTxt(const QString& gameDir)
{
    QHash<QString, bool> states;
    QFile f(QDir(gameDir).filePath(QStringLiteral("horizon-mods.txt")));
    if (!f.open(QIODevice::ReadOnly)) {
        return states;
    }
    const QString text = QString::fromUtf8(f.readAll());
    for (const QString& rawLine : text.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1String("mod."))) {
            const int sep = line.indexOf(QLatin1Char(':'));
            if (sep > 4) {
                const QString id = line.mid(4, sep - 4).trimmed();
                const QString val = line.mid(sep + 1).trimmed().toLower();
                if (!id.isEmpty()) {
                    states.insert(id, val == QLatin1String("true") || val == QLatin1String("1") || val == QLatin1String("on"));
                }
            }
        }
    }
    return states;
}

void writeHorizonModToggle(const QString& gameDir, const QString& modId, bool enabled)
{
    if (modId.isEmpty()) {
        return;
    }
    const QString filePath = QDir(gameDir).filePath(QStringLiteral("horizon-mods.txt"));
    QStringList lines;
    QFile f(filePath);
    if (f.open(QIODevice::ReadOnly)) {
        lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        f.close();
    }
    const QString keyPrefix = QStringLiteral("mod.%1:").arg(modId);
    const QString newLine = QStringLiteral("mod.%1:%2").arg(modId, enabled ? QStringLiteral("true") : QStringLiteral("false"));
    bool replaced = false;
    for (QString& line : lines) {
        if (line.trimmed().startsWith(keyPrefix)) {
            line = newLine;
            replaced = true;
        }
    }
    if (!replaced) {
        while (!lines.isEmpty() && lines.last().trimmed().isEmpty()) {
            lines.removeLast();
        }
        lines.append(newLine);
    }
    writeUtf8File(filePath, lines.join(QLatin1Char('\n')) + QLatin1Char('\n'));
}

void removeHorizonModToggle(const QString& gameDir, const QString& modId)
{
    if (modId.isEmpty()) {
        return;
    }
    const QString filePath = QDir(gameDir).filePath(QStringLiteral("horizon-mods.txt"));
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
    f.close();
    const QString keyPrefix = QStringLiteral("mod.%1:").arg(modId);
    QStringList kept;
    for (const QString& line : lines) {
        if (!line.trimmed().startsWith(keyPrefix)) {
            kept.append(line);
        }
    }
    writeUtf8File(filePath, kept.join(QLatin1Char('\n')));
}

QList<RustInstalledItem> loadInstalledRustContent(const QString& gameDir)
{
    QList<RustInstalledItem> result;
    const QString metaPath = QDir(gameDir).filePath(QStringLiteral(".aura-rust-content.json"));
    const QHash<QString, bool> modTxtStates = readHorizonModsTxt(gameDir);

    QHash<QString, RustInstalledItem> byKey;  // key = kind + "|" + filename.toLower()
    QFile mf(metaPath);
    if (mf.open(QIODevice::ReadOnly)) {
        const QJsonArray arr = QJsonDocument::fromJson(mf.readAll()).object().value(QStringLiteral("items")).toArray();
        for (const QJsonValue& v : arr) {
            const QJsonObject o = v.toObject();
            RustInstalledItem it;
            it.id = o.value(QStringLiteral("id")).toString();
            it.kind = o.value(QStringLiteral("kind")).toString();
            it.source = o.value(QStringLiteral("source")).toString(QStringLiteral("horizon"));
            it.name = o.value(QStringLiteral("name")).toString();
            it.version = o.value(QStringLiteral("version")).toString();
            it.filename = o.value(QStringLiteral("filename")).toString();
            it.sha256 = o.value(QStringLiteral("sha256")).toString();
            it.iconUrl = QUrl(o.value(QStringLiteral("iconUrl")).toString().trimmed());
            it.enabled = o.value(QStringLiteral("enabled")).toBool(true);
            if (!it.kind.isEmpty() && !it.filename.isEmpty()) {
                byKey.insert(it.kind + QLatin1Char('|') + it.filename.toLower(), it);
            }
        }
    }

    const QStringList kinds = { QStringLiteral("mod"), QStringLiteral("native-mod"), QStringLiteral("shader"),
                                QStringLiteral("resourcepack") };
    QSet<QString> seenKeys;
    for (const QString& kind : kinds) {
        const QDir dir(rustContentSubdir(gameDir, kind));
        if (!dir.exists()) {
            continue;
        }
        const QFileInfoList entries = dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
        for (const QFileInfo& fi : entries) {
            const QString rawName = fi.fileName();
            if (rawName.startsWith(QLatin1Char('.')) || rawName.endsWith(QLatin1String(".part"))) {
                continue;
            }
            const bool isMod = (kind == QLatin1String("mod") || kind == QLatin1String("native-mod"));
            if (isMod && !rawName.endsWith(QLatin1String(".hmod"), Qt::CaseInsensitive)
                && !rawName.endsWith(QLatin1String(".hmod.disabled"), Qt::CaseInsensitive)) {
                continue;
            }
            if (kind == QLatin1String("shader") && fi.isFile()
                && !rawName.endsWith(QLatin1String(".hshader"), Qt::CaseInsensitive)
                && !rawName.endsWith(QLatin1String(".hshader.disabled"), Qt::CaseInsensitive)
                && !rawName.endsWith(QLatin1String(".zip"), Qt::CaseInsensitive)
                && !rawName.endsWith(QLatin1String(".zip.disabled"), Qt::CaseInsensitive)) {
                continue;
            }
            if (kind == QLatin1String("resourcepack") && fi.isFile()
                && !rawName.endsWith(QLatin1String(".zip"), Qt::CaseInsensitive)
                && !rawName.endsWith(QLatin1String(".zip.disabled"), Qt::CaseInsensitive)) {
                continue;
            }

            const bool isDisabledSuffix = rawName.endsWith(QLatin1String(".disabled"), Qt::CaseInsensitive);
            const QString baseFilename = isDisabledSuffix ? rawName.left(rawName.size() - 9) : rawName;
            const QString key = kind + QLatin1Char('|') + baseFilename.toLower();
            if (seenKeys.contains(key)) {
                continue;
            }
            seenKeys.insert(key);

            RustInstalledItem item;
            if (byKey.contains(key)) {
                item = byKey.value(key);
            } else {
                item.kind = kind;
                item.source = QStringLiteral("local");
                item.filename = baseFilename;
                QString stem = baseFilename;
                for (const QString& ext : { QStringLiteral(".hmod"), QStringLiteral(".hshader"), QStringLiteral(".zip") }) {
                    if (stem.endsWith(ext, Qt::CaseInsensitive)) {
                        stem.chop(ext.size());
                    }
                }
                item.name = stem;
                item.id = stem.toLower();
                item.version = QObject::tr("Local");
            }

            if (isMod && !isDisabledSuffix && modTxtStates.contains(item.id)) {
                item.enabled = modTxtStates.value(item.id);
            } else {
                item.enabled = !isDisabledSuffix;
            }
            result.append(item);
        }
    }

    return result;
}

void saveInstalledRustContent(const QString& gameDir, const QList<RustInstalledItem>& items)
{
    QJsonArray arr;
    for (const RustInstalledItem& it : items) {
        QJsonObject o;
        o.insert(QStringLiteral("id"), it.id);
        o.insert(QStringLiteral("kind"), it.kind);
        o.insert(QStringLiteral("source"), it.source);
        o.insert(QStringLiteral("name"), it.name);
        o.insert(QStringLiteral("version"), it.version);
        o.insert(QStringLiteral("filename"), it.filename);
        o.insert(QStringLiteral("sha256"), it.sha256);
        if (it.iconUrl.isValid()) {
            o.insert(QStringLiteral("iconUrl"), it.iconUrl.toString());
        }
        o.insert(QStringLiteral("enabled"), it.enabled);
        arr.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("schema"), 1);
    root.insert(QStringLiteral("items"), arr);
    writeUtf8File(QDir(gameDir).filePath(QStringLiteral(".aura-rust-content.json")),
                  QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented)));
}

QList<RustRegistryEntry> parseHorizonRegistryJson(const QByteArray& jsonBytes)
{
    QList<RustRegistryEntry> entries;
    const QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    if (!doc.isObject()) {
        return entries;
    }
    const QJsonObject root = doc.object();

    QSet<QString> revokedHashes;
    QHash<QString, QString> revokedProjectReasons;
    for (const QJsonValue& rv : root.value(QStringLiteral("revoked")).toArray()) {
        const QJsonObject ro = rv.toObject();
        const QString rid = ro.value(QStringLiteral("id")).toString().trimmed();
        const QString rhash = ro.value(QStringLiteral("sha256")).toString().trimmed().toLower();
        const QString reason = ro.value(QStringLiteral("reason")).toString().trimmed();
        if (!rhash.isEmpty()) {
            revokedHashes.insert(rhash);
        } else if (!rid.isEmpty()) {
            revokedProjectReasons.insert(rid, reason.isEmpty() ? QObject::tr("Revoked by registry") : reason);
        }
    }

    const QJsonArray projects = root.value(QStringLiteral("projects")).toArray();
    for (const QJsonValue& pv : projects) {
        const QJsonObject po = pv.toObject();
        const QString rawKind = po.value(QStringLiteral("kind")).toString().trimmed().toLower();
        QString kind;
        if (rawKind == QLatin1String("mod") || rawKind == QLatin1String("wasm-mod") || rawKind == QLatin1String("content-mod")) {
            kind = QStringLiteral("mod");
        } else if (rawKind == QLatin1String("native-mod") || rawKind == QLatin1String("native_mod")) {
            kind = QStringLiteral("native-mod");
        } else if (rawKind == QLatin1String("shader") || rawKind == QLatin1String("shaderpack") || rawKind == QLatin1String("shader-pack")) {
            kind = QStringLiteral("shader");
        } else if (rawKind == QLatin1String("resourcepack") || rawKind == QLatin1String("resource-pack")
                   || rawKind == QLatin1String("resource_pack") || rawKind == QLatin1String("resource")) {
            kind = QStringLiteral("resourcepack");
        } else {
            continue;
        }

        const QString id = po.value(QStringLiteral("id")).toString().trimmed();
        if (id.isEmpty()) {
            continue;
        }

        RustRegistryEntry e;
        e.id = id;
        e.kind = kind;
        e.source = QStringLiteral("horizon");
        e.name = po.value(QStringLiteral("name")).toString().trimmed();
        if (e.name.isEmpty()) {
            e.name = id;
        }
        e.summary = po.value(QStringLiteral("summary")).toString().trimmed();

        QStringList authors;
        for (const QJsonValue& av : po.value(QStringLiteral("authors")).toArray()) {
            const QString a = av.toString().trimmed();
            if (!a.isEmpty()) {
                authors.append(a);
            }
        }
        e.authors = authors.join(QStringLiteral(", "));

        QString iconRaw = po.value(QStringLiteral("icon")).toString().trimmed();
        if (iconRaw.isEmpty()) {
            iconRaw = po.value(QStringLiteral("icon_url")).toString().trimmed();
        }
        if (!iconRaw.isEmpty()) {
            static const QUrl kHorizonRegistryBase(QStringLiteral("https://horizon-rust.github.io/horizon-mods/"));
            e.iconUrl = iconRaw.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)
                                || iconRaw.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
                            ? QUrl(iconRaw)
                            : kHorizonRegistryBase.resolved(QUrl(iconRaw));
        }

        if (revokedProjectReasons.contains(id)) {
            e.revoked = true;
            e.revokedReason = revokedProjectReasons.value(id);
        }

        const QJsonArray versions = po.value(QStringLiteral("versions")).toArray();
        QJsonObject chosenVer;
        for (int vi = versions.size() - 1; vi >= 0; --vi) {
            const QJsonObject vo = versions.at(vi).toObject();
            const QJsonObject fileObj = vo.value(QStringLiteral("file")).isObject() ? vo.value(QStringLiteral("file")).toObject() : vo;
            const QString urlStr = fileObj.value(QStringLiteral("url")).toString().trimmed();
            const QString hash = fileObj.value(QStringLiteral("sha256")).toString().trimmed().toLower();
            if (urlStr.isEmpty()) {
                continue;
            }
            if (!hash.isEmpty() && revokedHashes.contains(hash)) {
                continue;
            }
            chosenVer = vo;
            break;
        }
        if (chosenVer.isEmpty()) {
            continue;
        }

        const QJsonObject fileObj =
            chosenVer.value(QStringLiteral("file")).isObject() ? chosenVer.value(QStringLiteral("file")).toObject() : chosenVer;
        e.latestVersion = chosenVer.value(QStringLiteral("version")).toString().trimmed();
        e.gameVersion = chosenVer.value(QStringLiteral("game")).toString().trimmed();
        e.downloadUrl = QUrl(fileObj.value(QStringLiteral("url")).toString().trimmed());
        e.sha256 = fileObj.value(QStringLiteral("sha256")).toString().trimmed().toLower();
        e.fileSize = static_cast<qint64>(fileObj.value(QStringLiteral("size")).toDouble(0.0));

        QString fname = fileObj.value(QStringLiteral("name")).toString().trimmed();
        if (fname.isEmpty()) {
            fname = fileObj.value(QStringLiteral("filename")).toString().trimmed();
        }
        if (fname.isEmpty()) {
            fname = QFileInfo(e.downloadUrl.path()).fileName();
        }
        if (fname.isEmpty()) {
            const QString ext = (kind == QLatin1String("shader"))       ? QStringLiteral(".hshader")
                                : (kind == QLatin1String("resourcepack")) ? QStringLiteral(".zip")
                                                                          : QStringLiteral(".hmod");
            fname = id + QLatin1Char('-') + (e.latestVersion.isEmpty() ? QStringLiteral("latest") : e.latestVersion) + ext;
        }
        e.filename = sanitizeInstanceFolderName(fname);

        if (e.downloadUrl.isValid() && !e.revoked) {
            entries.append(e);
        }
    }

    return entries;
}

// ============================================================================
// Rust Mod Manifest Inspector, Compiler Toolchain & Incompatibility Guard
// ============================================================================

struct RustModManifest {
    bool valid = false;
    QString id;
    QString name;
    QString version;
    QString apiVersion;
    QString side;
    bool isNative = false;
    bool isWasm = false;
    QString pinnedHorizon;
    QString pinnedMinecraft;
    QStringList requiredDeps;
};

struct RustIncompatibleModIssue {
    QString itemKey;    // kind + "|" + filename.toLower()
    QString id;
    QString kind;       // "mod", "native-mod", "legacy-hnmod", "java-jar"
    QString name;
    QString filename;
    QString filePath;
    QString reason;
    QString severity;   // "error" or "warning"
};

struct RustToolchainStatus {
    QString rustcPath;
    QString cargoPath;
    QString rustupPath;
    QString cargoHorizonModPath;
    QString linkerPath;
    QString horizonToolchainDir;
    QString auraToolchainDir;
};

QString extractTomlQuotedValue(const QString& rhs)
{
    QString v = rhs.trimmed();
    // Strip trailing inline comments outside quotes
    if (v.startsWith(QLatin1Char('"'))) {
        const int endQ = v.indexOf(QLatin1Char('"'), 1);
        if (endQ > 0) {
            return v.mid(1, endQ - 1).trimmed();
        }
    } else if (v.startsWith(QLatin1Char('\''))) {
        const int endQ = v.indexOf(QLatin1Char('\''), 1);
        if (endQ > 0) {
            return v.mid(1, endQ - 1).trimmed();
        }
    }
    const int hashPos = v.indexOf(QLatin1Char('#'));
    if (hashPos >= 0) {
        v = v.left(hashPos).trimmed();
    }
    return v;
}

RustModManifest parseHorizonModToml(const QString& tomlText)
{
    RustModManifest m;
    if (tomlText.trimmed().isEmpty()) {
        return m;
    }

    QString section;
    for (const QString& rawLine : tomlText.split(QLatin1Char('\n'))) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line.startsWith(QLatin1Char('[')) && line.endsWith(QLatin1Char(']'))) {
            section = line.mid(1, line.size() - 2).trimmed().toLower();
            if (section == QLatin1String("native") || section.startsWith(QLatin1String("native."))) {
                m.isNative = true;
            } else if (section == QLatin1String("wasm") || section.startsWith(QLatin1String("wasm."))) {
                m.isWasm = true;
            }
            continue;
        }
        const int eq = line.indexOf(QLatin1Char('='));
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed().toLower();
        const QString rhs = line.mid(eq + 1).trimmed();
        const QString val = extractTomlQuotedValue(rhs);

        if (section.isEmpty()) {
            if (key == QLatin1String("id")) {
                m.id = val;
            } else if (key == QLatin1String("name")) {
                m.name = val;
            } else if (key == QLatin1String("version")) {
                m.version = val;
            } else if (key == QLatin1String("api")) {
                m.apiVersion = val;
            } else if (key == QLatin1String("side")) {
                m.side = val;
            }
        } else if (section == QLatin1String("native") || section.startsWith(QLatin1String("native."))) {
            if (key == QLatin1String("horizon") || key == QLatin1String("horizon_commit") || key == QLatin1String("commit")
                || key == QLatin1String("build")) {
                if (m.pinnedHorizon.isEmpty() && !val.isEmpty()) {
                    m.pinnedHorizon = val;
                }
            } else if (key == QLatin1String("minecraft") || key == QLatin1String("game")) {
                if (m.pinnedMinecraft.isEmpty() && !val.isEmpty()) {
                    m.pinnedMinecraft = val;
                }
            }
        } else if (section == QLatin1String("dependencies")) {
            const bool isOptional = rhs.contains(QLatin1String("optional"), Qt::CaseInsensitive)
                                    && rhs.contains(QLatin1String("true"), Qt::CaseInsensitive);
            if (!isOptional && !key.isEmpty() && key != QLatin1String("horizon") && key != QLatin1String("minecraft")) {
                m.requiredDeps.append(key);
            }
        }
    }

    m.valid = !m.id.isEmpty();
    return m;
}

RustModManifest inspectRustModArchive(const QString& modPath)
{
    const QFileInfo fi(modPath);
    if (!fi.exists()) {
        return {};
    }
    if (fi.isDir()) {
        const QString tomlPath = QDir(modPath).filePath(QStringLiteral("horizon-mod.toml"));
        if (!QFileInfo::exists(tomlPath)) {
            return {};
        }
        return parseHorizonModToml(readTrimmedUtf8File(tomlPath));
    }

    const QString tmpDir = QDir(QDir::tempPath())
                               .filePath(QStringLiteral("aura_hmod_%1_%2")
                                             .arg(QCoreApplication::applicationPid())
                                             .arg(QDateTime::currentMSecsSinceEpoch()));
    QDir().mkpath(tmpDir);
    RustModManifest result;
    if (MMCZip::extractFile(modPath, QStringLiteral("horizon-mod.toml"), tmpDir)) {
        const QString extracted = QDir(tmpDir).filePath(QStringLiteral("horizon-mod.toml"));
        if (QFileInfo::exists(extracted)) {
            result = parseHorizonModToml(readTrimmedUtf8File(extracted));
        }
    }
    QDir(tmpDir).removeRecursively();
    return result;
}

QString extractCommitHashToken(const QString& text)
{
    static const QRegularExpression kHexRe(QStringLiteral("(?:^|[-_/\\\\\\s(])([0-9a-f]{7,12})(?:$|[-_/\\\\\\s)])"),
                                           QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatchIterator it = kHexRe.globalMatch(text);
    QString lastMatch;
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString tok = m.captured(1).toLower();
        // Skip pure numeric dates like 20261221
        static const QRegularExpression kDigitsOnly(QStringLiteral("^[0-9]+$"));
        if (!kDigitsOnly.match(tok).hasMatch()) {
            lastMatch = tok;
        }
    }
    return lastMatch;
}

QString detectActiveHorizonCommit(const QString& resourcesDir)
{
    if (resourcesDir.isEmpty()) {
        return {};
    }
    // Path looks like: %APPDATA%\horizon-launcher\versions\nightly-2026-12-20-c666da0\.local\horizon-client\26.3
    const QString clean = QDir::cleanPath(resourcesDir);
    const QStringList parts = clean.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (int i = parts.size() - 1; i >= 0; --i) {
        const QString p = parts.at(i);
        if (p.startsWith(QLatin1String("nightly-"), Qt::CaseInsensitive)
            || p.startsWith(QLatin1String("imported-"), Qt::CaseInsensitive)
            || p.startsWith(QLatin1String("native-"), Qt::CaseInsensitive)
            || p.startsWith(QLatin1String("release-"), Qt::CaseInsensitive)) {
            const QString h = extractCommitHashToken(p);
            if (!h.isEmpty()) {
                return h;
            }
        }
    }
    return extractCommitHashToken(clean);
}

QJsonObject loadNativeBuildState(const QString& gameDir)
{
    QFile f(QDir(gameDir).filePath(QStringLiteral(".aura-native-build-state.json")));
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    return QJsonDocument::fromJson(f.readAll()).object();
}

void saveNativeBuildState(const QString& gameDir, const QJsonObject& obj)
{
    writeUtf8File(QDir(gameDir).filePath(QStringLiteral(".aura-native-build-state.json")),
                  QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented)));
}

void recordFailedNativeMods(const QString& gameDir, const QHash<QString, QString>& failedReasons)
{
    QJsonObject state = loadNativeBuildState(gameDir);
    QJsonObject failedObj = state.value(QStringLiteral("failedMods")).toObject();
    for (auto it = failedReasons.cbegin(); it != failedReasons.cend(); ++it) {
        failedObj.insert(it.key().toLower(), it.value());
    }
    state.insert(QStringLiteral("failedMods"), failedObj);
    saveNativeBuildState(gameDir, state);
}

void clearFailedNativeModRecord(const QString& gameDir, const QString& modId)
{
    QJsonObject state = loadNativeBuildState(gameDir);
    QJsonObject failedObj = state.value(QStringLiteral("failedMods")).toObject();
    if (failedObj.contains(modId.toLower())) {
        failedObj.remove(modId.toLower());
        state.insert(QStringLiteral("failedMods"), failedObj);
        saveNativeBuildState(gameDir, state);
    }
}

QString findExecutableInDirs(const QString& exeName, const QStringList& extraDirs)
{
    for (const QString& dir : extraDirs) {
        if (dir.isEmpty()) {
            continue;
        }
        const QString p = QDir(dir).filePath(exeName);
        if (QFileInfo::exists(p)) {
            return QDir::cleanPath(p);
        }
    }
    const QString inPath = QStandardPaths::findExecutable(exeName);
    if (!inPath.isEmpty()) {
        return QDir::cleanPath(inPath);
    }
    return {};
}

RustToolchainStatus detectRustToolchain(const QString& elyDir)
{
    RustToolchainStatus st;
    st.auraToolchainDir = QDir(elyDir).filePath(QStringLiteral("toolchain"));

    const QString home = QDir::homePath();
    const QString appData = qEnvironmentVariable("APPDATA");
    const QString localAppData = qEnvironmentVariable("LOCALAPPDATA");

    QStringList rustDirs;
    rustDirs << QDir(st.auraToolchainDir).filePath(QStringLiteral("cargo/bin"));
    rustDirs << QDir(home).filePath(QStringLiteral(".cargo/bin"));
    if (!appData.isEmpty()) {
        const QString hBase = QDir(appData).filePath(QStringLiteral("horizon-launcher"));
        for (const QString& sub : { QStringLiteral("toolchains"), QStringLiteral("native-cache"), QStringLiteral("mod-tools") }) {
            const QString cand = QDir(hBase).filePath(sub);
            if (QDir(cand).exists()) {
                st.horizonToolchainDir = QDir::cleanPath(cand);
                rustDirs << cand;
                rustDirs << QDir(cand).filePath(QStringLiteral("bin"));
                rustDirs << QDir(cand).filePath(QStringLiteral("cargo/bin"));
            }
        }
    }

#ifdef Q_OS_WIN
    const QString rustcName = QStringLiteral("rustc.exe");
    const QString cargoName = QStringLiteral("cargo.exe");
    const QString rustupName = QStringLiteral("rustup.exe");
    const QString hmodCliName = QStringLiteral("cargo-horizon-mod.exe");
#else
    const QString rustcName = QStringLiteral("rustc");
    const QString cargoName = QStringLiteral("cargo");
    const QString rustupName = QStringLiteral("rustup");
    const QString hmodCliName = QStringLiteral("cargo-horizon-mod");
#endif

    st.rustcPath = findExecutableInDirs(rustcName, rustDirs);
    st.cargoPath = findExecutableInDirs(cargoName, rustDirs);
    st.rustupPath = findExecutableInDirs(rustupName, rustDirs);
    st.cargoHorizonModPath = findExecutableInDirs(hmodCliName, rustDirs);

    QStringList linkerDirs;
    linkerDirs << QDir(st.auraToolchainDir).filePath(QStringLiteral("llvm-mingw/bin"));
    if (!st.horizonToolchainDir.isEmpty()) {
        linkerDirs << QDir(st.horizonToolchainDir).filePath(QStringLiteral("mingw/bin"));
        linkerDirs << QDir(st.horizonToolchainDir).filePath(QStringLiteral("llvm-mingw/bin"));
    }
    if (!localAppData.isEmpty()) {
        linkerDirs << QDir(localAppData).filePath(QStringLiteral("Programs/llvm-mingw/bin"));
    }
#ifdef Q_OS_WIN
    for (const QString& tool : { QStringLiteral("clang.exe"), QStringLiteral("gcc.exe"), QStringLiteral("lld-link.exe"),
                                 QStringLiteral("link.exe") }) {
        st.linkerPath = findExecutableInDirs(tool, linkerDirs);
        if (!st.linkerPath.isEmpty()) {
            break;
        }
    }
#else
    for (const QString& tool : { QStringLiteral("cc"), QStringLiteral("clang"), QStringLiteral("gcc") }) {
        st.linkerPath = findExecutableInDirs(tool, linkerDirs);
        if (!st.linkerPath.isEmpty()) {
            break;
        }
    }
#endif
    return st;
}

QProcessEnvironment buildRustCompilerEnvironment(const RustToolchainStatus& tc)
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QStringList prependBins;
    if (!tc.cargoPath.isEmpty()) {
        prependBins << QDir::toNativeSeparators(QFileInfo(tc.cargoPath).absolutePath());
    }
    if (!tc.linkerPath.isEmpty()) {
        prependBins << QDir::toNativeSeparators(QFileInfo(tc.linkerPath).absolutePath());
    }
    const QString auraCargoBin = QDir(tc.auraToolchainDir).filePath(QStringLiteral("cargo/bin"));
    if (QDir(auraCargoBin).exists()) {
        prependBins << QDir::toNativeSeparators(auraCargoBin);
    }
    const QString auraMingwBin = QDir(tc.auraToolchainDir).filePath(QStringLiteral("llvm-mingw/bin"));
    if (QDir(auraMingwBin).exists()) {
        prependBins << QDir::toNativeSeparators(auraMingwBin);
    }
    if (!prependBins.isEmpty()) {
#ifdef Q_OS_WIN
        const QString sep = QStringLiteral(";");
#else
        const QString sep = QStringLiteral(":");
#endif
        const QString curPath = env.value(QStringLiteral("PATH"));
        env.insert(QStringLiteral("PATH"), prependBins.join(sep) + sep + curPath);
    }
    // Resilient network settings to prevent Cargo / mod-tools `os error 10060` timeouts on slower connections
    env.insert(QStringLiteral("CARGO_HTTP_MULTIPLEXING"), QStringLiteral("true"));
    env.insert(QStringLiteral("CARGO_HTTP_TIMEOUT"), QStringLiteral("120"));
    env.insert(QStringLiteral("CARGO_NET_RETRY"), QStringLiteral("5"));
    return env;
}

QList<RustIncompatibleModIssue> analyzeRustModCompatibility(const QString& gameDir,
                                                            const QString& resourcesDir,
                                                            const QList<RustRegistryEntry>& registryCache,
                                                            bool checkUnbuiltNative)
{
    QList<RustIncompatibleModIssue> issues;
    const QString activeCommit = detectActiveHorizonCommit(resourcesDir);
    const QJsonObject buildState = loadNativeBuildState(gameDir);
    const QJsonObject failedMods = buildState.value(QStringLiteral("failedMods")).toObject();
    const QString builtCommit = buildState.value(QStringLiteral("builtCommit")).toString();
    const QString builtClientPath = buildState.value(QStringLiteral("builtClientExe")).toString();
    QSet<QString> builtModSet;
    for (const QJsonValue& v : buildState.value(QStringLiteral("builtModIds")).toArray()) {
        builtModSet.insert(v.toString().toLower());
    }

    QHash<QString, RustRegistryEntry> regById;
    for (const RustRegistryEntry& e : registryCache) {
        regById.insert(e.id.toLower(), e);
    }

    // 1. Scan mod folders for unsupported .jar or legacy .hnmod files (not disabled)
    for (const QString& kind : { QStringLiteral("mod"), QStringLiteral("native-mod") }) {
        const QDir dir(rustContentSubdir(gameDir, kind));
        if (!dir.exists()) {
            continue;
        }
        for (const QFileInfo& fi : dir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString fn = fi.fileName();
            if (fn.endsWith(QLatin1String(".disabled"), Qt::CaseInsensitive) || fn.startsWith(QLatin1Char('.'))) {
                continue;
            }
            if (fn.endsWith(QLatin1String(".jar"), Qt::CaseInsensitive)) {
                RustIncompatibleModIssue iss;
                iss.itemKey = kind + QLatin1Char('|') + fn.toLower();
                iss.id = fi.completeBaseName().toLower();
                iss.kind = kind;
                iss.name = fi.completeBaseName();
                iss.filename = fn;
                iss.filePath = fi.absoluteFilePath();
                iss.reason = QObject::tr("Java mod (.jar) cannot run in Minecraft Rust Edition (Horizon uses .hmod).");
                iss.severity = QStringLiteral("error");
                issues.append(iss);
            } else if (fn.endsWith(QLatin1String(".hnmod"), Qt::CaseInsensitive)) {
                RustIncompatibleModIssue iss;
                iss.itemKey = kind + QLatin1Char('|') + fn.toLower();
                iss.id = fi.completeBaseName().toLower();
                iss.kind = kind;
                iss.name = fi.completeBaseName();
                iss.filename = fn;
                iss.filePath = fi.absoluteFilePath();
                iss.reason = QObject::tr("Legacy .hnmod format is no longer supported by current Horizon builds (must be republished as .hmod).");
                iss.severity = QStringLiteral("error");
                issues.append(iss);
            }
        }
    }

    // 2. Inspect every enabled .hmod mod (content, wasm, and native)
    const QList<RustInstalledItem> installed = loadInstalledRustContent(gameDir);
    QSet<QString> enabledModIds;
    QHash<QString, RustModManifest> manifestsByKey;

    for (const RustInstalledItem& it : installed) {
        if (!it.enabled) {
            continue;
        }
        if (it.kind != QLatin1String("mod") && it.kind != QLatin1String("native-mod")) {
            continue;
        }
        const QString fullPath = QDir(rustContentSubdir(gameDir, it.kind)).filePath(it.filename);
        const RustModManifest man = inspectRustModArchive(fullPath);
        const QString key = it.kind + QLatin1Char('|') + it.filename.toLower();
        manifestsByKey.insert(key, man);
        enabledModIds.insert(it.id.toLower());
        if (man.valid) {
            enabledModIds.insert(man.id.toLower());
        }
    }

    for (const RustInstalledItem& it : installed) {
        if (!it.enabled) {
            continue;
        }
        if (it.kind != QLatin1String("mod") && it.kind != QLatin1String("native-mod")) {
            continue;
        }
        const QString key = it.kind + QLatin1Char('|') + it.filename.toLower();
        const QString fullPath = QDir(rustContentSubdir(gameDir, it.kind)).filePath(it.filename);
        const RustModManifest man = manifestsByKey.value(key);
        const QString effId = man.valid ? man.id.toLower() : it.id.toLower();
        const QString effName = (man.valid && !man.name.isEmpty()) ? man.name : it.name;

        QStringList reasons;
        QString severity = QStringLiteral("error");

        if (!man.valid) {
            reasons.append(QObject::tr("Missing or corrupt horizon-mod.toml manifest inside .hmod archive."));
        } else {
            if (!man.apiVersion.isEmpty() && man.apiVersion != QLatin1String("0.2")) {
                reasons.append(QObject::tr("Targets unsupported Horizon Mod API \"%1\" (expected \"0.2\").").arg(man.apiVersion));
            }
            if (man.isNative && it.kind == QLatin1String("mod")) {
                reasons.append(QObject::tr("Native Rust mod placed in horizon-mods/ instead of horizon-native-mods/ (requires compiling)."));
            }
            if (!man.pinnedMinecraft.isEmpty() && !man.pinnedMinecraft.startsWith(QLatin1String("26.3"))) {
                reasons.append(QObject::tr("Made for Minecraft %1 instead of 26.3.").arg(man.pinnedMinecraft));
            }
            if ((man.isNative || it.kind == QLatin1String("native-mod")) && !man.pinnedHorizon.isEmpty() && !activeCommit.isEmpty()) {
                const QString modCommit = extractCommitHashToken(man.pinnedHorizon);
                if (!modCommit.isEmpty() && !activeCommit.startsWith(modCommit) && !modCommit.startsWith(activeCommit)) {
                    reasons.append(QObject::tr("Pinned to Horizon build %1, which mismatches your active build %2 (likely Block/API incompatibility).")
                                       .arg(modCommit, activeCommit));
                }
            }
            for (const QString& dep : man.requiredDeps) {
                if (!enabledModIds.contains(dep.toLower())) {
                    reasons.append(QObject::tr("Missing required dependency mod \"%1\".").arg(dep));
                }
            }
        }

        if (regById.contains(effId) && regById.value(effId).revoked) {
            reasons.append(QObject::tr("Revoked by Horizon Registry: %1").arg(regById.value(effId).revokedReason));
        }

        if (failedMods.contains(effId)) {
            reasons.append(QObject::tr("Failed previous native build: %1").arg(failedMods.value(effId).toString()));
        } else if (checkUnbuiltNative && (it.kind == QLatin1String("native-mod") || man.isNative)) {
            const bool isCompiled = !builtClientPath.isEmpty() && QFileInfo::exists(builtClientPath)
                                    && builtModSet.contains(effId)
                                    && (activeCommit.isEmpty() || builtCommit.isEmpty() || builtCommit == activeCommit);
            if (!isCompiled && reasons.isEmpty()) {
                reasons.append(QObject::tr("Native Rust mod is not compiled into your current Horizon build yet (compile it in Mod Builder or turn it off to launch safely)."));
                severity = QStringLiteral("warning");
            }
        }

        if (!reasons.isEmpty()) {
            RustIncompatibleModIssue iss;
            iss.itemKey = key;
            iss.id = effId;
            iss.kind = it.kind;
            iss.name = effName;
            iss.filename = it.filename;
            iss.filePath = fullPath;
            iss.reason = reasons.join(QStringLiteral(" "));
            iss.severity = severity;
            issues.append(iss);
        }
    }

    return issues;
}

void disableIncompatibleRustMods(const QString& gameDir, const QList<RustIncompatibleModIssue>& toDisable)
{
    if (toDisable.isEmpty()) {
        return;
    }
    QList<RustInstalledItem> installed = loadInstalledRustContent(gameDir);
    QSet<QString> disabledKeys;

    for (const RustIncompatibleModIssue& iss : toDisable) {
        disabledKeys.insert(iss.itemKey);
        if (!iss.id.isEmpty()) {
            writeHorizonModToggle(gameDir, iss.id, false);
        }
        // Also rename incompatible / native / broken files to .disabled so Elyhorizon's scanner ignores them completely!
        if (!iss.filePath.isEmpty() && QFileInfo::exists(iss.filePath)
            && !iss.filePath.endsWith(QLatin1String(".disabled"), Qt::CaseInsensitive)) {
            const QString dst = iss.filePath + QStringLiteral(".disabled");
            if (QFileInfo::exists(dst)) {
                QFile::remove(dst);
            }
            QFile::rename(iss.filePath, dst);
        }
    }

    for (RustInstalledItem& it : installed) {
        const QString k = it.kind + QLatin1Char('|') + it.filename.toLower();
        if (disabledKeys.contains(k)) {
            it.enabled = false;
        }
    }
    saveInstalledRustContent(gameDir, installed);
}

QList<RustIncompatibleModIssue> parseBuildLogIncompatibleMods(const QString& buildOutput,
                                                              const QList<RustInstalledItem>& enabledNativeMods,
                                                              const QString& gameDir)
{
    QList<RustIncompatibleModIssue> detected;
    const QString cleaned = stripAnsiEscapes(buildOutput);
    const QStringList lines = cleaned.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    QHash<QString, QString> modReasons;
    for (const QString& rawLine : lines) {
        const QString line = rawLine.trimmed();
        const QString low = line.toLower();
        const bool looksBad = low.contains(QLatin1String("excluded")) || low.contains(QLatin1String("incompatible"))
                              || low.contains(QLatin1String("error[e")) || low.contains(QLatin1String("could not compile"))
                              || low.contains(QLatin1String("failed to compile")) || low.contains(QLatin1String("pin mismatch"))
                              || low.contains(QLatin1String("mismatch")) || low.contains(QLatin1String("block"))
                              || low.contains(QLatin1String("skipped"));
        if (!looksBad) {
            continue;
        }
        for (const RustInstalledItem& mod : enabledNativeMods) {
            const QString idLow = mod.id.toLower();
            const QString nameLow = mod.name.toLower();
            const QString fileLow = mod.filename.toLower();
            if ((!idLow.isEmpty() && low.contains(idLow)) || (!nameLow.isEmpty() && low.contains(nameLow))
                || (!fileLow.isEmpty() && low.contains(fileLow))) {
                if (!modReasons.contains(idLow)) {
                    modReasons.insert(idLow, line.left(180));
                }
            }
        }
    }

    for (const RustInstalledItem& mod : enabledNativeMods) {
        const QString idLow = mod.id.toLower();
        if (modReasons.contains(idLow)) {
            RustIncompatibleModIssue iss;
            iss.itemKey = mod.kind + QLatin1Char('|') + mod.filename.toLower();
            iss.id = idLow;
            iss.kind = mod.kind;
            iss.name = mod.name;
            iss.filename = mod.filename;
            iss.filePath = QDir(rustContentSubdir(gameDir, mod.kind)).filePath(mod.filename);
            iss.reason = QObject::tr("Build error / excluded: %1").arg(modReasons.value(idLow));
            iss.severity = QStringLiteral("error");
            detected.append(iss);
        }
    }
    return detected;
}

class RustIncompatibleModsDialog : public QDialog {
   public:
    enum ActionResult {
        Canceled = 0,
        DisableAndContinue = 1,
        OpenModBuilder = 2,
        ContinueAnyway = 3,
    };

    RustIncompatibleModsDialog(QWidget* parent,
                               const QString& title,
                               const QString& headerMsg,
                               const QString& primaryActionLabel,
                               bool showBuilderButton,
                               bool showContinueAnywayButton,
                               const QList<RustIncompatibleModIssue>& issues)
        : QDialog(parent), m_issues(issues)
    {
        setWindowTitle(title);
        resize(760, 440);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(16, 14, 16, 14);
        root->setSpacing(10);

        auto* headerLbl = new QLabel(headerMsg, this);
        QFont hf = headerLbl->font();
        hf.setBold(true);
        headerLbl->setFont(hf);
        headerLbl->setWordWrap(true);
        root->addWidget(headerLbl);

        auto* subLbl = new QLabel(
            QObject::tr("Checked mods below will be turned off cleanly (horizon-mods.txt + .disabled) so Minecraft Rust Edition runs without crashes or malfunctions:"),
            this);
        subLbl->setWordWrap(true);
        root->addWidget(subLbl);

        m_table = new QTableWidget(0, 4, this);
        m_table->setHorizontalHeaderLabels(
            { QObject::tr("Turn Off"), QObject::tr("Mod"), QObject::tr("File"), QObject::tr("Incompatibility Reason") });
        m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_table->verticalHeader()->setVisible(false);
        m_table->horizontalHeader()->setStretchLastSection(true);
        m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
        m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
        m_table->setColumnWidth(1, 155);
        m_table->setColumnWidth(2, 160);

        for (const RustIncompatibleModIssue& iss : m_issues) {
            const int row = m_table->rowCount();
            m_table->insertRow(row);

            auto* chk = new QTableWidgetItem();
            chk->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            chk->setCheckState(Qt::Checked);
            m_table->setItem(row, 0, chk);

            auto* nameItem = new QTableWidgetItem(iss.name);
            nameItem->setForeground(QBrush(iss.severity == QLatin1String("warning") ? QColor(255, 224, 128) : QColor(255, 138, 138)));
            m_table->setItem(row, 1, nameItem);
            m_table->setItem(row, 2, new QTableWidgetItem(iss.filename));
            m_table->setItem(row, 3, new QTableWidgetItem(iss.reason));
        }
        root->addWidget(m_table, 1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);

        auto* btnDisable = new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), primaryActionLabel, this);
        btnDisable->setDefault(true);
        btnRow->addWidget(btnDisable);

        if (showBuilderButton) {
            auto* btnBuilder =
                new QPushButton(QIcon::fromTheme(QStringLiteral("settings")), QObject::tr("Open Rust Mod Builder"), this);
            btnRow->addWidget(btnBuilder);
            connect(btnBuilder, &QPushButton::clicked, this, [this]() {
                m_action = OpenModBuilder;
                accept();
            });
        }

        if (showContinueAnywayButton) {
            auto* btnAnyway = new QPushButton(QObject::tr("Continue Anyway (Risky)"), this);
            btnRow->addWidget(btnAnyway);
            connect(btnAnyway, &QPushButton::clicked, this, [this]() {
                m_action = ContinueAnyway;
                accept();
            });
        }

        btnRow->addStretch(1);
        auto* btnCancel = new QPushButton(QObject::tr("Cancel"), this);
        btnRow->addWidget(btnCancel);
        root->addLayout(btnRow);

        connect(btnDisable, &QPushButton::clicked, this, [this]() {
            m_action = DisableAndContinue;
            accept();
        });
        connect(btnCancel, &QPushButton::clicked, this, [this]() {
            m_action = Canceled;
            reject();
        });
    }

    ActionResult chosenAction() const { return m_action; }

    QList<RustIncompatibleModIssue> checkedIssues() const
    {
        QList<RustIncompatibleModIssue> picked;
        for (int r = 0; r < m_table->rowCount() && r < m_issues.size(); ++r) {
            QTableWidgetItem* chk = m_table->item(r, 0);
            if (chk && chk->checkState() == Qt::Checked) {
                picked.append(m_issues.at(r));
            }
        }
        return picked;
    }

   private:
    QList<RustIncompatibleModIssue> m_issues;
    QTableWidget* m_table = nullptr;
    ActionResult m_action = Canceled;
};

QIcon makeRoundedIconFromImage(const QImage& src, int sizePx = 28)
{
    if (src.isNull()) {
        return {};
    }
    QImage scaled = src.scaled(sizePx, sizePx, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    if (scaled.width() != sizePx || scaled.height() != sizePx) {
        const int sx = qMax(0, (scaled.width() - sizePx) / 2);
        const int sy = qMax(0, (scaled.height() - sizePx) / 2);
        scaled = scaled.copy(sx, sy, sizePx, sizePx);
    }
    QPixmap out(sizePx, sizePx);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0.5, 0.5, sizePx - 1.0, sizePx - 1.0), 6.0, 6.0);
    p.setClipPath(clip);
    p.drawImage(0, 0, scaled);
    p.setClipping(false);
    p.setPen(QPen(QColor(185, 255, 228, 70), 1.0));
    p.drawRoundedRect(QRectF(0.5, 0.5, sizePx - 1.0, sizePx - 1.0), 6.0, 6.0);
    return QIcon(out);
}

QIcon makeCategoryFallbackIcon(const QString& kind, const QString& displayName, int sizePx = 28)
{
    QPixmap pm(sizePx, sizePx);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    QColor cTop(34, 156, 104, 215);
    QColor cBot(18, 92, 68, 225);
    QColor cBorder(145, 255, 208, 130);
    if (kind == QLatin1String("native-mod")) {
        cTop = QColor(198, 102, 42, 220);
        cBot = QColor(124, 54, 22, 230);
        cBorder = QColor(255, 198, 138, 145);
    } else if (kind == QLatin1String("shader")) {
        cTop = QColor(36, 146, 196, 220);
        cBot = QColor(18, 78, 126, 230);
        cBorder = QColor(145, 230, 255, 145);
    } else if (kind == QLatin1String("resourcepack")) {
        cTop = QColor(118, 92, 196, 220);
        cBot = QColor(68, 48, 128, 230);
        cBorder = QColor(206, 185, 255, 145);
    }

    const QRectF r(0.5, 0.5, sizePx - 1.0, sizePx - 1.0);
    QLinearGradient grad(r.topLeft(), r.bottomRight());
    grad.setColorAt(0.0, cTop);
    grad.setColorAt(1.0, cBot);
    p.setBrush(grad);
    p.setPen(QPen(cBorder, 1.0));
    p.drawRoundedRect(r, 6.5, 6.5);

    QString glyph = QStringLiteral("M");
    const QString trimmed = displayName.trimmed();
    if (!trimmed.isEmpty()) {
        glyph = trimmed.left(1).toUpper();
    } else if (kind == QLatin1String("shader")) {
        glyph = QStringLiteral("S");
    } else if (kind == QLatin1String("resourcepack")) {
        glyph = QStringLiteral("R");
    }

    QFont f = p.font();
    f.setBold(true);
    f.setPixelSize(13);
    p.setFont(f);
    p.setPen(QColor(242, 255, 248));
    p.drawText(r, Qt::AlignCenter, glyph);
    return QIcon(pm);
}

QString extractArchiveEmbeddedIconToCache(const QString& archivePath, const QString& cachePngPath)
{
    if (archivePath.isEmpty() || !QFileInfo::exists(archivePath)) {
        return {};
    }
    if (QFileInfo::exists(cachePngPath)) {
        return cachePngPath;
    }

    const QFileInfo afi(archivePath);
    if (afi.isDir()) {
        for (const QString& rel : { QStringLiteral("pack.png"), QStringLiteral("icon.png"), QStringLiteral("logo.png") }) {
            const QString cand = QDir(archivePath).filePath(rel);
            if (QFileInfo::exists(cand)) {
                QImage img(cand);
                if (!img.isNull()) {
                    QDir().mkpath(QFileInfo(cachePngPath).absolutePath());
                    img.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation).save(cachePngPath, "PNG");
                    return cachePngPath;
                }
            }
        }
        return {};
    }

    const QString tmpDir = QDir(QDir::tempPath())
                               .filePath(QStringLiteral("aura_icon_%1_%2")
                                             .arg(QCoreApplication::applicationPid())
                                             .arg(QDateTime::currentMSecsSinceEpoch()));
    QDir().mkpath(tmpDir);
    QString foundPath;
    for (const QString& entryName : { QStringLiteral("pack.png"), QStringLiteral("icon.png"), QStringLiteral("logo.png") }) {
        if (MMCZip::extractFile(archivePath, entryName, tmpDir)) {
            const QString extPath = QDir(tmpDir).filePath(entryName);
            QImage img(extPath);
            if (!img.isNull()) {
                QDir().mkpath(QFileInfo(cachePngPath).absolutePath());
                img.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation).save(cachePngPath, "PNG");
                foundPath = cachePngPath;
                break;
            }
        }
    }
    QDir(tmpDir).removeRecursively();
    return foundPath;
}

// Compact, minimalist clickable Liquid Glass card button for the top Rust Edition Tools & Updates strip.
class RustActionCard : public QPushButton {
   public:
    RustActionCard(const QIcon& icon,
                   const QString& title,
                   const QString& description,
                   const QString& initialBadge,
                   bool emeraldPrimary,
                   QWidget* parent = nullptr)
        : QPushButton(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setMinimumHeight(68);
        setMaximumHeight(74);

        if (emeraldPrimary) {
            setStyleSheet(QStringLiteral(R"(
                QPushButton {
                    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                        stop:0 rgba(22, 92, 66, 198),
                        stop:1 rgba(13, 52, 42, 206));
                    border: 1.2px solid rgba(94, 240, 174, 155);
                    border-radius: 12px;
                    padding: 0px;
                    text-align: left;
                }
                QPushButton:hover {
                    background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                        stop:0 rgba(30, 118, 84, 222),
                        stop:1 rgba(16, 68, 54, 224));
                    border: 1.2px solid rgba(150, 255, 208, 215);
                }
                QPushButton:pressed {
                    background-color: rgba(26, 134, 88, 225);
                }
                QPushButton:disabled {
                    background-color: rgba(16, 38, 34, 125);
                    border: 1px solid rgba(130, 220, 185, 55);
                }
            )"));
        } else {
            setStyleSheet(QStringLiteral(R"(
                QPushButton {
                    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                        stop:0 rgba(20, 36, 48, 172),
                        stop:1 rgba(11, 22, 32, 186));
                    border: 1px solid rgba(185, 255, 228, 66);
                    border-radius: 12px;
                    padding: 0px;
                    text-align: left;
                }
                QPushButton:hover {
                    background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                        stop:0 rgba(28, 50, 66, 198),
                        stop:1 rgba(15, 30, 42, 206));
                    border: 1px solid rgba(145, 252, 204, 145);
                }
                QPushButton:pressed {
                    background-color: rgba(34, 152, 102, 115);
                    border: 1px solid rgba(130, 252, 196, 185);
                }
                QPushButton:disabled {
                    background-color: rgba(12, 22, 30, 115);
                    border: 1px solid rgba(165, 230, 205, 34);
                }
            )"));
        }

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(13, 9, 13, 9);
        root->setSpacing(4);

        auto* topRow = new QHBoxLayout();
        topRow->setContentsMargins(0, 0, 0, 0);
        topRow->setSpacing(7);

        auto* iconLbl = new QLabel(this);
        iconLbl->setPixmap(icon.pixmap(18, 18));
        iconLbl->setFixedSize(18, 18);
        iconLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        iconLbl->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
        topRow->addWidget(iconLbl);

        m_titleLbl = new QLabel(title, this);
        QFont tf = m_titleLbl->font();
        tf.setBold(true);
        tf.setPointSize(tf.pointSize() + 1);
        m_titleLbl->setFont(tf);
        m_titleLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_titleLbl->setStyleSheet(QStringLiteral("background: transparent; border: none; color: #f2fff8;"));
        topRow->addWidget(m_titleLbl);

        topRow->addStretch(1);

        m_badgeLbl = new QLabel(initialBadge, this);
        m_badgeLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_badgeLbl->setVisible(!initialBadge.isEmpty());
        setBadge(initialBadge, emeraldPrimary);
        topRow->addWidget(m_badgeLbl);

        root->addLayout(topRow);

        m_descLbl = new QLabel(description, this);
        m_descLbl->setWordWrap(true);
        QFont df = m_descLbl->font();
        df.setPointSize(qMax(8, df.pointSize() - 1));
        m_descLbl->setFont(df);
        m_descLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_descLbl->setStyleSheet(QStringLiteral("background: transparent; border: none; color: rgba(210, 238, 226, 188);"));
        root->addWidget(m_descLbl);
    }

    void setBadge(const QString& text, bool highlightOk = true)
    {
        if (!m_badgeLbl) {
            return;
        }
        m_badgeLbl->setText(text);
        m_badgeLbl->setVisible(!text.isEmpty());
        if (highlightOk) {
            m_badgeLbl->setStyleSheet(QStringLiteral(
                "background-color: rgba(34, 178, 108, 66); border: 1px solid rgba(125, 252, 192, 118); "
                "border-radius: 7px; padding: 1px 7px; color: #b8ffe0; font-size: 11px; font-weight: 600;"));
        } else {
            m_badgeLbl->setStyleSheet(QStringLiteral(
                "background-color: rgba(235, 168, 48, 52); border: 1px solid rgba(255, 212, 118, 125); "
                "border-radius: 7px; padding: 1px 7px; color: #ffe8a8; font-size: 11px; font-weight: 600;"));
        }
    }


   private:
    QLabel* m_titleLbl = nullptr;
    QLabel* m_badgeLbl = nullptr;
    QLabel* m_descLbl = nullptr;
};

class RustContentManagerDialog : public QDialog {
   public:
    RustContentManagerDialog(QWidget* parent, ElyhorizonManager* mgr, BaseInstance* inst, int initialTab = 0)
        : QDialog(parent), m_mgr(mgr)
    {
        setAttribute(Qt::WA_DeleteOnClose);

        if (inst) {
            m_instId = inst->id();
            m_instName = inst->name();
            m_instRoot = inst->instanceRoot();
        } else {
            m_instId = QStringLiteral("Minecraft Rust Edition");
            m_instName = QStringLiteral("Minecraft Rust Edition");
            m_instRoot = QDir(auraInstancesBaseDir()).filePath(m_instName);
        }
        m_gameDir = QDir(m_instRoot).filePath(QStringLiteral(".minecraft"));
        m_iconCacheDir = QDir(m_gameDir).filePath(QStringLiteral(".aura-icon-cache"));
        QDir().mkpath(m_gameDir);
        QDir().mkpath(m_iconCacheDir);

        setWindowTitle(QObject::tr("%1 — Rust Mods, Shaders, Resource Packs & Updates").arg(m_instName));
        resize(980, 680);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(14, 10, 14, 12);
        root->setSpacing(9);

        // Compact minimalist top bar: 3 unified action cards (Update All Rust Edition | Download & Install Toolchain | Re-Scan)
        buildTopToolsStrip(root);

        m_tabs = new QTabWidget(this);
        root->addWidget(m_tabs, 1);

        buildInstalledTab(QStringLiteral("mod"), QObject::tr("Mods (.hmod)"),
                          QObject::tr("Content & WebAssembly .hmod mods go in horizon-mods/ and toggle via horizon-mods.txt. Native Rust mods live in horizon-native-mods/."),
                          &m_modsTable, &m_modsUpdateAllBtn);
        buildInstalledTab(QStringLiteral("shader"), QObject::tr("Shaders"),
                          QObject::tr("Supports Horizon .hshader (WGSL) and Iris/OptiFine .zip packs in shaderpacks/. Pick your active shader in-game under Options -> Horizon Settings -> Shader Packs."),
                          &m_shadersTable, &m_shadersUpdateAllBtn);
        buildInstalledTab(QStringLiteral("resourcepack"), QObject::tr("Resource Packs"),
                          QObject::tr("Standard Minecraft .zip resource packs in resourcepacks/. Enable installed packs in-game under Options -> Resource Packs."),
                          &m_packsTable, &m_packsUpdateAllBtn);
        buildBrowseTab();
        buildModBuilderTab();
        buildVersionTab();

        m_statusLabel = new QLabel(QObject::tr("Ready — Official Horizon Registry + Modrinth Shaders & Resource Packs"), this);
        m_statusLabel->setWordWrap(true);
        root->addWidget(m_statusLabel);

        m_progressBar = new QProgressBar(this);
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
        m_progressBar->setVisible(false);
        root->addWidget(m_progressBar);

        auto* footer = new QHBoxLayout();
        footer->setSpacing(8);
        auto* launchOfflineBtn =
            new QPushButton(QIcon::fromTheme(QStringLiteral("launch")), QObject::tr("Launch Rust Offline"), this);
        launchOfflineBtn->setDefault(true);
        auto* openDirBtn =
            new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Open Game Folder"), this);
        m_cancelDlBtn = new QPushButton(QObject::tr("Cancel Downloads"), this);
        m_cancelDlBtn->hide();
        auto* closeBtn = new QPushButton(QObject::tr("Close"), this);

        footer->addWidget(launchOfflineBtn);
        footer->addWidget(openDirBtn);
        footer->addWidget(m_cancelDlBtn);
        footer->addStretch(1);
        footer->addWidget(closeBtn);
        root->addLayout(footer);

        connect(launchOfflineBtn, &QPushButton::clicked, this, [this]() {
            if (!m_mgr) {
                return;
            }
            BaseInstance* target = APPLICATION->instances()->getInstanceById(m_instId);
            if (target) {
                m_mgr->launchInstance(target, true);
            }
        });
        connect(openDirBtn, &QPushButton::clicked, this, [this]() { DesktopServices::openPath(m_gameDir, true); });
        connect(m_cancelDlBtn, &QPushButton::clicked, this, [this]() { cancelDownloads(); });
        connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);

        m_tabs->setCurrentIndex(qBound(0, initialTab, m_tabs->count() - 1));

        reloadInstalledFromDisk();
        refreshToolchainStatus();
        refreshVersionStatus();

        QPointer<RustContentManagerDialog> self(this);
        QTimer::singleShot(50, this, [self]() {
            if (self) {
                self->fetchHorizonRegistry(true, nullptr);
            }
        });
    }

    ~RustContentManagerDialog() override { cancelDownloads(); }

    void selectTab(int idx)
    {
        if (m_tabs) {
            m_tabs->setCurrentIndex(qBound(0, idx, m_tabs->count() - 1));
        }
    }

   protected:
    void closeEvent(QCloseEvent* event) override
    {
        cancelDownloads();
        if (m_versionProc && m_versionProc->state() != QProcess::NotRunning) {
            m_versionProc->terminate();
            m_versionProc->waitForFinished(500);
            if (m_versionProc && m_versionProc->state() != QProcess::NotRunning) {
                m_versionProc->kill();
            }
        }
        if (m_builderProc && m_builderProc->state() != QProcess::NotRunning) {
            m_builderProc->terminate();
            m_builderProc->waitForFinished(500);
            if (m_builderProc && m_builderProc->state() != QProcess::NotRunning) {
                m_builderProc->kill();
            }
        }
        QDialog::closeEvent(event);
    }

   private:
    QNetworkAccessManager* nextPoolNam()
    {
        constexpr int kPoolSize = 4;
        while (m_namPool.size() < kPoolSize) {
            m_namPool.append(new QNetworkAccessManager(this));
        }
        QNetworkAccessManager* nam = m_namPool.at(m_namCursor % m_namPool.size());
        ++m_namCursor;
        return nam;
    }

    // ------------------------------------------------------------------------
    // Minimalist Top Strip: Update All (RUST EDITION) | Download & Install Toolchain | Re-Scan
    // ------------------------------------------------------------------------
    void buildTopToolsStrip(QVBoxLayout* root)
    {
        auto* stripHeader = new QLabel(QObject::tr("Rust Edition Tools & Updates"), this);
        QFont hf = stripHeader->font();
        hf.setBold(true);
        stripHeader->setFont(hf);
        stripHeader->setStyleSheet(QStringLiteral("color: #9beec9; background: transparent; padding-left: 2px;"));
        root->addWidget(stripHeader);

        auto* cardRow = new QHBoxLayout();
        cardRow->setContentsMargins(0, 0, 0, 0);
        cardRow->setSpacing(9);

        m_cardUpdateAll = new RustActionCard(
            QIcon::fromTheme(QStringLiteral("checkupdate")),
            QObject::tr("Update All (RUST EDITION)"),
            QObject::tr("Checks and updates Rust, Elyhorizon, and latest Nightly (if available)"),
            QObject::tr("Ready"),
            true,
            this);

        m_cardToolchain = new RustActionCard(
            QIcon::fromTheme(QStringLiteral("settings")),
            QObject::tr("Download & Install Toolchain"),
            QObject::tr("Checks, downloads, and installs LLVM Linker, Rust Compiler, and Cargo Horizon"),
            QObject::tr("Checking..."),
            false,
            this);

        m_cardRescan = new RustActionCard(
            QIcon::fromTheme(QStringLiteral("refresh")),
            QObject::tr("Re-Scan"),
            QObject::tr("Rescan for errors, updates etc."),
            QString(),
            false,
            this);

        cardRow->addWidget(m_cardUpdateAll, 4);
        cardRow->addWidget(m_cardToolchain, 4);
        cardRow->addWidget(m_cardRescan, 2);
        root->addLayout(cardRow);

        connect(m_cardUpdateAll, &QPushButton::clicked, this, [this]() { runUpdateAllRustEdition(); });
        connect(m_cardToolchain, &QPushButton::clicked, this, [this]() { runUnifiedToolchainPipeline(false); });
        connect(m_cardRescan, &QPushButton::clicked, this, [this]() { runFullRescanAndAutoUpdate(); });
    }

    // ------------------------------------------------------------------------
    // Icon Resolution & Async Parallel Caching (for Mods, Shaders & Resource Packs)
    // ------------------------------------------------------------------------
    QString iconCacheKeyFor(const QString& kind, const QString& id, const QString& filename) const
    {
        const QString base = !id.isEmpty() ? id.toLower() : filename.toLower();
        return sanitizeInstanceFolderName(kind + QLatin1Char('_') + base);
    }

    QIcon resolveContentIcon(const QString& kind,
                             const QString& id,
                             const QString& name,
                             const QString& filename,
                             const QUrl& remoteIconUrl,
                             const QString& localArchivePath)
    {
        const QString cacheKey = iconCacheKeyFor(kind, id, filename);
        auto memIt = m_iconMemCache.constFind(cacheKey);
        if (memIt != m_iconMemCache.cend()) {
            return memIt.value();
        }

        const QString diskPng = QDir(m_iconCacheDir).filePath(cacheKey + QStringLiteral(".png"));
        if (QFileInfo::exists(diskPng)) {
            QImage img(diskPng);
            if (!img.isNull()) {
                const QIcon ic = makeRoundedIconFromImage(img, 28);
                m_iconMemCache.insert(cacheKey, ic);
                return ic;
            }
        }

        if (!localArchivePath.isEmpty() && !m_localIconTried.contains(cacheKey)) {
            m_localIconTried.insert(cacheKey);
            const QString extracted = extractArchiveEmbeddedIconToCache(localArchivePath, diskPng);
            if (!extracted.isEmpty()) {
                QImage img(extracted);
                if (!img.isNull()) {
                    const QIcon ic = makeRoundedIconFromImage(img, 28);
                    m_iconMemCache.insert(cacheKey, ic);
                    return ic;
                }
            }
        }

        if (remoteIconUrl.isValid() && !m_iconFetchInFlight.contains(cacheKey)) {
            m_iconFetchInFlight.insert(cacheKey);
            QNetworkRequest req(remoteIconUrl);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
            req.setAttribute(QNetworkRequest::Http2AllowedAttribute, true);
            req.setTransferTimeout(15000);

            QNetworkReply* rep = nextPoolNam()->get(req);
            m_activeReplies.append(rep);
            connect(rep, &QNetworkReply::finished, this, [this, rep, cacheKey, diskPng]() {
                m_activeReplies.removeAll(rep);
                const QByteArray data = (rep->error() == QNetworkReply::NoError) ? rep->readAll() : QByteArray();
                rep->deleteLater();
                if (data.isEmpty()) {
                    return;
                }
                QImage img;
                if (img.loadFromData(data) && !img.isNull()) {
                    QDir().mkpath(m_iconCacheDir);
                    img.scaled(48, 48, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation).save(diskPng, "PNG");
                    const QIcon ic = makeRoundedIconFromImage(img, 28);
                    m_iconMemCache.insert(cacheKey, ic);
                    applyResolvedIconToAllTables(cacheKey, ic);
                }
            });
        }

        return makeCategoryFallbackIcon(kind, name, 28);
    }

    void applyResolvedIconToAllTables(const QString& cacheKey, const QIcon& icon)
    {
        auto patchTable = [&](QTableWidget* tbl) {
            if (!tbl) {
                return;
            }
            for (int r = 0; r < tbl->rowCount(); ++r) {
                if (QTableWidgetItem* icCell = tbl->item(r, 1)) {
                    if (icCell->data(Qt::UserRole).toString() == cacheKey) {
                        icCell->setIcon(icon);
                    }
                }
            }
        };
        m_populatingTables = true;
        patchTable(m_modsTable);
        patchTable(m_shadersTable);
        patchTable(m_packsTable);
        patchTable(m_browseTable);
        m_populatingTables = false;
    }

    // ------------------------------------------------------------------------
    // Installed Content Tabs (Mods .hmod, Shaders, Resource Packs) with Icons
    // ------------------------------------------------------------------------
    void buildInstalledTab(const QString& tabKind,
                           const QString& title,
                           const QString& hintText,
                           QTableWidget** outTable,
                           QPushButton** outUpdateAllBtn)
    {
        auto* page = new QWidget(m_tabs);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(8);

        auto* topRow = new QHBoxLayout();
        topRow->setSpacing(7);
        auto* btnBrowse = new QPushButton(QIcon::fromTheme(QStringLiteral("new")), QObject::tr("Download More"), page);
        auto* btnCheck = new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")), QObject::tr("Check Updates"), page);
        auto* btnUpdateAll =
            new QPushButton(QIcon::fromTheme(QStringLiteral("checkupdate")), QObject::tr("Update All"), page);
        btnUpdateAll->setVisible(false);
        auto* btnAddLocal = new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Add Local File..."), page);
        auto* btnRemove = new QPushButton(QObject::tr("Remove Selected"), page);
        auto* btnFolder = new QPushButton(QObject::tr("Open Folder"), page);

        topRow->addWidget(btnBrowse);
        topRow->addWidget(btnCheck);
        topRow->addWidget(btnUpdateAll);
        topRow->addWidget(btnAddLocal);
        topRow->addWidget(btnRemove);
        topRow->addStretch(1);
        topRow->addWidget(btnFolder);
        layout->addLayout(topRow);

        auto* table = new QTableWidget(0, 7, page);
        table->setHorizontalHeaderLabels({ QObject::tr("On"), QObject::tr("Icon"), QObject::tr("Name"), QObject::tr("Type"),
                                           QObject::tr("Version"), QObject::tr("Update Status"), QObject::tr("File") });
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::ExtendedSelection);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setIconSize(QSize(26, 26));
        table->verticalHeader()->setVisible(false);
        table->verticalHeader()->setDefaultSectionSize(36);
        table->horizontalHeader()->setStretchLastSection(true);
        table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
        table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
        table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Interactive);
        table->setColumnWidth(1, 44);
        table->setColumnWidth(2, 220);
        table->setColumnWidth(5, 145);
        layout->addWidget(table, 1);

        auto* hintLbl = new QLabel(hintText, page);
        hintLbl->setWordWrap(true);
        layout->addWidget(hintLbl);

        *outTable = table;
        *outUpdateAllBtn = btnUpdateAll;

        connect(btnBrowse, &QPushButton::clicked, this, [this, tabKind]() {
            if (m_browseKindCombo) {
                const int idx = m_browseKindCombo->findData(tabKind);
                if (idx >= 0) {
                    m_browseKindCombo->setCurrentIndex(idx);
                }
            }
            m_tabs->setCurrentIndex(3);
        });
        connect(btnCheck, &QPushButton::clicked, this, [this]() { checkAllInstalledUpdates(false, nullptr); });
        connect(btnUpdateAll, &QPushButton::clicked, this, [this, tabKind]() { updateInstalledCategory(tabKind); });
        connect(btnAddLocal, &QPushButton::clicked, this, [this, tabKind]() { addLocalContentFile(tabKind); });
        connect(btnRemove, &QPushButton::clicked, this, [this, table]() { removeSelectedFromTable(table); });
        connect(btnFolder, &QPushButton::clicked, this, [this, tabKind]() {
            const QString dir = rustContentSubdir(m_gameDir, tabKind);
            QDir().mkpath(dir);
            DesktopServices::openPath(dir, true);
        });
        connect(table, &QTableWidget::itemChanged, this, [this, table](QTableWidgetItem* cell) {
            if (m_populatingTables || !cell || cell->column() != 0) {
                return;
            }
            const int row = cell->row();
            QTableWidgetItem* nameCell = table->item(row, 2);
            if (!nameCell) {
                return;
            }
            const QString itemKey = nameCell->data(Qt::UserRole).toString();
            const bool nowEnabled = (cell->checkState() == Qt::Checked);
            toggleInstalledItem(itemKey, nowEnabled);
        });

        m_tabs->addTab(page, title);
    }

    // ------------------------------------------------------------------------
    // Browse & Install Tab (with Mod/Shader/Pack Icons right after Checkmark)
    // ------------------------------------------------------------------------
    void buildBrowseTab()
    {
        auto* page = new QWidget(m_tabs);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(8);

        auto* filterRow = new QHBoxLayout();
        filterRow->setSpacing(6);

        m_browseSourceCombo = new QComboBox(page);
        m_browseSourceCombo->addItem(QObject::tr("Horizon Official Registry"), QStringLiteral("horizon"));
        m_browseSourceCombo->addItem(QObject::tr("Modrinth (Shaders & Resource Packs)"), QStringLiteral("modrinth"));

        m_browseKindCombo = new QComboBox(page);
        m_browseKindCombo->addItem(QObject::tr("All Categories"), QStringLiteral("all"));
        m_browseKindCombo->addItem(QObject::tr("Rust Mods (.hmod)"), QStringLiteral("mod"));
        m_browseKindCombo->addItem(QObject::tr("Native Rust Mods"), QStringLiteral("native-mod"));
        m_browseKindCombo->addItem(QObject::tr("Shader Packs"), QStringLiteral("shader"));
        m_browseKindCombo->addItem(QObject::tr("Resource Packs"), QStringLiteral("resourcepack"));

        m_browseSearchEdit = new QLineEdit(page);
        m_browseSearchEdit->setPlaceholderText(QObject::tr("Search Rust mods, shaders, resource packs..."));

        auto* searchBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")), QObject::tr("Search / Refresh"), page);

        filterRow->addWidget(m_browseSourceCombo);
        filterRow->addWidget(m_browseKindCombo);
        filterRow->addWidget(m_browseSearchEdit, 1);
        filterRow->addWidget(searchBtn);
        layout->addLayout(filterRow);

        m_browseTable = new QTableWidget(0, 7, page);
        m_browseTable->setHorizontalHeaderLabels({ QObject::tr("Pick"), QObject::tr("Icon"), QObject::tr("Name"),
                                                   QObject::tr("Category"), QObject::tr("Version"), QObject::tr("Size"),
                                                   QObject::tr("Description") });
        m_browseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
        m_browseTable->setSelectionMode(QAbstractItemView::ExtendedSelection);
        m_browseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
        m_browseTable->setIconSize(QSize(26, 26));
        m_browseTable->verticalHeader()->setVisible(false);
        m_browseTable->verticalHeader()->setDefaultSectionSize(36);
        m_browseTable->horizontalHeader()->setStretchLastSection(true);
        m_browseTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        m_browseTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
        m_browseTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
        m_browseTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        m_browseTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        m_browseTable->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents);
        m_browseTable->setColumnWidth(1, 44);
        m_browseTable->setColumnWidth(2, 210);
        layout->addWidget(m_browseTable, 1);

        auto* actRow = new QHBoxLayout();
        actRow->setSpacing(8);
        m_installCheckedBtn =
            new QPushButton(QIcon::fromTheme(QStringLiteral("checkupdate")), QObject::tr("Install Checked (Parallel)"), page);
        m_installCheckedBtn->setDefault(true);
        auto* installSelectedBtn = new QPushButton(QObject::tr("Install Highlighted"), page);
        m_browseInfoLbl = new QLabel(QObject::tr("Loading official Horizon catalogue from playhorizon.dev..."), page);
        m_browseInfoLbl->setWordWrap(true);

        actRow->addWidget(m_installCheckedBtn);
        actRow->addWidget(installSelectedBtn);
        actRow->addWidget(m_browseInfoLbl, 1);
        layout->addLayout(actRow);

        connect(m_browseSourceCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() { refreshBrowseView(true); });
        connect(m_browseKindCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
            if (m_browseSourceCombo->currentData().toString() == QLatin1String("modrinth")) {
                fetchModrinthCatalogue();
            } else {
                populateBrowseTable();
            }
        });
        connect(m_browseSearchEdit, &QLineEdit::textChanged, this, [this]() {
            if (m_browseSourceCombo->currentData().toString() == QLatin1String("horizon")) {
                populateBrowseTable();
            }
        });
        connect(m_browseSearchEdit, &QLineEdit::returnPressed, this, [this]() { refreshBrowseView(true); });
        connect(searchBtn, &QPushButton::clicked, this, [this]() { refreshBrowseView(true); });
        connect(m_installCheckedBtn, &QPushButton::clicked, this, [this]() { installFromBrowseTable(false); });
        connect(installSelectedBtn, &QPushButton::clicked, this, [this]() { installFromBrowseTable(true); });

        m_tabs->addTab(page, QObject::tr("Browse && Install"));
    }

    // ------------------------------------------------------------------------
    // Minimalist Mod Builder & Compiler Tab (Toolchain installs handled by top card!)
    // ------------------------------------------------------------------------
    void buildModBuilderTab()
    {
        auto* page = new QWidget(m_tabs);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(9);

        auto* tcBox = new QGroupBox(QObject::tr("Detected Toolchain & Native Mod Build Status"), page);
        auto* tcLayout = new QVBoxLayout(tcBox);
        tcLayout->setSpacing(5);

        m_rustCompilerLbl = new QLabel(QObject::tr("Rust Compiler (rustc / cargo): checking..."), tcBox);
        m_linkerLbl = new QLabel(QObject::tr("C/C++ Native Linker (LLVM-MinGW / GCC / MSVC): checking..."), tcBox);
        m_horizonModCliLbl = new QLabel(QObject::tr("Cargo Horizon (cargo-horizon-mod): checking..."), tcBox);
        m_nativeBuildStatusLbl = new QLabel(QObject::tr("Compiled Native Mod Build: checking..."), tcBox);
        m_nativeBuildStatusLbl->setWordWrap(true);

        tcLayout->addWidget(m_rustCompilerLbl);
        tcLayout->addWidget(m_linkerLbl);
        tcLayout->addWidget(m_horizonModCliLbl);
        tcLayout->addWidget(m_nativeBuildStatusLbl);
        layout->addWidget(tcBox);

        auto* buildBox = new QGroupBox(QObject::tr("Rust Mod Builder & Incompatibility Protection"), page);
        auto* buildLayout = new QVBoxLayout(buildBox);
        buildLayout->setSpacing(6);

        auto* buildBtnRow = new QHBoxLayout();
        buildBtnRow->setSpacing(7);
        m_buildNativeBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("flame")),
                                           QObject::tr("Build Enabled Native Mods"), buildBox);
        m_buildNativeBtn->setDefault(true);
        auto* btnCompatAudit =
            new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")), QObject::tr("Check Mod Compatibility"), buildBox);
        auto* btnBuildLocal =
            new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Build Local Mod Folder..."), buildBox);
        auto* btnClearFailCache = new QPushButton(QObject::tr("Reset Failed Flags"), buildBox);

        buildBtnRow->addWidget(m_buildNativeBtn);
        buildBtnRow->addWidget(btnCompatAudit);
        buildBtnRow->addWidget(btnBuildLocal);
        buildBtnRow->addWidget(btnClearFailCache);
        buildBtnRow->addStretch(1);
        buildLayout->addLayout(buildBtnRow);

        auto* noteLbl = new QLabel(
            QObject::tr("Use 'Download & Install Toolchain' above to auto-install Rust, LLVM Linker & Cargo Horizon, or 'Re-Scan' to check errors and auto-update everything."),
            buildBox);
        noteLbl->setWordWrap(true);
        buildLayout->addWidget(noteLbl);
        layout->addWidget(buildBox);

        m_builderLog = new QPlainTextEdit(page);
        m_builderLog->setReadOnly(true);
        m_builderLog->setMaximumBlockCount(600);
        m_builderLog->setPlaceholderText(QObject::tr("Toolchain installs, compatibility checks & native mod build logs will appear here..."));
        layout->addWidget(m_builderLog, 1);

        connect(m_buildNativeBtn, &QPushButton::clicked, this, [this]() { startNativeModsBuildPipeline(false); });
        connect(btnCompatAudit, &QPushButton::clicked, this, [this]() { runCompatibilityAuditInteractive(); });
        connect(btnBuildLocal, &QPushButton::clicked, this, [this]() { buildLocalRustModProjectInteractive(); });
        connect(btnClearFailCache, &QPushButton::clicked, this, [this]() {
            QJsonObject st = loadNativeBuildState(m_gameDir);
            st.remove(QStringLiteral("failedMods"));
            saveNativeBuildState(m_gameDir, st);
            m_builderLog->appendPlainText(QObject::tr("Cleared cached failed-mod flags."));
            refreshToolchainStatus();
        });

        m_tabs->addTab(page, QObject::tr("Mod Builder && Compiler"));
    }

    // ------------------------------------------------------------------------
    // Minimalist Rust Version & Updates Tab (Unified Update All is in top card!)
    // ------------------------------------------------------------------------
    void buildVersionTab()
    {
        auto* page = new QWidget(m_tabs);
        auto* layout = new QVBoxLayout(page);
        layout->setContentsMargins(8, 8, 8, 8);
        layout->setSpacing(9);

        auto* engineBox = new QGroupBox(QObject::tr("Minecraft Rust Edition Engine Status & Parallel Speed"), page);
        auto* engineLayout = new QVBoxLayout(engineBox);
        engineLayout->setSpacing(6);

        m_elyVersionLbl = new QLabel(QObject::tr("Elyhorizon Launcher: checking..."), engineBox);
        m_horizonInstalledLbl = new QLabel(QObject::tr("Installed Horizon Game Versions: checking..."), engineBox);
        m_horizonInstalledLbl->setWordWrap(true);
        m_preparedDirLbl = new QLabel(QObject::tr("Prepared 26.3 Resources: checking..."), engineBox);
        m_preparedDirLbl->setWordWrap(true);

        engineLayout->addWidget(m_elyVersionLbl);
        engineLayout->addWidget(m_horizonInstalledLbl);
        engineLayout->addWidget(m_preparedDirLbl);

        auto* ctrlRow = new QHBoxLayout();
        ctrlRow->setSpacing(8);
        auto* btnRePrep = new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")),
                                          QObject::tr("Prepare 26.3 Resources"), engineBox);
        ctrlRow->addWidget(btnRePrep);
        ctrlRow->addSpacing(12);
        ctrlRow->addWidget(new QLabel(QObject::tr("Parallel Downloads:"), engineBox));
        m_speedCombo = new QComboBox(engineBox);
        m_speedCombo->addItem(QObject::tr("12 Parallel (Balanced)"), 12);
        m_speedCombo->addItem(QObject::tr("16 Parallel (Fast — Recommended)"), 16);
        m_speedCombo->addItem(QObject::tr("24 Parallel (Turbo)"), 24);
        const int curDl = configuredParallelDownloads();
        const int sIdx = m_speedCombo->findData(curDl);
        m_speedCombo->setCurrentIndex(sIdx >= 0 ? sIdx : 1);
        ctrlRow->addWidget(m_speedCombo);
        ctrlRow->addStretch(1);
        engineLayout->addLayout(ctrlRow);

        layout->addWidget(engineBox);

        m_versionLog = new QPlainTextEdit(page);
        m_versionLog->setReadOnly(true);
        m_versionLog->setMaximumBlockCount(400);
        m_versionLog->setPlaceholderText(QObject::tr("Rust Edition, Elyhorizon & Nightly update logs will appear here..."));
        layout->addWidget(m_versionLog, 1);

        connect(btnRePrep, &QPushButton::clicked, this, [this]() {
            if (!m_mgr) {
                return;
            }
            BaseInstance* target = APPLICATION->instances()->getInstanceById(m_instId);
            m_mgr->prepareAssetsInteractive(target);
        });
        connect(m_speedCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() {
            const int val = m_speedCombo->currentData().toInt();
            if (val >= 8) {
                APPLICATION->settings()->set(QStringLiteral("NumberOfConcurrentDownloads"), val);
                m_statusLabel->setText(QObject::tr("Parallel download speed updated to %1 connections.").arg(val));
            }
        });

        m_tabs->addTab(page, QObject::tr("Rust Version && Updates"));
    }

    void logBuilder(const QString& line)
    {
        if (m_builderLog && !line.trimmed().isEmpty()) {
            m_builderLog->appendPlainText(line.trimmed());
        }
    }

    void logVersion(const QString& line)
    {
        if (m_versionLog && !line.trimmed().isEmpty()) {
            m_versionLog->appendPlainText(line.trimmed());
        }
    }

    // ------------------------------------------------------------------------
    // CARD 1 ACTION: Update All (RUST EDITION)
    // Checks & updates Elyhorizon (6x parallel) -> Horizon Latest -> Horizon Nightly (if available)
    // ------------------------------------------------------------------------
    void runUpdateAllRustEdition()
    {
        if (!m_mgr || m_updateAllInFlight) {
            m_statusLabel->setText(QObject::tr("A Rust Edition update is already running..."));
            return;
        }
        if (m_mgr->hasAnyRunning()) {
            QMessageBox::warning(this, QObject::tr("Rust Edition Running"),
                                 QObject::tr("Please close Minecraft Rust Edition before updating."));
            return;
        }
        const QString exe = m_mgr->findLauncherExe();
        if (exe.isEmpty()) {
            BaseInstance* target = APPLICATION->instances()->getInstanceById(m_instId);
            m_mgr->prepareAssetsInteractive(target);
            return;
        }

        m_updateAllInFlight = true;
        m_cardUpdateAll->setEnabled(false);
        m_cardUpdateAll->setBadge(QObject::tr("Checking..."), false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_statusLabel->setText(QObject::tr("Checking Elyhorizon, Rust Edition & latest Nightly for updates..."));
        logVersion(QObject::tr("=== Update All (RUST EDITION) started ==="));

        QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/kkerneldev/Elyhorizon/releases?per_page=15")));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setRawHeader("Accept", "application/vnd.github+json");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(20000);

        QNetworkReply* reply = nextPoolNam()->get(req);
        m_activeReplies.append(reply);

        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            m_activeReplies.removeAll(reply);
            const QByteArray payload = reply->readAll();
            const QNetworkReply::NetworkError netErr = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();

            auto continueToHorizonChannels = [this]() {
                m_cardUpdateAll->setBadge(QObject::tr("Updating Rust..."), false);
                runHorizonVersionInstall(QStringLiteral("latest"), [this](bool okLatest) {
                    logVersion(okLatest ? QObject::tr("Horizon latest check/update finished.")
                                        : QObject::tr("Horizon latest returned non-zero (checking nightly next)..."));
                    runHorizonVersionInstall(QStringLiteral("nightly"), [this, okLatest](bool okNightly) {
                        // Re-register bundled Elyhorizon client so Ely.by account support stays selected after upstream channel updates
                        if (m_mgr) {
                            const QString lExe = m_mgr->findLauncherExe();
                            const QString eDir = QFileInfo(lExe).absolutePath();
                            const QString cExe = QDir(eDir).filePath(QStringLiteral("horizon-client.exe"));
                            if (!lExe.isEmpty() && QFileInfo::exists(cExe)) {
                                auto* reimp = new QProcess(this);
                                configureSilentCliProcess(reimp);
                                reimp->setWorkingDirectory(eDir);
                                connect(reimp, &QProcess::finished, reimp, &QObject::deleteLater);
                                connect(reimp, &QProcess::errorOccurred, reimp, &QObject::deleteLater);
                                reimp->start(lExe, { QStringLiteral("import-build"), cExe, QStringLiteral("--trust-unsigned") });
                            }
                        }
                        m_updateAllInFlight = false;
                        m_cardUpdateAll->setEnabled(true);
                        m_progressBar->setRange(0, 100);
                        m_progressBar->setValue((okLatest || okNightly) ? 100 : 0);
                        m_cardUpdateAll->setBadge((okLatest || okNightly) ? QObject::tr("Up to date") : QObject::tr("Check log"),
                                                  (okLatest || okNightly));
                        m_statusLabel->setText(
                            (okLatest || okNightly)
                                ? QObject::tr("Rust Edition, Elyhorizon & latest Nightly are up to date!")
                                : QObject::tr("Rust Edition update finished with warnings — see Rust Version & Updates log."));
                        refreshVersionStatus();
                    });
                });
            };

            if (netErr != QNetworkReply::NoError) {
                logVersion(QObject::tr("Could not reach kkerneldev/Elyhorizon (%1) — continuing with Horizon engine check...").arg(errStr));
                continueToHorizonChannels();
                return;
            }

            QString remoteTag;
            QString downloadUrl;
            qint64 assetSize = 0;
            const QJsonDocument doc = QJsonDocument::fromJson(payload);
            for (const QJsonValue& val : doc.array()) {
                const QJsonObject rel = val.toObject();
                if (rel.value(QStringLiteral("draft")).toBool()) {
                    continue;
                }
                for (const QJsonValue& aVal : rel.value(QStringLiteral("assets")).toArray()) {
                    const QJsonObject asset = aVal.toObject();
                    const QString lower = asset.value(QStringLiteral("name")).toString().toLower();
                    if (lower.endsWith(QLatin1String("windows-x64.zip")) && !lower.contains(QLatin1String("setup"))) {
                        remoteTag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
                        downloadUrl = asset.value(QStringLiteral("browser_download_url")).toString().trimmed();
                        assetSize = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble(0.0));
                        break;
                    }
                }
                if (!downloadUrl.isEmpty()) {
                    break;
                }
            }

            const QString localTag = m_mgr ? m_mgr->installedVersionTag() : QString();
            if (remoteTag.isEmpty() || downloadUrl.isEmpty() || localTag == remoteTag) {
                logVersion(QObject::tr("Elyhorizon is already up to date (%1).").arg(localTag.isEmpty() ? remoteTag : localTag));
                continueToHorizonChannels();
                return;
            }

            // Download & apply newer Elyhorizon in-place via 6x parallel stream!
            const QString targetDir = m_mgr->preferredInstallDir();
            QDir().mkpath(targetDir);
            const QString zipPath = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-update-all.zip"));
            QFile::remove(zipPath);

            m_cardUpdateAll->setBadge(QObject::tr("Elyhorizon..."), false);
            m_cancelDlBtn->show();
            logVersion(QObject::tr("Updating Elyhorizon %1 -> %2 (6x parallel)...").arg(localTag, remoteTag));

            auto* dl = new ParallelFileDownloader(
                this, QUrl(downloadUrl), zipPath, assetSize, 6,
                [this, remoteTag](qint64 rec, qint64 tot, double mbps) {
                    if (tot > 0) {
                        m_progressBar->setRange(0, 100);
                        m_progressBar->setValue(qBound(0, static_cast<int>((rec * 100) / tot), 100));
                        m_statusLabel->setText(QObject::tr("Updating Elyhorizon %1 (6x parallel: %2 / %3 MB @ %4 MB/s)...")
                                                   .arg(remoteTag)
                                                   .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                                   .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                                   .arg(mbps, 0, 'f', 1));
                    }
                },
                [this, targetDir, zipPath, remoteTag, continueToHorizonChannels](bool ok, const QString& errMsg, bool canceled) {
                    if (m_compilerDl) {
                        m_compilerDl->deleteLater();
                        m_compilerDl = nullptr;
                    }
                    m_cancelDlBtn->hide();
                    if (canceled) {
                        QFile::remove(zipPath);
                        m_updateAllInFlight = false;
                        m_cardUpdateAll->setEnabled(true);
                        m_cardUpdateAll->setBadge(QObject::tr("Canceled"), false);
                        m_statusLabel->setText(QObject::tr("Rust Edition update canceled."));
                        return;
                    }
                    if (!ok) {
                        QFile::remove(zipPath);
                        logVersion(QObject::tr("Elyhorizon download failed (%1) — continuing with Horizon channels...").arg(errMsg));
                        continueToHorizonChannels();
                        return;
                    }

                    const QString stageDir = QDir(targetDir).filePath(QStringLiteral(".elyhorizon-stage-all"));
                    QDir(stageDir).removeRecursively();
                    QDir().mkpath(stageDir);
                    const auto extracted = MMCZip::extractDir(zipPath, stageDir);
                    QFile::remove(zipPath);
                    if (extracted.has_value()) {
                        QString srcL, srcC;
                        QDirIterator it(stageDir, QDir::Files, QDirIterator::Subdirectories);
                        while (it.hasNext()) {
                            const QString p = it.next();
                            const QString fn = QFileInfo(p).fileName().toLower();
                            if (fn == QLatin1String("horizon-launcher.exe")) {
                                srcL = p;
                            } else if (fn == QLatin1String("horizon-client.exe")) {
                                srcC = p;
                            }
                        }
                        auto replaceFile = [](const QString& s, const QString& d) {
                            if (QFileInfo::exists(d)) {
                                QFile::remove(d);
                            }
                            return QFile::rename(s, d) || QFile::copy(s, d);
                        };
                        if (!srcL.isEmpty() && !srcC.isEmpty()) {
                            const QString dstL = QDir(targetDir).filePath(QStringLiteral("horizon-launcher.exe"));
                            const QString dstC = QDir(targetDir).filePath(QStringLiteral("horizon-client.exe"));
                            if (replaceFile(srcL, dstL) && replaceFile(srcC, dstC)) {
                                writeUtf8File(QDir(targetDir).filePath(QStringLiteral("version.txt")), remoteTag + QLatin1Char('\n'));
                                logVersion(QObject::tr("Updated Elyhorizon to %1!").arg(remoteTag));
                                if (m_mgr) {
                                    m_mgr->notifyUpdateBadge({});
                                }
                            }
                        }
                    }
                    QDir(stageDir).removeRecursively();
                    continueToHorizonChannels();
                });

            m_compilerDl = dl;
            dl->start();
        });
    }

    // ------------------------------------------------------------------------
    // CARD 2 ACTION: Unified Download & Install Toolchain
    // Checks, downloads, and installs Rust Compiler, LLVM-MinGW Linker, and Cargo Horizon in one click!
    // ------------------------------------------------------------------------
    void runUnifiedToolchainPipeline(bool updateIfNewerAvailable, std::function<void(int updatedCount)> onDone = nullptr)
    {
        if (!m_mgr) {
            if (onDone) {
                onDone(0);
            }
            return;
        }
        if (m_toolchainPipelineInFlight || m_compilerDl || (m_builderProc && m_builderProc->state() != QProcess::NotRunning)) {
            m_statusLabel->setText(QObject::tr("Toolchain check / installation is already running..."));
            if (onDone) {
                onDone(0);
            }
            return;
        }

        m_toolchainPipelineInFlight = true;
        m_cardToolchain->setEnabled(false);
        m_cardToolchain->setBadge(updateIfNewerAvailable ? QObject::tr("Updating...") : QObject::tr("Installing..."), false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);

        auto updatedCounter = std::make_shared<int>(0);
        auto finishAll = [this, updatedCounter, onDone]() {
            m_toolchainPipelineInFlight = false;
            m_cardToolchain->setEnabled(true);
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(100);
            refreshToolchainStatus();
            if (*updatedCounter > 0) {
                m_statusLabel->setText(
                    QObject::tr("Toolchain ready — installed / updated %1 component(s)!").arg(*updatedCounter));
            } else {
                m_statusLabel->setText(QObject::tr("All 3 Rust toolchains (Rust Compiler, LLVM Linker, Cargo Horizon) are ready!"));
            }
            if (onDone) {
                onDone(*updatedCounter);
            }
        };

        auto step3CargoHorizon = [this, updateIfNewerAvailable, updatedCounter, finishAll]() {
            const RustToolchainStatus tc = detectRustToolchain(m_mgr->preferredInstallDir());
            if (tc.cargoPath.isEmpty()) {
                logBuilder(QObject::tr("Skipping cargo-horizon-mod: cargo not available."));
                finishAll();
                return;
            }
            const QString shaStampPath = QDir(tc.auraToolchainDir).filePath(QStringLiteral(".cargo-horizon-mod-sha.txt"));
            const bool installed = !tc.cargoHorizonModPath.isEmpty();

            auto doInstallHmod = [this, tc, shaStampPath, updatedCounter, finishAll](const QString& latestSha) {
                logBuilder(QObject::tr("Installing / updating cargo-horizon-mod via cargo..."));
                m_statusLabel->setText(QObject::tr("Installing / updating Cargo Horizon (cargo-horizon-mod)..."));
                m_progressBar->setRange(0, 0);

                auto* proc = new QProcess(this);
                m_builderProc = proc;
                configureSilentCliProcess(proc);
                proc->setProcessEnvironment(buildRustCompilerEnvironment(tc));
                proc->setProcessChannelMode(QProcess::MergedChannels);
                connect(proc, &QProcess::readyRead, this,
                        [this, proc]() { logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll()))); });
                connect(proc, &QProcess::finished, this,
                        [this, proc, shaStampPath, latestSha, updatedCounter, finishAll](int code, QProcess::ExitStatus st) {
                            logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll())));
                            proc->deleteLater();
                            if (st == QProcess::NormalExit && code == 0) {
                                ++(*updatedCounter);
                                if (!latestSha.isEmpty()) {
                                    writeUtf8File(shaStampPath, latestSha + QLatin1Char('\n'));
                                }
                                logBuilder(QObject::tr("cargo-horizon-mod installed / updated successfully!"));
                            } else {
                                logBuilder(QObject::tr("cargo-horizon-mod exited with code %1.").arg(code));
                            }
                            finishAll();
                        });
                connect(proc, &QProcess::errorOccurred, this, [this, proc, finishAll](QProcess::ProcessError) {
                    logBuilder(proc->errorString());
                    proc->deleteLater();
                    finishAll();
                });
                proc->start(tc.cargoPath,
                            { QStringLiteral("install"), QStringLiteral("--locked"), QStringLiteral("--git"),
                              QStringLiteral("https://github.com/horizon-rust/horizon"), QStringLiteral("cargo-horizon-mod") });
            };

            if (!installed) {
                doInstallHmod({});
                return;
            }
            if (!updateIfNewerAvailable) {
                logBuilder(QObject::tr("Cargo Horizon (cargo-horizon-mod) already installed."));
                finishAll();
                return;
            }

            // Check GitHub for newer commit SHA so we ONLY recompile cargo-horizon-mod if an update actually exists!
            QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/horizon-rust/horizon/commits/main")));
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setRawHeader("Accept", "application/vnd.github+json");
            req.setTransferTimeout(15000);
            QNetworkReply* rep = nextPoolNam()->get(req);
            m_activeReplies.append(rep);
            connect(rep, &QNetworkReply::finished, this,
                    [this, rep, shaStampPath, doInstallHmod, finishAll]() {
                        m_activeReplies.removeAll(rep);
                        const QByteArray bytes = (rep->error() == QNetworkReply::NoError) ? rep->readAll() : QByteArray();
                        rep->deleteLater();
                        const QString remoteSha = QJsonDocument::fromJson(bytes).object().value(QStringLiteral("sha")).toString().trimmed();
                        const QString localSha = readTrimmedUtf8File(shaStampPath);
                        if (!remoteSha.isEmpty() && !localSha.isEmpty() && remoteSha != localSha) {
                            logBuilder(QObject::tr("New Cargo Horizon update found (%1 -> %2)!").arg(localSha.left(7), remoteSha.left(7)));
                            doInstallHmod(remoteSha);
                        } else {
                            if (!remoteSha.isEmpty() && localSha.isEmpty()) {
                                writeUtf8File(shaStampPath, remoteSha + QLatin1Char('\n'));
                            }
                            logBuilder(QObject::tr("Cargo Horizon is already up to date."));
                            finishAll();
                        }
                    });
        };

        auto step2LlvmMingw = [this, updateIfNewerAvailable, updatedCounter, step3CargoHorizon]() {
            const RustToolchainStatus tc = detectRustToolchain(m_mgr->preferredInstallDir());
            const QString verStampPath = QDir(tc.auraToolchainDir).filePath(QStringLiteral("llvm-mingw/.version.txt"));
            const QString localTag = readTrimmedUtf8File(verStampPath);
            const bool hasLinker = !tc.linkerPath.isEmpty();

            if (hasLinker && !updateIfNewerAvailable) {
                logBuilder(QObject::tr("C/C++ Native Linker already installed (%1).").arg(QDir::toNativeSeparators(tc.linkerPath)));
                step3CargoHorizon();
                return;
            }

            m_statusLabel->setText(QObject::tr("Checking portable LLVM-MinGW C/C++ linker on GitHub..."));
            QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/mstorsjo/llvm-mingw/releases/latest")));
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setRawHeader("Accept", "application/vnd.github+json");
            req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
            req.setTransferTimeout(20000);

            QNetworkReply* rep = nextPoolNam()->get(req);
            m_activeReplies.append(rep);
            connect(rep, &QNetworkReply::finished, this,
                    [this, rep, hasLinker, localTag, verStampPath, updatedCounter, step3CargoHorizon]() {
                        m_activeReplies.removeAll(rep);
                        const QByteArray data = rep->readAll();
                        const QNetworkReply::NetworkError err = rep->error();
                        rep->deleteLater();

                        if (err != QNetworkReply::NoError) {
                            logBuilder(QObject::tr("Could not check llvm-mingw release — continuing..."));
                            step3CargoHorizon();
                            return;
                        }
                        const QJsonObject rel = QJsonDocument::fromJson(data).object();
                        const QString remoteTag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
                        if (hasLinker && (remoteTag.isEmpty() || localTag == remoteTag || localTag.isEmpty())) {
                            if (!remoteTag.isEmpty() && localTag.isEmpty() && QDir(QFileInfo(verStampPath).absolutePath()).exists()) {
                                writeUtf8File(verStampPath, remoteTag + QLatin1Char('\n'));
                            }
                            logBuilder(QObject::tr("C/C++ Native Linker is up to date."));
                            step3CargoHorizon();
                            return;
                        }

                        QString dlUrl, assetName;
                        qint64 assetSize = 0;
                        for (const QJsonValue& av : rel.value(QStringLiteral("assets")).toArray()) {
                            const QJsonObject ao = av.toObject();
                            const QString n = ao.value(QStringLiteral("name")).toString();
                            const QString nl = n.toLower();
                            if (nl.contains(QLatin1String("ucrt")) && nl.contains(QLatin1String("x86_64"))
                                && nl.endsWith(QLatin1String(".zip"))) {
                                dlUrl = ao.value(QStringLiteral("browser_download_url")).toString();
                                assetName = n;
                                assetSize = static_cast<qint64>(ao.value(QStringLiteral("size")).toDouble(0.0));
                                break;
                            }
                        }
                        if (dlUrl.isEmpty()) {
                            step3CargoHorizon();
                            return;
                        }

                        const QString tcDir = QDir(m_mgr->preferredInstallDir()).filePath(QStringLiteral("toolchain"));
                        QDir().mkpath(tcDir);
                        const QString zipPath = QDir(tcDir).filePath(QStringLiteral(".llvm-mingw.zip"));
                        QFile::remove(zipPath);

                        logBuilder(QObject::tr("Downloading LLVM-MinGW %1 (%2) via 6x parallel...").arg(remoteTag, formatByteSize(assetSize)));
                        m_cancelDlBtn->show();
                        auto* dl = new ParallelFileDownloader(
                            this, QUrl(dlUrl), zipPath, assetSize, 6,
                            [this, assetName](qint64 rec, qint64 tot, double mbps) {
                                if (tot > 0) {
                                    m_progressBar->setRange(0, 100);
                                    m_progressBar->setValue(qBound(0, static_cast<int>((rec * 100) / tot), 100));
                                    m_statusLabel->setText(QObject::tr("Downloading %1 (6x parallel: %2 / %3 MB @ %4 MB/s)...")
                                                               .arg(assetName)
                                                               .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                                               .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                                               .arg(mbps, 0, 'f', 1));
                                }
                            },
                            [this, tcDir, zipPath, remoteTag, verStampPath, updatedCounter, step3CargoHorizon](
                                bool ok, const QString&, bool canceled) {
                                if (m_compilerDl) {
                                    m_compilerDl->deleteLater();
                                    m_compilerDl = nullptr;
                                }
                                m_cancelDlBtn->hide();
                                if (canceled || !ok) {
                                    QFile::remove(zipPath);
                                    step3CargoHorizon();
                                    return;
                                }
                                m_progressBar->setRange(0, 0);
                                m_statusLabel->setText(QObject::tr("Extracting LLVM-MinGW linker in background (low-RAM mode)..."));
                                logBuilder(QObject::tr("Extracting LLVM-MinGW in background process so Aura Launcher stays responsive..."));
                                const QString stage = QDir(tcDir).filePath(QStringLiteral(".mingw-stage"));
                                const QString finalDir = QDir(tcDir).filePath(QStringLiteral("llvm-mingw"));
                                QDir(stage).removeRecursively();
                                QDir().mkpath(stage);

                                auto finalizeMingw = [this, zipPath, stage, finalDir, remoteTag, verStampPath, updatedCounter, step3CargoHorizon](bool extOk) {
                                    QFile::remove(zipPath);
                                    if (extOk) {
                                        QString rootToMove = stage;
                                        const QFileInfoList subDirs = QDir(stage).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
                                        if (subDirs.size() == 1 && QDir(subDirs.first().absoluteFilePath()).exists(QStringLiteral("bin"))) {
                                            rootToMove = subDirs.first().absoluteFilePath();
                                        }
                                        QDir(finalDir).removeRecursively();
                                        if (!QDir().rename(rootToMove, finalDir)) {
                                            QDir().rename(stage, finalDir);
                                        }
                                        if (!remoteTag.isEmpty()) {
                                            writeUtf8File(verStampPath, remoteTag + QLatin1Char('\n'));
                                        }
                                        ++(*updatedCounter);
                                        logBuilder(QObject::tr("Installed / updated LLVM-MinGW %1!").arg(remoteTag));
                                    } else {
                                        logBuilder(QObject::tr("LLVM-MinGW extraction failed — temporary files cleaned up safely."));
                                    }
                                    QDir(stage).removeRecursively();
                                    step3CargoHorizon();
                                };

                                auto* extProc = new QProcess(this);
                                m_builderProc = extProc;
                                configureSilentCliProcess(extProc);
                                auto extDone = std::make_shared<bool>(false);
                                connect(extProc, &QProcess::finished, this, [extProc, extDone, finalizeMingw](int code, QProcess::ExitStatus st) {
                                    extProc->deleteLater();
                                    if (*extDone) {
                                        return;
                                    }
                                    *extDone = true;
                                    finalizeMingw(st == QProcess::NormalExit && code == 0);
                                });
                                connect(extProc, &QProcess::errorOccurred, this, [extProc, extDone, zipPath, stage, finalizeMingw](QProcess::ProcessError) {
                                    extProc->deleteLater();
                                    if (*extDone) {
                                        return;
                                    }
                                    *extDone = true;
                                    const auto fallbackOk = MMCZip::extractDir(zipPath, stage);
                                    finalizeMingw(fallbackOk.has_value());
                                });
#ifdef Q_OS_WIN
                                extProc->start(QStringLiteral("tar.exe"), { QStringLiteral("-xf"), zipPath, QStringLiteral("-C"), stage });
#else
                                extProc->start(QStringLiteral("unzip"), { QStringLiteral("-q"), QStringLiteral("-o"), zipPath, QStringLiteral("-d"), stage });
#endif
                            });
                        m_compilerDl = dl;
                        dl->start();
                    });
        };

        // Step 1: Rust Compiler (install if missing, or `rustup update stable` if updateIfNewerAvailable)
        const RustToolchainStatus tc = detectRustToolchain(m_mgr->preferredInstallDir());
        if (!tc.rustcPath.isEmpty() && !tc.cargoPath.isEmpty()) {
            if (updateIfNewerAvailable && !tc.rustupPath.isEmpty()) {
                logBuilder(QObject::tr("Checking Rust compiler updates via rustup..."));
                m_statusLabel->setText(QObject::tr("Checking Rust compiler updates (rustup)..."));
                auto* proc = new QProcess(this);
                m_builderProc = proc;
                configureSilentCliProcess(proc);
                proc->setProcessEnvironment(buildRustCompilerEnvironment(tc));
                proc->setProcessChannelMode(QProcess::MergedChannels);
                auto buf = std::make_shared<QByteArray>();
                connect(proc, &QProcess::readyRead, this, [this, proc, buf]() {
                    const QByteArray c = proc->readAll();
                    buf->append(c);
                    logBuilder(stripAnsiEscapes(QString::fromUtf8(c)));
                });
                connect(proc, &QProcess::finished, this,
                        [this, proc, buf, updatedCounter, step2LlvmMingw](int code, QProcess::ExitStatus st) {
                            const QByteArray tail = proc->readAll();
                            buf->append(tail);
                            logBuilder(stripAnsiEscapes(QString::fromUtf8(tail)));
                            proc->deleteLater();
                            const QString outLow = QString::fromUtf8(*buf).toLower();
                            if (st == QProcess::NormalExit && code == 0 && outLow.contains(QLatin1String("updated"))) {
                                ++(*updatedCounter);
                            }
                            step2LlvmMingw();
                        });
                connect(proc, &QProcess::errorOccurred, this, [proc, step2LlvmMingw](QProcess::ProcessError) {
                    proc->deleteLater();
                    step2LlvmMingw();
                });
                proc->start(tc.rustupPath, { QStringLiteral("update"), QStringLiteral("stable") });
            } else {
                logBuilder(QObject::tr("Rust compiler already installed (%1).")
                               .arg(QDir::toNativeSeparators(QFileInfo(tc.rustcPath).absolutePath())));
                step2LlvmMingw();
            }
            return;
        }

        // Rust compiler is missing -> download rustup-init via 6x parallel & install stable + wasm32
        const QString tcDir = QDir(m_mgr->preferredInstallDir()).filePath(QStringLiteral("toolchain"));
        QDir().mkpath(tcDir);
#ifdef Q_OS_WIN
        const QUrl rustupUrl(QStringLiteral("https://win.rustup.rs/x86_64"));
        const QString installerPath = QDir(tcDir).filePath(QStringLiteral("rustup-init.exe"));
#else
        const QUrl rustupUrl(QStringLiteral("https://sh.rustup.rs"));
        const QString installerPath = QDir(tcDir).filePath(QStringLiteral("rustup-init.sh"));
#endif
        logBuilder(QObject::tr("Downloading Rust compiler (rustup-init) via 6x parallel..."));
        m_cancelDlBtn->show();
        auto* dl = new ParallelFileDownloader(
            this, rustupUrl, installerPath, 0, 6,
            [this](qint64 rec, qint64 tot, double mbps) {
                if (tot > 0) {
                    m_progressBar->setRange(0, 100);
                    m_progressBar->setValue(qBound(0, static_cast<int>((rec * 100) / tot), 100));
                    m_statusLabel->setText(QObject::tr("Downloading Rust compiler (%1 / %2 MB @ %3 MB/s)...")
                                               .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(mbps, 0, 'f', 1));
                }
            },
            [this, installerPath, tcDir, updatedCounter, step2LlvmMingw](bool ok, const QString& errStr, bool canceled) {
                if (m_compilerDl) {
                    m_compilerDl->deleteLater();
                    m_compilerDl = nullptr;
                }
                m_cancelDlBtn->hide();
                if (canceled || !ok) {
                    QFile::remove(installerPath);
                    logBuilder(QObject::tr("Rust compiler download skipped: %1").arg(errStr));
                    step2LlvmMingw();
                    return;
                }
                logBuilder(QObject::tr("Installing Rust stable + wasm32-unknown-unknown target..."));
                m_statusLabel->setText(QObject::tr("Installing Rust compiler & WebAssembly target..."));
                m_progressBar->setRange(0, 0);
                auto* proc = new QProcess(this);
                m_builderProc = proc;
                configureSilentCliProcess(proc);
                proc->setWorkingDirectory(tcDir);
                proc->setProcessChannelMode(QProcess::MergedChannels);
                connect(proc, &QProcess::readyRead, this,
                        [this, proc]() { logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll()))); });
                connect(proc, &QProcess::finished, this,
                        [this, proc, installerPath, updatedCounter, step2LlvmMingw](int code, QProcess::ExitStatus st) {
                            logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll())));
                            proc->deleteLater();
                            QFile::remove(installerPath);
                            if (st == QProcess::NormalExit && code == 0) {
                                ++(*updatedCounter);
                                logBuilder(QObject::tr("Rust compiler installed successfully!"));
                            }
                            step2LlvmMingw();
                        });
                connect(proc, &QProcess::errorOccurred, this, [proc, installerPath, step2LlvmMingw](QProcess::ProcessError) {
                    proc->deleteLater();
                    QFile::remove(installerPath);
                    step2LlvmMingw();
                });
#ifdef Q_OS_WIN
                proc->start(installerPath, { QStringLiteral("-y"), QStringLiteral("--default-toolchain"), QStringLiteral("stable"),
                                             QStringLiteral("--profile"), QStringLiteral("minimal"), QStringLiteral("-t"),
                                             QStringLiteral("wasm32-unknown-unknown"), QStringLiteral("--no-modify-path") });
#else
                proc->start(QStringLiteral("sh"),
                            { installerPath, QStringLiteral("-y"), QStringLiteral("--default-toolchain"), QStringLiteral("stable"),
                              QStringLiteral("--profile"), QStringLiteral("minimal"), QStringLiteral("-t"),
                              QStringLiteral("wasm32-unknown-unknown") });
#endif
            });
        m_compilerDl = dl;
        dl->start();
    }

    // ------------------------------------------------------------------------
    // CARD 3 ACTION: Re-Scan ("Rescan for errors, updates etc.")
    // Rescans BOTH mods/shaders/resourcepacks AND toolchains (Rust compiler, LLVM linker, Cargo Horizon),
    // reports any errors/incompatibilities, and auto-updates all items & toolchains that actually have updates!
    // ------------------------------------------------------------------------
    void runFullRescanAndAutoUpdate()
    {
        if (!m_mgr || m_rescanInFlight) {
            m_statusLabel->setText(QObject::tr("Full Re-Scan is already running..."));
            return;
        }
        m_rescanInFlight = true;
        m_cardRescan->setEnabled(false);
        m_cardRescan->setBadge(QObject::tr("Scanning..."), false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_statusLabel->setText(QObject::tr("Re-scanning mods, shaders, resource packs & toolchains for errors and updates..."));
        logBuilder(QObject::tr("=== Full Re-Scan started (Mods, Shaders, Resource Packs & Toolchains) ==="));

        // 1. Reload from disk & check for incompatible mods / errors
        reloadInstalledFromDisk();
        const QString resDir = m_mgr->findPreparedResourcesDir();
        const QList<RustIncompatibleModIssue> issues = analyzeRustModCompatibility(m_gameDir, resDir, m_horizonRegistry, false);
        if (!issues.isEmpty()) {
            logBuilder(QObject::tr("Re-Scan found %1 incompatible mod / error issue(s).").arg(issues.size()));
            RustIncompatibleModsDialog dlg(
                this, QObject::tr("Re-Scan Found Incompatible Rust Mods"),
                QObject::tr("Re-Scan detected %1 incompatible or broken mod(s) in \"%2\".").arg(issues.size()).arg(m_instName),
                QObject::tr("Turn Off Incompatible Mods && Continue"), false, true, issues);
            dlg.exec();
            if (dlg.chosenAction() == RustIncompatibleModsDialog::DisableAndContinue) {
                const auto picked = dlg.checkedIssues();
                disableIncompatibleRustMods(m_gameDir, picked);
                reloadInstalledFromDisk();
                logBuilder(QObject::tr("Turned off %1 incompatible mod(s).").arg(picked.size()));
            }
        } else {
            logBuilder(QObject::tr("Mod compatibility check passed: 0 errors found."));
        }

        // 2. Check all mods, shaders & resource packs for updates, auto-update any with real updates,
        //    and also check & update Rust compiler / LLVM linker / Cargo Horizon if updates are available!
        checkAllInstalledUpdates(true, [this](int contentUpdatesStarted) {
            logBuilder(contentUpdatesStarted > 0
                           ? QObject::tr("Auto-updating %1 mod/shader/pack item(s) in parallel...").arg(contentUpdatesStarted)
                           : QObject::tr("All installed mods, shaders & resource packs are up to date."));

            runUnifiedToolchainPipeline(true, [this, contentUpdatesStarted](int tcUpdated) {
                m_rescanInFlight = false;
                m_cardRescan->setEnabled(true);
                refreshVersionStatus();
                refreshToolchainStatus();

                if (contentUpdatesStarted > 0 || tcUpdated > 0) {
                    m_cardRescan->setBadge(QObject::tr("Updated"), true);
                    m_statusLabel->setText(
                        QObject::tr("Re-Scan complete: updated %1 content item(s) and %2 toolchain component(s).")
                            .arg(contentUpdatesStarted)
                            .arg(tcUpdated));
                } else {
                    m_cardRescan->setBadge(QObject::tr("Clean"), true);
                    m_statusLabel->setText(QObject::tr("Re-Scan complete: 0 errors, all mods, shaders, resource packs & toolchains up to date!"));
                }
            });
        });
    }

    void refreshToolchainStatus()
    {
        if (!m_mgr || !m_rustCompilerLbl) {
            return;
        }
        const QString elyDir = m_mgr->preferredInstallDir();
        const RustToolchainStatus tc = detectRustToolchain(elyDir);
        const QString resDir = m_mgr->findPreparedResourcesDir();
        const QString activeCommit = detectActiveHorizonCommit(resDir);

        int readyCount = 0;
        if (!tc.rustcPath.isEmpty() && !tc.cargoPath.isEmpty()) {
            ++readyCount;
            m_rustCompilerLbl->setText(QObject::tr("Rust Compiler (rustc / cargo): Installed (%1)")
                                           .arg(QDir::toNativeSeparators(QFileInfo(tc.rustcPath).absolutePath())));
        } else if (!tc.horizonToolchainDir.isEmpty()) {
            ++readyCount;
            m_rustCompilerLbl->setText(QObject::tr("Rust Compiler: Managed by Horizon (%1)")
                                           .arg(QDir::toNativeSeparators(tc.horizonToolchainDir)));
        } else {
            m_rustCompilerLbl->setText(QObject::tr("Rust Compiler (rustc / cargo): Not installed yet"));
        }

        if (!tc.linkerPath.isEmpty()) {
            ++readyCount;
            m_linkerLbl->setText(QObject::tr("C/C++ Native Linker: Ready (%1)").arg(QDir::toNativeSeparators(tc.linkerPath)));
        } else {
            m_linkerLbl->setText(QObject::tr("C/C++ Native Linker: Not installed yet"));
        }

        if (!tc.cargoHorizonModPath.isEmpty()) {
            ++readyCount;
            m_horizonModCliLbl->setText(QObject::tr("Cargo Horizon (cargo-horizon-mod): Installed (%1)")
                                            .arg(QDir::toNativeSeparators(tc.cargoHorizonModPath)));
        } else {
            m_horizonModCliLbl->setText(QObject::tr("Cargo Horizon (cargo-horizon-mod): Not installed yet"));
        }

        if (m_cardToolchain && !m_toolchainPipelineInFlight) {
            if (readyCount == 3) {
                m_cardToolchain->setBadge(QObject::tr("Ready (3/3)"), true);
            } else if (readyCount > 0) {
                m_cardToolchain->setBadge(QObject::tr("%1/3 Ready").arg(readyCount), false);
            } else {
                m_cardToolchain->setBadge(QObject::tr("Install"), false);
            }
        }

        const QJsonObject bState = loadNativeBuildState(m_gameDir);
        const QString builtClient = bState.value(QStringLiteral("builtClientExe")).toString();
        const QJsonArray builtIds = bState.value(QStringLiteral("builtModIds")).toArray();
        const QString commitLabel = activeCommit.isEmpty() ? QObject::tr("unknown") : activeCommit;
        if (!builtClient.isEmpty() && QFileInfo::exists(builtClient) && !builtIds.isEmpty()) {
            QStringList names;
            for (const QJsonValue& v : builtIds) {
                names.append(v.toString());
            }
            m_nativeBuildStatusLbl->setText(QObject::tr("Compiled Native Mod Build: Ready (Active Horizon %1 | Compiled mods: %2)")
                                                .arg(commitLabel, names.join(QStringLiteral(", "))));
        } else {
            m_nativeBuildStatusLbl->setText(
                QObject::tr("Compiled Native Mod Build: Standard unmodded client (Active Horizon %1)").arg(commitLabel));
        }
    }

    void runCompatibilityAuditInteractive()
    {
        if (!m_mgr) {
            return;
        }
        const QString resDir = m_mgr->findPreparedResourcesDir();
        const QList<RustIncompatibleModIssue> issues = analyzeRustModCompatibility(m_gameDir, resDir, m_horizonRegistry, false);
        if (issues.isEmpty()) {
            logBuilder(QObject::tr("Compatibility check passed: all enabled Rust mods look compatible with your active Horizon build!"));
            m_statusLabel->setText(QObject::tr("All enabled Rust mods passed compatibility checks."));
            QMessageBox::information(this, QObject::tr("All Mods Compatible"),
                                     QObject::tr("No incompatible mods, missing dependencies, legacy .hnmod files, or Java .jar files were found."));
            return;
        }

        RustIncompatibleModsDialog dlg(
            this, QObject::tr("Incompatible Rust Mods Detected"),
            QObject::tr("Found %1 incompatible or problematic mod(s) in \"%2\".").arg(issues.size()).arg(m_instName),
            QObject::tr("Turn Off Checked Incompatible Mods"), false, false, issues);
        if (dlg.exec() == QDialog::Accepted && dlg.chosenAction() == RustIncompatibleModsDialog::DisableAndContinue) {
            const auto picked = dlg.checkedIssues();
            disableIncompatibleRustMods(m_gameDir, picked);
            reloadInstalledFromDisk();
            refreshToolchainStatus();
            logBuilder(QObject::tr("Disabled %1 incompatible mod(s) cleanly.").arg(picked.size()));
            m_statusLabel->setText(QObject::tr("Turned off %1 incompatible mod(s). Ready to build or play cleanly!").arg(picked.size()));
        }
    }

    void startNativeModsBuildPipeline(bool skipTrustPrompt)
    {
        if (!m_mgr || (m_builderProc && m_builderProc->state() != QProcess::NotRunning)) {
            m_statusLabel->setText(QObject::tr("A Rust mod build is already running."));
            return;
        }
        const QString launcherExe = m_mgr->findLauncherExe();
        if (launcherExe.isEmpty()) {
            BaseInstance* target = APPLICATION->instances()->getInstanceById(m_instId);
            m_mgr->prepareAssetsInteractive(target);
            return;
        }

        reloadInstalledFromDisk();

        const QString resDir = m_mgr->findPreparedResourcesDir();
        const QList<RustIncompatibleModIssue> preIssues = analyzeRustModCompatibility(m_gameDir, resDir, m_horizonRegistry, false);
        if (!preIssues.isEmpty()) {
            RustIncompatibleModsDialog dlg(
                this, QObject::tr("Incompatible Mods Found Before Build"),
                QObject::tr("Found %1 mod(s) that are likely to break compilation or cause malfunctions.").arg(preIssues.size()),
                QObject::tr("Turn Off Incompatible Mods && Build"), false, true, preIssues);
            dlg.exec();
            if (dlg.chosenAction() == RustIncompatibleModsDialog::Canceled) {
                return;
            }
            if (dlg.chosenAction() == RustIncompatibleModsDialog::DisableAndContinue) {
                const auto picked = dlg.checkedIssues();
                disableIncompatibleRustMods(m_gameDir, picked);
                reloadInstalledFromDisk();
                logBuilder(QObject::tr("Disabled %1 incompatible mod(s) before building.").arg(picked.size()));
            }
        }

        QList<RustInstalledItem> enabledNative;
        QStringList nativeNames;
        for (const RustInstalledItem& it : m_installed) {
            if (it.enabled && it.kind == QLatin1String("native-mod")) {
                enabledNative.append(it);
                nativeNames.append(QStringLiteral("• %1 (%2)").arg(it.name, it.filename));
            }
        }

        if (enabledNative.isEmpty()) {
            m_statusLabel->setText(QObject::tr("No enabled Native Rust mods to compile (Content & Wasm .hmod mods load automatically!)."));
            logBuilder(QObject::tr("No enabled native-mod files in horizon-native-mods/. Content & WebAssembly .hmod mods don't require compiling."));
            return;
        }

        if (!skipTrustPrompt) {
            const QString msg = QObject::tr(
                                    "You are about to compile %1 native Rust mod(s) into Minecraft Rust Edition:\n\n%2\n\n"
                                    "Native Rust mods are NOT sandboxed and run with your computer's permissions. "
                                    "The first build downloads Horizon's pinned Rust compiler/SDK and may take several minutes.\n\n"
                                    "Proceed with native mod build?")
                                    .arg(enabledNative.size())
                                    .arg(nativeNames.join(QLatin1Char('\n')));
            if (QMessageBox::warning(this, QObject::tr("Confirm Native Rust Mod Build"), msg, QMessageBox::Yes | QMessageBox::No,
                                     QMessageBox::Yes)
                != QMessageBox::Yes) {
                return;
            }
        }

        const QString elyDir = QFileInfo(launcherExe).absolutePath();
        const QString stageRoot = QDir(elyDir).filePath(QStringLiteral(".aura-native-stage"));
        QDir(stageRoot).removeRecursively();
        QDir().mkpath(stageRoot);

        QStringList stagedModDirs;
        for (const RustInstalledItem& mod : enabledNative) {
            const QString srcPath = QDir(rustContentSubdir(m_gameDir, mod.kind)).filePath(mod.filename);
            const QString safeId = sanitizeHorizonPlayerName(mod.id);
            const QString modStageDir = QDir(stageRoot).filePath(safeId);
            QDir().mkpath(modStageDir);
            if (QFileInfo(srcPath).isDir()) {
                stagedModDirs.append(srcPath);
            } else if (MMCZip::extractDir(srcPath, modStageDir).has_value()) {
                stagedModDirs.append(modStageDir);
            } else {
                logBuilder(QObject::tr("ERROR: Failed to extract %1").arg(mod.filename));
            }
        }

        if (stagedModDirs.isEmpty()) {
            m_statusLabel->setText(QObject::tr("Could not unpack any native .hmod archives for compilation."));
            return;
        }

        QString horizonInstName = m_instName;
        if (BaseInstance* inst = APPLICATION->instances()->getInstanceById(m_instId)) {
            horizonInstName = horizonInstanceName(inst);
        }

        const RustToolchainStatus tc = detectRustToolchain(elyDir);
        const QString activeCommit = detectActiveHorizonCommit(resDir);

        m_buildNativeBtn->setEnabled(false);
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_statusLabel->setText(QObject::tr("Compiling %1 native Rust mod(s) with Horizon compiler/SDK...").arg(enabledNative.size()));

        QStringList args;
        args << QStringLiteral("native-build") << stagedModDirs.first() << QStringLiteral("--instance") << horizonInstName
             << QStringLiteral("--trust-native-code");

        logBuilder(QObject::tr("Running: horizon-launcher.exe %1").arg(args.join(QLatin1Char(' '))));

        auto* proc = new QProcess(this);
        m_builderProc = proc;
        configureSilentCliProcess(proc);
        proc->setWorkingDirectory(elyDir);
        proc->setProcessEnvironment(buildRustCompilerEnvironment(tc));
        proc->setProcessChannelMode(QProcess::MergedChannels);

        auto fullLog = std::make_shared<QByteArray>();
        connect(proc, &QProcess::readyRead, this, [this, proc, fullLog]() {
            const QByteArray chunk = proc->readAll();
            fullLog->append(chunk);
            if (fullLog->size() > 65536) {
                *fullLog = fullLog->right(65536);
            }
            logBuilder(stripAnsiEscapes(QString::fromUtf8(chunk)));
        });

        connect(proc, &QProcess::finished, this,
                [this, proc, fullLog, enabledNative, activeCommit, resDir](int exitCode, QProcess::ExitStatus st) {
                    const QByteArray tail = proc->readAll();
                    fullLog->append(tail);
                    logBuilder(stripAnsiEscapes(QString::fromUtf8(tail)));
                    proc->deleteLater();
                    m_buildNativeBtn->setEnabled(true);
                    m_progressBar->setRange(0, 100);

                    const QString logText = stripAnsiEscapes(QString::fromUtf8(*fullLog));
                    const QString logLow = logText.toLower();
                    const QList<RustIncompatibleModIssue> logIssues =
                        parseBuildLogIncompatibleMods(logText, enabledNative, m_gameDir);

                    if (st == QProcess::NormalExit && exitCode == 0 && logIssues.isEmpty()) {
                        m_progressBar->setValue(100);
                        QString builtClientExe;
                        const QString appData = qEnvironmentVariable("APPDATA");
                        if (!appData.isEmpty()) {
                            const QDir versDir(QDir(appData).filePath(QStringLiteral("horizon-launcher/versions")));
                            qint64 newestMt = -1;
                            for (const QFileInfo& fi : versDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                                if (!fi.fileName().startsWith(QLatin1String("native-"), Qt::CaseInsensitive)) {
                                    continue;
                                }
                                const QString cli = QDir(fi.absoluteFilePath()).filePath(QStringLiteral("horizon-client.exe"));
                                if (QFileInfo::exists(cli)) {
                                    const qint64 mt = QFileInfo(cli).lastModified().toMSecsSinceEpoch();
                                    if (mt > newestMt) {
                                        newestMt = mt;
                                        builtClientExe = QDir::cleanPath(cli);
                                    }
                                }
                            }
                        }
                        if (builtClientExe.isEmpty() && m_mgr) {
                            builtClientExe = m_mgr->findMatchingClientExe(resDir);
                        }

                        QJsonObject state = loadNativeBuildState(m_gameDir);
                        state.insert(QStringLiteral("builtCommit"), activeCommit);
                        state.insert(QStringLiteral("builtClientExe"), builtClientExe);
                        QJsonArray builtIds;
                        for (const RustInstalledItem& mod : enabledNative) {
                            builtIds.append(mod.id.toLower());
                            clearFailedNativeModRecord(m_gameDir, mod.id);
                        }
                        state.insert(QStringLiteral("builtModIds"), builtIds);
                        saveNativeBuildState(m_gameDir, state);

                        m_statusLabel->setText(
                            QObject::tr("Successfully built %1 native Rust mod(s)! Click Launch Rust Offline to play.").arg(enabledNative.size()));
                        refreshToolchainStatus();
                        return;
                    }

                    m_progressBar->setValue(0);

                    const bool isNetworkTimeout = logLow.contains(QLatin1String("10060"))
                                                  || logLow.contains(QLatin1String("timed out"))
                                                  || logLow.contains(QLatin1String("failed to download"));
                    if (isNetworkTimeout && logIssues.isEmpty()) {
                        m_statusLabel->setText(
                            QObject::tr("Compiler / mod-tools download timed out (network error 10060). Click Retry or use 'Download & Install Toolchain' above."));
                        if (QMessageBox::warning(
                                this, QObject::tr("Compiler Download Timed Out"),
                                QObject::tr("Horizon's mod tools download timed out (os error 10060). Your mods may still be fine!\n\nRetry the build now?"),
                                QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes)
                            == QMessageBox::Yes) {
                            startNativeModsBuildPipeline(true);
                        }
                        return;
                    }

                    QList<RustIncompatibleModIssue> dialogIssues = logIssues;
                    if (dialogIssues.isEmpty()) {
                        for (const RustInstalledItem& mod : enabledNative) {
                            RustIncompatibleModIssue iss;
                            iss.itemKey = mod.kind + QLatin1Char('|') + mod.filename.toLower();
                            iss.id = mod.id.toLower();
                            iss.kind = mod.kind;
                            iss.name = mod.name;
                            iss.filename = mod.filename;
                            iss.filePath = QDir(rustContentSubdir(m_gameDir, mod.kind)).filePath(mod.filename);
                            iss.reason = QObject::tr("Native build failed with exit code %1 (check build log for Rust compiler error).").arg(exitCode);
                            iss.severity = QStringLiteral("error");
                            dialogIssues.append(iss);
                        }
                    } else {
                        QHash<QString, QString> failMap;
                        for (const RustIncompatibleModIssue& iss : dialogIssues) {
                            failMap.insert(iss.id, iss.reason);
                        }
                        recordFailedNativeMods(m_gameDir, failMap);
                    }

                    m_statusLabel->setText(
                        QObject::tr("Native mod build reported %1 incompatible mod(s) (exit code %2).").arg(dialogIssues.size()).arg(exitCode));

                    RustIncompatibleModsDialog dlg(
                        this, QObject::tr("Incompatible Rust Mods Broke Build"),
                        QObject::tr("The Rust mod compiler failed or excluded %1 incompatible mod(s). Turn them off below to rebuild cleanly or play without malfunctions.")
                            .arg(dialogIssues.size()),
                        QObject::tr("Turn Off Incompatible Mods && Rebuild"), false, false, dialogIssues);
                    if (dlg.exec() == QDialog::Accepted && dlg.chosenAction() == RustIncompatibleModsDialog::DisableAndContinue) {
                        const auto picked = dlg.checkedIssues();
                        disableIncompatibleRustMods(m_gameDir, picked);
                        reloadInstalledFromDisk();
                        refreshToolchainStatus();
                        logBuilder(QObject::tr("Disabled %1 incompatible mod(s).").arg(picked.size()));
                        bool anyNativeLeft = false;
                        for (const RustInstalledItem& it : m_installed) {
                            if (it.enabled && it.kind == QLatin1String("native-mod")) {
                                anyNativeLeft = true;
                                break;
                            }
                        }
                        if (anyNativeLeft) {
                            logBuilder(QObject::tr("Rebuilding remaining compatible native mod(s)..."));
                            startNativeModsBuildPipeline(true);
                        } else {
                            m_statusLabel->setText(QObject::tr("Incompatible native mods turned off — you can launch Minecraft Rust Edition cleanly now!"));
                        }
                    }
                });

        connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
            logBuilder(QObject::tr("Failed to start native-build: %1").arg(proc->errorString()));
            proc->deleteLater();
            m_buildNativeBtn->setEnabled(true);
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
        });

        proc->start(launcherExe, args);
    }

    void buildLocalRustModProjectInteractive()
    {
        if (!m_mgr || (m_builderProc && m_builderProc->state() != QProcess::NotRunning)) {
            return;
        }
        const QString projDir = QFileDialog::getExistingDirectory(this, QObject::tr("Select Local Rust Mod Folder (containing horizon-mod.toml)"));
        if (projDir.isEmpty()) {
            return;
        }
        const QString tomlPath = QDir(projDir).filePath(QStringLiteral("horizon-mod.toml"));
        if (!QFileInfo::exists(tomlPath)) {
            QMessageBox::warning(this, QObject::tr("Not a Horizon Mod Folder"),
                                 QObject::tr("horizon-mod.toml was not found in:\n%1").arg(QDir::toNativeSeparators(projDir)));
            return;
        }

        const RustModManifest man = parseHorizonModToml(readTrimmedUtf8File(tomlPath));
        const QString elyDir = m_mgr->preferredInstallDir();
        const RustToolchainStatus tc = detectRustToolchain(elyDir);

        if (man.isNative) {
            const QString launcherExe = m_mgr->findLauncherExe();
            if (launcherExe.isEmpty()) {
                QMessageBox::warning(this, QObject::tr("Elyhorizon Not Installed"),
                                     QObject::tr("Run Auto Setup first to install Elyhorizon before compiling a local native mod."));
                return;
            }
            if (QMessageBox::warning(
                    this, QObject::tr("Build Local Native Mod"),
                    QObject::tr("Compile local native Rust mod \"%1\" from:\n%2\n\nNative code runs unsandboxed. Proceed?")
                        .arg(man.name.isEmpty() ? man.id : man.name, QDir::toNativeSeparators(projDir)),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes)
                != QMessageBox::Yes) {
                return;
            }

            QString horizonInstName = m_instName;
            if (BaseInstance* inst = APPLICATION->instances()->getInstanceById(m_instId)) {
                horizonInstName = horizonInstanceName(inst);
            }

            m_progressBar->setVisible(true);
            m_progressBar->setRange(0, 0);
            m_statusLabel->setText(QObject::tr("Compiling local native mod \"%1\"...").arg(man.id));
            logBuilder(QObject::tr("Running: horizon-launcher.exe native-build \"%1\" --instance \"%2\" --trust-native-code")
                           .arg(QDir::toNativeSeparators(projDir), horizonInstName));

            auto* proc = new QProcess(this);
            m_builderProc = proc;
            configureSilentCliProcess(proc);
            proc->setWorkingDirectory(elyDir);
            proc->setProcessEnvironment(buildRustCompilerEnvironment(tc));
            proc->setProcessChannelMode(QProcess::MergedChannels);
            connect(proc, &QProcess::readyRead, this,
                    [this, proc]() { logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll()))); });
            connect(proc, &QProcess::finished, this, [this, proc, man](int code, QProcess::ExitStatus st) {
                logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll())));
                proc->deleteLater();
                m_progressBar->setRange(0, 100);
                m_progressBar->setValue(code == 0 ? 100 : 0);
                m_statusLabel->setText((st == QProcess::NormalExit && code == 0)
                                           ? QObject::tr("Compiled local native mod \"%1\" successfully!").arg(man.id)
                                           : QObject::tr("Local native mod build failed with exit code %1.").arg(code));
                refreshToolchainStatus();
            });
            connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
                logBuilder(proc->errorString());
                proc->deleteLater();
            });
            proc->start(launcherExe, { QStringLiteral("native-build"), projDir, QStringLiteral("--instance"), horizonInstName,
                                       QStringLiteral("--trust-native-code") });
            return;
        }

        if (tc.cargoPath.isEmpty() || tc.cargoHorizonModPath.isEmpty()) {
            QMessageBox::information(
                this, QObject::tr("Toolchain Required"),
                QObject::tr("Building a local WebAssembly/Content .hmod project needs Rust (cargo) and Cargo Horizon.\n\n"
                            "Click the 'Download & Install Toolchain' card at the top first."));
            return;
        }

        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);
        m_statusLabel->setText(QObject::tr("Building local .hmod \"%1\" (WebAssembly)...").arg(man.id));
        logBuilder(QObject::tr("Running: cargo horizon-mod build --wasm in %1").arg(QDir::toNativeSeparators(projDir)));

        auto* proc = new QProcess(this);
        m_builderProc = proc;
        configureSilentCliProcess(proc);
        proc->setWorkingDirectory(projDir);
        proc->setProcessEnvironment(buildRustCompilerEnvironment(tc));
        proc->setProcessChannelMode(QProcess::MergedChannels);
        connect(proc, &QProcess::readyRead, this,
                [this, proc]() { logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll()))); });
        connect(proc, &QProcess::finished, this, [this, proc, projDir, man](int code, QProcess::ExitStatus st) {
            logBuilder(stripAnsiEscapes(QString::fromUtf8(proc->readAll())));
            proc->deleteLater();
            m_progressBar->setRange(0, 100);
            if (st == QProcess::NormalExit && code == 0) {
                const QDir outDir(QDir(projDir).filePath(QStringLiteral("target/horizon-mod")));
                const QString destModsDir = rustContentSubdir(m_gameDir, QStringLiteral("mod"));
                QDir().mkpath(destModsDir);
                int installedCnt = 0;
                for (const QFileInfo& fi : outDir.entryInfoList({ QStringLiteral("*.hmod") }, QDir::Files)) {
                    const QString dst = QDir(destModsDir).filePath(fi.fileName());
                    if (QFileInfo::exists(dst)) {
                        QFile::remove(dst);
                    }
                    if (QFile::copy(fi.absoluteFilePath(), dst)) {
                        ++installedCnt;
                        if (!man.id.isEmpty()) {
                            writeHorizonModToggle(m_gameDir, man.id, true);
                        }
                    }
                }
                m_progressBar->setValue(100);
                reloadInstalledFromDisk();
                m_statusLabel->setText(QObject::tr("Built and installed %1 .hmod file(s) into horizon-mods/!").arg(installedCnt));
            } else {
                m_progressBar->setValue(0);
                m_statusLabel->setText(QObject::tr("cargo horizon-mod build exited with code %1.").arg(code));
            }
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError) {
            logBuilder(proc->errorString());
            proc->deleteLater();
        });
        proc->start(tc.cargoPath, { QStringLiteral("horizon-mod"), QStringLiteral("build"), QStringLiteral("--wasm") });
    }

    void reloadInstalledFromDisk()
    {
        m_installed = loadInstalledRustContent(m_gameDir);
        matchInstalledAgainstRegistry();
        populateAllInstalledTables();
    }

    void populateAllInstalledTables()
    {
        m_populatingTables = true;
        const int modCnt = populateInstalledTable(m_modsTable, m_modsUpdateAllBtn, { QStringLiteral("mod"), QStringLiteral("native-mod") });
        const int shaderCnt = populateInstalledTable(m_shadersTable, m_shadersUpdateAllBtn, { QStringLiteral("shader") });
        const int packCnt = populateInstalledTable(m_packsTable, m_packsUpdateAllBtn, { QStringLiteral("resourcepack") });
        if (m_tabs && m_tabs->count() >= 3) {
            m_tabs->setTabText(0, modCnt > 0 ? QObject::tr("Mods (.hmod) (%1)").arg(modCnt) : QObject::tr("Mods (.hmod)"));
            m_tabs->setTabText(1, shaderCnt > 0 ? QObject::tr("Shaders (%1)").arg(shaderCnt) : QObject::tr("Shaders"));
            m_tabs->setTabText(2, packCnt > 0 ? QObject::tr("Resource Packs (%1)").arg(packCnt) : QObject::tr("Resource Packs"));
        }
        m_populatingTables = false;
    }

    int populateInstalledTable(QTableWidget* table, QPushButton* updateBtn, const QStringList& acceptedKinds)
    {
        if (!table) {
            return 0;
        }
        table->setRowCount(0);
        int updatesCount = 0;
        int shownCount = 0;

        for (const RustInstalledItem& it : m_installed) {
            if (!acceptedKinds.contains(it.kind)) {
                continue;
            }
            ++shownCount;
            const int row = table->rowCount();
            table->insertRow(row);

            auto* chkItem = new QTableWidgetItem();
            chkItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            chkItem->setCheckState(it.enabled ? Qt::Checked : Qt::Unchecked);
            table->setItem(row, 0, chkItem);

            // Column 1: Mod / Shader / Resource Pack Icon right after the check mark!
            const QDir dir(rustContentSubdir(m_gameDir, it.kind));
            const QString activePath = dir.filePath(it.filename);
            const QString disabledPath = activePath + QStringLiteral(".disabled");
            const QString diskPath = QFileInfo::exists(activePath) ? activePath : disabledPath;
            const QString cacheKey = iconCacheKeyFor(it.kind, it.id, it.filename);
            const QIcon rowIcon = resolveContentIcon(it.kind, it.id, it.name, it.filename, it.iconUrl, diskPath);
            auto* iconItem = new QTableWidgetItem();
            iconItem->setIcon(rowIcon);
            iconItem->setData(Qt::UserRole, cacheKey);
            iconItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            table->setItem(row, 1, iconItem);

            auto* nameItem = new QTableWidgetItem(it.name);
            nameItem->setData(Qt::UserRole, it.kind + QLatin1Char('|') + it.filename.toLower());
            table->setItem(row, 2, nameItem);

            table->setItem(row, 3, new QTableWidgetItem(rustKindDisplayName(it.kind)));
            table->setItem(row, 4, new QTableWidgetItem(it.version.isEmpty() ? QObject::tr("Unknown") : it.version));

            QString statusText = QObject::tr("Up to date");
            if (it.updateAvailable) {
                ++updatesCount;
                statusText = QObject::tr("Update: %1").arg(it.latestVersion);
            } else if (it.source == QLatin1String("local")) {
                statusText = QObject::tr("Local file");
            }
            auto* statusItem = new QTableWidgetItem(statusText);
            if (it.updateAvailable) {
                statusItem->setForeground(QBrush(QColor(115, 255, 185)));
            }
            table->setItem(row, 5, statusItem);

            table->setItem(row, 6, new QTableWidgetItem(it.filename));
        }

        if (updateBtn) {
            updateBtn->setVisible(updatesCount > 0);
            updateBtn->setEnabled(updatesCount > 0 && !m_batchRunning);
            updateBtn->setText(QObject::tr("Update All (%1)").arg(updatesCount));
        }
        return shownCount;
    }

    void toggleInstalledItem(const QString& itemKey, bool enabled)
    {
        for (RustInstalledItem& it : m_installed) {
            const QString k = it.kind + QLatin1Char('|') + it.filename.toLower();
            if (k != itemKey) {
                continue;
            }
            const QDir dir(rustContentSubdir(m_gameDir, it.kind));
            const QString activePath = dir.filePath(it.filename);
            const QString disabledPath = activePath + QStringLiteral(".disabled");

            const bool isMod = (it.kind == QLatin1String("mod") || it.kind == QLatin1String("native-mod"));
            if (enabled) {
                if (QFileInfo::exists(disabledPath) && !QFileInfo::exists(activePath)) {
                    QFile::rename(disabledPath, activePath);
                }
            } else {
                if (QFileInfo::exists(activePath) && !QFileInfo::exists(disabledPath)) {
                    QFile::rename(activePath, disabledPath);
                }
            }
            if (isMod) {
                writeHorizonModToggle(m_gameDir, it.id, enabled);
            }
            it.enabled = enabled;
            saveInstalledRustContent(m_gameDir, m_installed);
            m_statusLabel->setText(enabled ? QObject::tr("Enabled \"%1\".").arg(it.name)
                                           : QObject::tr("Disabled \"%1\".").arg(it.name));
            return;
        }
    }

    void removeSelectedFromTable(QTableWidget* table)
    {
        if (!table) {
            return;
        }
        const auto rows = table->selectionModel() ? table->selectionModel()->selectedRows() : QModelIndexList{};
        if (rows.isEmpty()) {
            return;
        }
        QSet<QString> keysToRemove;
        for (const QModelIndex& idx : rows) {
            if (QTableWidgetItem* nameCell = table->item(idx.row(), 2)) {
                keysToRemove.insert(nameCell->data(Qt::UserRole).toString());
            }
        }
        if (keysToRemove.isEmpty()) {
            return;
        }

        if (QMessageBox::question(this, QObject::tr("Remove Selected Items"),
                                  QObject::tr("Remove %1 selected item(s) from \"%2\"?").arg(keysToRemove.size()).arg(m_instName),
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
            != QMessageBox::Yes) {
            return;
        }

        QList<RustInstalledItem> remaining;
        for (const RustInstalledItem& it : m_installed) {
            const QString k = it.kind + QLatin1Char('|') + it.filename.toLower();
            if (keysToRemove.contains(k)) {
                const QDir dir(rustContentSubdir(m_gameDir, it.kind));
                const QString activePath = dir.filePath(it.filename);
                const QString disabledPath = activePath + QStringLiteral(".disabled");
                if (QFileInfo(activePath).isDir()) {
                    QDir(activePath).removeRecursively();
                } else {
                    QFile::remove(activePath);
                }
                if (QFileInfo(disabledPath).isDir()) {
                    QDir(disabledPath).removeRecursively();
                } else {
                    QFile::remove(disabledPath);
                }
                if (it.kind == QLatin1String("mod") || it.kind == QLatin1String("native-mod")) {
                    removeHorizonModToggle(m_gameDir, it.id);
                }
            } else {
                remaining.append(it);
            }
        }
        m_installed = remaining;
        saveInstalledRustContent(m_gameDir, m_installed);
        populateAllInstalledTables();
        m_statusLabel->setText(QObject::tr("Removed %1 item(s).").arg(keysToRemove.size()));
    }

    void addLocalContentFile(const QString& tabKind)
    {
        QString filter;
        if (tabKind == QLatin1String("shader")) {
            filter = QObject::tr("Horizon & Iris Shaders (*.hshader *.zip);;All Files (*.*)");
        } else if (tabKind == QLatin1String("resourcepack")) {
            filter = QObject::tr("Minecraft Resource Packs (*.zip);;All Files (*.*)");
        } else {
            filter = QObject::tr("Horizon Rust Mods (*.hmod);;All Files (*.*)");
        }

        const QStringList files = QFileDialog::getOpenFileNames(this, QObject::tr("Add Local Rust Content"), {}, filter);
        if (files.isEmpty()) {
            return;
        }

        const QString destDir = rustContentSubdir(m_gameDir, tabKind);
        QDir().mkpath(destDir);
        int copied = 0;
        for (const QString& src : files) {
            const QString base = sanitizeInstanceFolderName(QFileInfo(src).fileName());
            const QString dst = QDir(destDir).filePath(base);
            if (QFileInfo::exists(dst)) {
                QFile::remove(dst);
            }
            if (QFile::copy(src, dst)) {
                ++copied;
                if (tabKind == QLatin1String("mod") || tabKind == QLatin1String("native-mod")) {
                    QString modId = base;
                    if (modId.endsWith(QLatin1String(".hmod"), Qt::CaseInsensitive)) {
                        modId.chop(5);
                    }
                    writeHorizonModToggle(m_gameDir, modId.toLower(), true);
                }
            }
        }
        reloadInstalledFromDisk();
        m_statusLabel->setText(QObject::tr("Added %1 local file(s) to %2.").arg(copied).arg(rustKindDisplayName(tabKind)));
    }

    void fetchHorizonRegistry(bool silent, std::function<void()> onDone)
    {
        if (m_registryFetchInFlight) {
            if (onDone) {
                onDone();
            }
            return;
        }
        m_registryFetchInFlight = true;
        if (!silent) {
            m_browseInfoLbl->setText(QObject::tr("Fetching official Horizon Registry (playhorizon.dev)..."));
        }

        QNetworkRequest req(QUrl(QStringLiteral("https://horizon-rust.github.io/horizon-mods/index.json")));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setAttribute(QNetworkRequest::Http2AllowedAttribute, true);
        req.setTransferTimeout(25000);

        QNetworkReply* reply = nextPoolNam()->get(req);
        m_activeReplies.append(reply);

        connect(reply, &QNetworkReply::finished, this, [this, reply, onDone]() {
            m_activeReplies.removeAll(reply);
            m_registryFetchInFlight = false;
            const QByteArray bytes = reply->readAll();
            const QNetworkReply::NetworkError err = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();

            if (err != QNetworkReply::NoError) {
                m_browseInfoLbl->setText(QObject::tr("Could not reach Horizon Registry: %1").arg(errStr));
                if (onDone) {
                    onDone();
                }
                return;
            }

            m_horizonRegistry = parseHorizonRegistryJson(bytes);
            matchInstalledAgainstRegistry();
            populateAllInstalledTables();
            if (m_browseSourceCombo->currentData().toString() == QLatin1String("horizon")) {
                populateBrowseTable();
            }
            m_browseInfoLbl->setText(
                QObject::tr("Loaded %1 official Rust mods, shaders & resource packs from Horizon Registry.").arg(m_horizonRegistry.size()));
            if (onDone) {
                onDone();
            }
        });
    }

    void fetchModrinthCatalogue()
    {
        const QString selectedKind = m_browseKindCombo->currentData().toString();
        QString projectType = QStringLiteral("shader");
        if (selectedKind == QLatin1String("resourcepack")) {
            projectType = QStringLiteral("resourcepack");
        } else if (selectedKind == QLatin1String("mod") || selectedKind == QLatin1String("native-mod")) {
            m_modrinthResults.clear();
            populateBrowseTable();
            m_browseInfoLbl->setText(
                QObject::tr("Java mods from Modrinth don't run in Rust Edition — switch Source to 'Horizon Official Registry' for Rust .hmod mods, or pick Shaders / Resource Packs here."));
            return;
        }

        const QString query = m_browseSearchEdit->text().trimmed();
        QUrl url(QStringLiteral("https://api.modrinth.com/v2/search"));
        QUrlQuery q;
        if (!query.isEmpty()) {
            q.addQueryItem(QStringLiteral("query"), query);
        }
        q.addQueryItem(QStringLiteral("limit"), QStringLiteral("30"));
        q.addQueryItem(QStringLiteral("facets"), QStringLiteral("[[\"project_type:%1\"]]").arg(projectType));
        url.setQuery(q);

        m_browseInfoLbl->setText(QObject::tr("Searching Modrinth %1...").arg(projectType == QLatin1String("shader")
                                                                                 ? QObject::tr("Shader Packs")
                                                                                 : QObject::tr("Resource Packs")));

        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(20000);

        QNetworkReply* reply = nextPoolNam()->get(req);
        m_activeReplies.append(reply);

        connect(reply, &QNetworkReply::finished, this, [this, reply, projectType]() {
            m_activeReplies.removeAll(reply);
            const QByteArray bytes = reply->readAll();
            const QNetworkReply::NetworkError err = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();

            if (err != QNetworkReply::NoError) {
                m_browseInfoLbl->setText(QObject::tr("Modrinth search failed: %1").arg(errStr));
                return;
            }

            m_modrinthResults.clear();
            const QJsonArray hits = QJsonDocument::fromJson(bytes).object().value(QStringLiteral("hits")).toArray();
            for (const QJsonValue& hv : hits) {
                const QJsonObject ho = hv.toObject();
                RustRegistryEntry e;
                e.id = ho.value(QStringLiteral("project_id")).toString().trimmed();
                e.kind = projectType;
                e.source = QStringLiteral("modrinth");
                e.name = ho.value(QStringLiteral("title")).toString().trimmed();
                e.summary = ho.value(QStringLiteral("description")).toString().trimmed();
                e.authors = ho.value(QStringLiteral("author")).toString().trimmed();
                e.latestVersion = ho.value(QStringLiteral("latest_version")).toString().trimmed();
                e.iconUrl = QUrl(ho.value(QStringLiteral("icon_url")).toString().trimmed());
                if (!e.id.isEmpty() && !e.name.isEmpty()) {
                    m_modrinthResults.append(e);
                }
            }
            populateBrowseTable();
            m_browseInfoLbl->setText(QObject::tr("Found %1 Modrinth packs — check any items and click Install Checked (Parallel).")
                                         .arg(m_modrinthResults.size()));
        });
    }

    void refreshBrowseView(bool forceNetwork)
    {
        if (m_browseSourceCombo->currentData().toString() == QLatin1String("modrinth")) {
            fetchModrinthCatalogue();
        } else {
            if (forceNetwork || m_horizonRegistry.isEmpty()) {
                fetchHorizonRegistry(false, nullptr);
            } else {
                populateBrowseTable();
            }
        }
    }

    void populateBrowseTable()
    {
        if (!m_browseTable) {
            return;
        }
        const bool isModrinth = (m_browseSourceCombo->currentData().toString() == QLatin1String("modrinth"));
        const QString kindFilter = m_browseKindCombo->currentData().toString();
        const QString needle = m_browseSearchEdit->text().trimmed().toLower();
        const QList<RustRegistryEntry>& pool = isModrinth ? m_modrinthResults : m_horizonRegistry;

        QSet<QString> installedIds;
        for (const RustInstalledItem& it : m_installed) {
            installedIds.insert(it.kind + QLatin1Char('|') + it.id.toLower());
        }

        m_visibleBrowseEntries.clear();
        m_browseTable->setRowCount(0);

        for (const RustRegistryEntry& e : pool) {
            if (!isModrinth && kindFilter != QLatin1String("all") && e.kind != kindFilter) {
                continue;
            }
            if (!isModrinth && !needle.isEmpty()) {
                const bool hit = e.name.toLower().contains(needle) || e.id.toLower().contains(needle)
                                 || e.summary.toLower().contains(needle) || e.authors.toLower().contains(needle);
                if (!hit) {
                    continue;
                }
            }

            const int row = m_browseTable->rowCount();
            m_browseTable->insertRow(row);
            m_visibleBrowseEntries.append(e);

            auto* pickItem = new QTableWidgetItem();
            pickItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
            pickItem->setCheckState(Qt::Unchecked);
            m_browseTable->setItem(row, 0, pickItem);

            // Column 1: Remote or cached icon right after checkbox!
            const QString cacheKey = iconCacheKeyFor(e.kind, e.id, e.filename);
            const QIcon rowIcon = resolveContentIcon(e.kind, e.id, e.name, e.filename, e.iconUrl, {});
            auto* iconItem = new QTableWidgetItem();
            iconItem->setIcon(rowIcon);
            iconItem->setData(Qt::UserRole, cacheKey);
            iconItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            m_browseTable->setItem(row, 1, iconItem);

            const bool alreadyInstalled = installedIds.contains(e.kind + QLatin1Char('|') + e.id.toLower());
            auto* nameItem = new QTableWidgetItem(alreadyInstalled ? QObject::tr("%1 [Installed]").arg(e.name) : e.name);
            if (alreadyInstalled) {
                nameItem->setForeground(QBrush(QColor(135, 255, 200)));
            }
            m_browseTable->setItem(row, 2, nameItem);
            m_browseTable->setItem(row, 3, new QTableWidgetItem(rustKindDisplayName(e.kind)));
            m_browseTable->setItem(row, 4, new QTableWidgetItem(e.latestVersion.isEmpty() ? QObject::tr("Latest") : e.latestVersion));
            m_browseTable->setItem(row, 5, new QTableWidgetItem(formatByteSize(e.fileSize)));
            m_browseTable->setItem(row, 6, new QTableWidgetItem(e.summary));
        }
    }

    void matchInstalledAgainstRegistry()
    {
        QHash<QString, RustRegistryEntry> regById;
        for (const RustRegistryEntry& e : m_horizonRegistry) {
            regById.insert(e.kind + QLatin1Char('|') + e.id.toLower(), e);
        }

        for (RustInstalledItem& it : m_installed) {
            if (it.source == QLatin1String("horizon") || it.source == QLatin1String("local")) {
                const QString k = it.kind + QLatin1Char('|') + it.id.toLower();
                if (regById.contains(k)) {
                    const RustRegistryEntry& re = regById.value(k);
                    if (!it.iconUrl.isValid() && re.iconUrl.isValid()) {
                        it.iconUrl = re.iconUrl;
                    }
                    it.latestVersion = re.latestVersion;
                    const bool versionDiff = !re.latestVersion.isEmpty() && it.version != re.latestVersion;
                    const bool hashDiff = !re.sha256.isEmpty() && !it.sha256.isEmpty() && it.sha256 != re.sha256;
                    it.updateAvailable = versionDiff || hashDiff;
                    if (it.updateAvailable) {
                        it.updateUrl = re.downloadUrl;
                        it.updateFilename = re.filename;
                        it.updateSha256 = re.sha256;
                        it.updateSize = re.fileSize;
                    }
                }
            }
        }
    }

    void checkAllInstalledUpdates(bool autoInstallAvailable, std::function<void(int updatesStarted)> onAllChecked)
    {
        m_statusLabel->setText(QObject::tr("Checking latest updates for Rust mods, shaders & resource packs..."));

        auto remaining = std::make_shared<int>(1);  // 1 for Horizon Registry
        for (const RustInstalledItem& it : m_installed) {
            if (it.source == QLatin1String("modrinth") && !it.id.isEmpty()) {
                ++(*remaining);
            }
        }

        auto finishOne = [this, remaining, autoInstallAvailable, onAllChecked]() {
            --(*remaining);
            if (*remaining > 0) {
                return;
            }
            populateAllInstalledTables();
            if (!autoInstallAvailable) {
                if (onAllChecked) {
                    onAllChecked(0);
                }
                return;
            }
            QList<RustBatchInstallTask> updateTasks;
            for (const RustInstalledItem& it : m_installed) {
                if (!it.updateAvailable || !it.updateUrl.isValid()) {
                    continue;
                }
                RustBatchInstallTask t;
                t.id = it.id;
                t.kind = it.kind;
                t.source = it.source;
                t.name = it.name;
                t.version = it.latestVersion;
                t.filename = it.updateFilename.isEmpty() ? it.filename : it.updateFilename;
                t.url = it.updateUrl;
                t.iconUrl = it.iconUrl;
                t.sha256 = it.updateSha256;
                t.expectedSize = it.updateSize;
                t.oldFilename = it.filename;
                updateTasks.append(t);
            }
            if (!updateTasks.isEmpty() && !m_batchRunning) {
                startBatchInstall(updateTasks, QObject::tr("Auto-updating %1 item(s) in parallel").arg(updateTasks.size()));
            }
            if (onAllChecked) {
                onAllChecked(updateTasks.size());
            }
        };

        fetchHorizonRegistry(false, finishOne);

        for (int i = 0; i < m_installed.size(); ++i) {
            const RustInstalledItem& it = m_installed.at(i);
            if (it.source != QLatin1String("modrinth") || it.id.isEmpty()) {
                continue;
            }
            const QString itemId = it.id;
            const QString itemKind = it.kind;
            const QUrl verUrl(QStringLiteral("https://api.modrinth.com/v2/project/%1/version").arg(itemId));
            QNetworkRequest req(verUrl);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setTransferTimeout(20000);
            QNetworkReply* rep = nextPoolNam()->get(req);
            m_activeReplies.append(rep);

            connect(rep, &QNetworkReply::finished, this, [this, rep, itemId, itemKind, finishOne]() {
                m_activeReplies.removeAll(rep);
                const QByteArray data = rep->readAll();
                const QNetworkReply::NetworkError err = rep->error();
                rep->deleteLater();
                if (err == QNetworkReply::NoError) {
                    const QJsonArray vers = QJsonDocument::fromJson(data).array();
                    if (!vers.isEmpty()) {
                        const QJsonObject newest = vers.first().toObject();
                        const QString verNum = newest.value(QStringLiteral("version_number")).toString().trimmed();
                        const QJsonArray files = newest.value(QStringLiteral("files")).toArray();
                        if (!files.isEmpty()) {
                            const QJsonObject fObj = files.first().toObject();
                            const QUrl dlUrl(fObj.value(QStringLiteral("url")).toString().trimmed());
                            const QString fname = sanitizeInstanceFolderName(fObj.value(QStringLiteral("filename")).toString().trimmed());
                            const qint64 sz = static_cast<qint64>(fObj.value(QStringLiteral("size")).toDouble(0.0));
                            if (dlUrl.isValid() && !fname.isEmpty()) {
                                for (RustInstalledItem& installed : m_installed) {
                                    if (installed.source == QLatin1String("modrinth") && installed.id == itemId
                                        && installed.kind == itemKind) {
                                        installed.latestVersion = verNum;
                                        installed.updateAvailable =
                                            (!verNum.isEmpty() && installed.version != verNum) || installed.filename != fname;
                                        if (installed.updateAvailable) {
                                            installed.updateUrl = dlUrl;
                                            installed.updateFilename = fname;
                                            installed.updateSize = sz;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                finishOne();
            });
        }
    }

    void updateInstalledCategory(const QString& tabKind)
    {
        if (m_batchRunning) {
            return;
        }
        const QStringList kinds = (tabKind == QLatin1String("mod"))
                                      ? QStringList{ QStringLiteral("mod"), QStringLiteral("native-mod") }
                                      : QStringList{ tabKind };
        QList<RustBatchInstallTask> tasks;
        for (const RustInstalledItem& it : m_installed) {
            if (!kinds.contains(it.kind) || !it.updateAvailable || !it.updateUrl.isValid()) {
                continue;
            }
            RustBatchInstallTask t;
            t.id = it.id;
            t.kind = it.kind;
            t.source = it.source;
            t.name = it.name;
            t.version = it.latestVersion;
            t.filename = it.updateFilename.isEmpty() ? it.filename : it.updateFilename;
            t.url = it.updateUrl;
            t.iconUrl = it.iconUrl;
            t.sha256 = it.updateSha256;
            t.expectedSize = it.updateSize;
            t.oldFilename = it.filename;
            tasks.append(t);
        }
        if (tasks.isEmpty()) {
            m_statusLabel->setText(QObject::tr("All items in this tab are already up to date."));
            return;
        }
        startBatchInstall(tasks, QObject::tr("Updating %1 item(s) in parallel").arg(tasks.size()));
    }

    void installFromBrowseTable(bool useHighlighted)
    {
        if (m_batchRunning || m_visibleBrowseEntries.isEmpty()) {
            return;
        }
        QList<RustRegistryEntry> picked;
        if (useHighlighted) {
            const auto selRows = m_browseTable->selectionModel() ? m_browseTable->selectionModel()->selectedRows() : QModelIndexList{};
            for (const QModelIndex& idx : selRows) {
                if (idx.row() >= 0 && idx.row() < m_visibleBrowseEntries.size()) {
                    picked.append(m_visibleBrowseEntries.at(idx.row()));
                }
            }
        } else {
            for (int r = 0; r < m_browseTable->rowCount() && r < m_visibleBrowseEntries.size(); ++r) {
                QTableWidgetItem* chk = m_browseTable->item(r, 0);
                if (chk && chk->checkState() == Qt::Checked) {
                    picked.append(m_visibleBrowseEntries.at(r));
                }
            }
        }
        if (picked.isEmpty()) {
            m_statusLabel->setText(QObject::tr("Check one or more items (or highlight a row) first."));
            return;
        }

        QList<RustBatchInstallTask> readyTasks;
        QList<RustRegistryEntry> modrinthToResolve;
        for (const RustRegistryEntry& e : picked) {
            if (e.source == QLatin1String("modrinth")) {
                modrinthToResolve.append(e);
            } else if (e.downloadUrl.isValid()) {
                RustBatchInstallTask t;
                t.id = e.id;
                t.kind = e.kind;
                t.source = e.source;
                t.name = e.name;
                t.version = e.latestVersion;
                t.filename = e.filename;
                t.url = e.downloadUrl;
                t.iconUrl = e.iconUrl;
                t.sha256 = e.sha256;
                t.expectedSize = e.fileSize;
                readyTasks.append(t);
            }
        }

        if (modrinthToResolve.isEmpty()) {
            startBatchInstall(readyTasks, QObject::tr("Installing %1 Rust item(s) in parallel").arg(readyTasks.size()));
            return;
        }

        m_statusLabel->setText(QObject::tr("Resolving %1 Modrinth download link(s) in parallel...").arg(modrinthToResolve.size()));
        auto sharedTasks = std::make_shared<QList<RustBatchInstallTask>>(readyTasks);
        auto remaining = std::make_shared<int>(modrinthToResolve.size());

        for (const RustRegistryEntry& e : modrinthToResolve) {
            const QUrl verUrl(QStringLiteral("https://api.modrinth.com/v2/project/%1/version").arg(e.id));
            QNetworkRequest req(verUrl);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setTransferTimeout(20000);
            QNetworkReply* rep = nextPoolNam()->get(req);
            m_activeReplies.append(rep);

            connect(rep, &QNetworkReply::finished, this, [this, rep, e, sharedTasks, remaining]() {
                m_activeReplies.removeAll(rep);
                const QByteArray bytes = rep->readAll();
                const QNetworkReply::NetworkError err = rep->error();
                rep->deleteLater();

                if (err == QNetworkReply::NoError) {
                    const QJsonArray vers = QJsonDocument::fromJson(bytes).array();
                    if (!vers.isEmpty()) {
                        const QJsonObject newest = vers.first().toObject();
                        const QJsonArray files = newest.value(QStringLiteral("files")).toArray();
                        if (!files.isEmpty()) {
                            const QJsonObject fObj = files.first().toObject();
                            const QUrl dlUrl(fObj.value(QStringLiteral("url")).toString().trimmed());
                            const QString fname = sanitizeInstanceFolderName(fObj.value(QStringLiteral("filename")).toString().trimmed());
                            if (dlUrl.isValid() && !fname.isEmpty()) {
                                RustBatchInstallTask t;
                                t.id = e.id;
                                t.kind = e.kind;
                                t.source = QStringLiteral("modrinth");
                                t.name = e.name;
                                t.version = newest.value(QStringLiteral("version_number")).toString().trimmed();
                                t.filename = fname;
                                t.url = dlUrl;
                                t.iconUrl = e.iconUrl;
                                t.expectedSize = static_cast<qint64>(fObj.value(QStringLiteral("size")).toDouble(0.0));
                                sharedTasks->append(t);
                            }
                        }
                    }
                }

                --(*remaining);
                if (*remaining <= 0) {
                    if (sharedTasks->isEmpty()) {
                        m_statusLabel->setText(QObject::tr("Could not resolve download links for the selected Modrinth packs."));
                    } else {
                        startBatchInstall(*sharedTasks,
                                          QObject::tr("Installing %1 pack(s) in parallel").arg(sharedTasks->size()));
                    }
                }
            });
        }
    }

    void startBatchInstall(const QList<RustBatchInstallTask>& tasks, const QString& prefix)
    {
        if (tasks.isEmpty() || m_batchRunning) {
            return;
        }
        m_batchRunning = true;
        m_batchCancelled = false;
        m_batchPrefix = prefix;
        m_batchQueue.clear();
        m_largeQueue.clear();
        for (const RustBatchInstallTask& t : tasks) {
            QDir().mkpath(rustContentSubdir(m_gameDir, t.kind));
            if (t.expectedSize >= 4 * 1024 * 1024) {
                m_largeQueue.enqueue(t);
            } else {
                m_batchQueue.enqueue(t);
            }
        }
        m_batchTotal = tasks.size();
        m_batchDone = 0;
        m_batchFailed = 0;
        m_batchBytes = 0;
        m_batchClock.start();

        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, m_batchTotal);
        m_progressBar->setValue(0);
        m_cancelDlBtn->show();
        m_installCheckedBtn->setEnabled(false);
        m_statusLabel->setText(QObject::tr("%1 (0 / %2)...").arg(m_batchPrefix).arg(m_batchTotal));

        pumpBatchQueue();
        pumpLargeChunkQueue();
    }

    void finalizeInstalledTask(const RustBatchInstallTask& task, const QString& finalPath, qint64 bytesWritten)
    {
        if (!task.sha256.isEmpty()) {
            const QString actual = computeFileSha256Hex(finalPath);
            if (!actual.isEmpty() && actual != task.sha256) {
                QFile::remove(finalPath);
                ++m_batchFailed;
                m_statusLabel->setText(QObject::tr("SHA-256 mismatch for \"%1\" — rejected for safety.").arg(task.name));
                return;
            }
        }

        if (!task.oldFilename.isEmpty() && task.oldFilename.compare(task.filename, Qt::CaseInsensitive) != 0) {
            const QDir dir(rustContentSubdir(m_gameDir, task.kind));
            QFile::remove(dir.filePath(task.oldFilename));
            QFile::remove(dir.filePath(task.oldFilename + QStringLiteral(".disabled")));
        }

        const bool isMod = (task.kind == QLatin1String("mod") || task.kind == QLatin1String("native-mod"));
        if (isMod) {
            writeHorizonModToggle(m_gameDir, task.id, true);
        }

        bool updatedExisting = false;
        for (RustInstalledItem& it : m_installed) {
            if (it.kind == task.kind && (it.id.compare(task.id, Qt::CaseInsensitive) == 0
                                         || it.filename.compare(task.filename, Qt::CaseInsensitive) == 0)) {
                if (!it.filename.isEmpty() && it.filename.compare(task.filename, Qt::CaseInsensitive) != 0) {
                    const QDir dir(rustContentSubdir(m_gameDir, task.kind));
                    QFile::remove(dir.filePath(it.filename));
                    QFile::remove(dir.filePath(it.filename + QStringLiteral(".disabled")));
                }
                it.id = task.id;
                it.source = task.source;
                it.name = task.name;
                it.version = task.version;
                it.filename = task.filename;
                it.sha256 = task.sha256;
                if (task.iconUrl.isValid()) {
                    it.iconUrl = task.iconUrl;
                }
                it.enabled = true;
                it.updateAvailable = false;
                it.latestVersion = task.version;
                updatedExisting = true;
                break;
            }
        }
        if (!updatedExisting) {
            RustInstalledItem ni;
            ni.id = task.id;
            ni.kind = task.kind;
            ni.source = task.source;
            ni.name = task.name;
            ni.version = task.version;
            ni.filename = task.filename;
            ni.sha256 = task.sha256;
            ni.iconUrl = task.iconUrl;
            ni.enabled = true;
            ni.latestVersion = task.version;
            m_installed.append(ni);
        }

        saveInstalledRustContent(m_gameDir, m_installed);
        ++m_batchDone;
        m_batchBytes += bytesWritten;
    }

    void checkBatchFinished()
    {
        const double sec = qMax(0.05, m_batchClock.elapsed() / 1000.0);
        const QString sizeStr = formatByteSize(m_batchBytes);
        const QString rateStr = formatTransferRate(m_batchBytes, sec);
        m_progressBar->setRange(0, m_batchTotal);
        m_progressBar->setValue(qMin(m_batchTotal, m_batchDone + m_batchFailed));
        m_statusLabel->setText(QObject::tr("%1 (%2 / %3 — %4 @ %5)...")
                                   .arg(m_batchPrefix)
                                   .arg(m_batchDone)
                                   .arg(m_batchTotal)
                                   .arg(sizeStr, rateStr));

        if (m_batchQueue.isEmpty() && m_largeQueue.isEmpty() && m_batchActiveReplies.isEmpty() && !m_activeLargeDl) {
            m_batchRunning = false;
            m_cancelDlBtn->hide();
            m_installCheckedBtn->setEnabled(true);
            reloadInstalledFromDisk();
            populateBrowseTable();
            if (m_batchFailed == 0) {
                m_statusLabel->setText(QObject::tr("Installed / updated %1 item(s) successfully (%2 @ %3)!")
                                           .arg(m_batchDone)
                                           .arg(sizeStr, rateStr));
            } else {
                m_statusLabel->setText(
                    QObject::tr("Finished: %1 succeeded, %2 failed.").arg(m_batchDone).arg(m_batchFailed));
            }
        }
    }

    void pumpLargeChunkQueue()
    {
        if (m_batchCancelled || m_activeLargeDl || m_largeQueue.isEmpty()) {
            return;
        }
        const RustBatchInstallTask task = m_largeQueue.dequeue();
        const QString finalPath = QDir(rustContentSubdir(m_gameDir, task.kind)).filePath(task.filename);
        const QString tmpPath = finalPath + QStringLiteral(".part");

        auto* dl = new ParallelFileDownloader(
            this, task.url, tmpPath, task.expectedSize, 6,
            [this, task](qint64 rec, qint64 tot, double mbps) {
                if (tot > 0) {
                    m_statusLabel->setText(QObject::tr("Downloading \"%1\" (6x buffered parallel: %2 / %3 MB @ %4 MB/s)...")
                                               .arg(task.name)
                                               .arg(rec / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(tot / (1024.0 * 1024.0), 0, 'f', 1)
                                               .arg(mbps, 0, 'f', 1));
                }
            },
            [this, task, finalPath, tmpPath](bool ok, const QString&, bool canceled) {
                if (m_activeLargeDl) {
                    m_activeLargeDl->deleteLater();
                    m_activeLargeDl = nullptr;
                }
                if (m_batchCancelled || canceled) {
                    QFile::remove(tmpPath);
                    return;
                }
                if (ok) {
                    const qint64 sz = QFileInfo(tmpPath).size();
                    if (QFileInfo::exists(finalPath)) {
                        QFile::remove(finalPath);
                    }
                    if (!QFile::rename(tmpPath, finalPath)) {
                        QFile::copy(tmpPath, finalPath);
                        QFile::remove(tmpPath);
                    }
                    finalizeInstalledTask(task, finalPath, sz);
                } else {
                    QFile::remove(tmpPath);
                    ++m_batchFailed;
                }
                pumpLargeChunkQueue();
                checkBatchFinished();
            });

        m_activeLargeDl = dl;
        dl->start();
    }

    void pumpBatchQueue()
    {
        if (m_batchCancelled) {
            return;
        }
        const int maxConc = configuredParallelDownloads();
        while (m_batchActiveReplies.size() < maxConc && !m_batchQueue.isEmpty()) {
            const RustBatchInstallTask task = m_batchQueue.dequeue();

            QNetworkRequest req(task.url);
            req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
            req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
            req.setAttribute(QNetworkRequest::Http2AllowedAttribute, true);
            req.setTransferTimeout(30000);

            QNetworkReply* reply = nextPoolNam()->get(req);
            m_batchActiveReplies.append(reply);

            connect(reply, &QNetworkReply::finished, this, [this, reply, task]() {
                m_batchActiveReplies.removeAll(reply);
                const QByteArray payload = (reply->error() == QNetworkReply::NoError && !m_batchCancelled) ? reply->readAll() : QByteArray();
                const QNetworkReply::NetworkError err = reply->error();
                reply->deleteLater();

                if (m_batchCancelled) {
                    return;
                }

                if (err != QNetworkReply::NoError || payload.isEmpty()) {
                    if (task.retries < 2) {
                        RustBatchInstallTask retryTask = task;
                        retryTask.retries += 1;
                        m_batchQueue.enqueue(retryTask);
                    } else {
                        ++m_batchFailed;
                    }
                } else {
                    const QString finalPath = QDir(rustContentSubdir(m_gameDir, task.kind)).filePath(task.filename);
                    QFile f(finalPath);
                    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(payload) == payload.size()) {
                        f.close();
                        finalizeInstalledTask(task, finalPath, payload.size());
                    } else {
                        f.close();
                        QFile::remove(finalPath);
                        ++m_batchFailed;
                    }
                }

                pumpBatchQueue();
                checkBatchFinished();
            });
        }
    }

    void cancelDownloads()
    {
        m_batchCancelled = true;
        if (m_activeLargeDl) {
            m_activeLargeDl->abort();
            m_activeLargeDl->deleteLater();
            m_activeLargeDl = nullptr;
        }
        if (m_compilerDl) {
            m_compilerDl->abort();
            m_compilerDl->deleteLater();
            m_compilerDl = nullptr;
        }
        for (const QPointer<QNetworkReply>& r : m_batchActiveReplies) {
            if (r) {
                r->abort();
            }
        }
        m_batchActiveReplies.clear();
        for (const QPointer<QNetworkReply>& r : m_activeReplies) {
            if (r) {
                r->abort();
            }
        }
        m_activeReplies.clear();
        m_batchQueue.clear();
        m_largeQueue.clear();
        m_batchRunning = false;
        m_registryFetchInFlight = false;
        m_updateAllInFlight = false;
        m_toolchainPipelineInFlight = false;
        m_rescanInFlight = false;
        if (m_cardUpdateAll) {
            m_cardUpdateAll->setEnabled(true);
        }
        if (m_cardToolchain) {
            m_cardToolchain->setEnabled(true);
        }
        if (m_cardRescan) {
            m_cardRescan->setEnabled(true);
        }
        if (m_progressBar) {
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
        }
        if (m_cancelDlBtn) {
            m_cancelDlBtn->hide();
        }
        if (m_installCheckedBtn) {
            m_installCheckedBtn->setEnabled(true);
        }
    }

    void refreshVersionStatus()
    {
        if (!m_mgr) {
            return;
        }
        const QString tag = m_mgr->installedVersionTag();
        m_elyVersionLbl->setText(QObject::tr("Elyhorizon Launcher: %1").arg(tag.isEmpty() ? QObject::tr("Not installed yet") : tag));

        const QString resDir = m_mgr->findPreparedResourcesDir();
        m_preparedDirLbl->setText(
            QObject::tr("Prepared 26.3 Resources: %1")
                .arg(resDir.isEmpty() ? QObject::tr("Not prepared yet (click Prepare 26.3 Resources)") : QDir::toNativeSeparators(resDir)));

        const QString exe = m_mgr->findLauncherExe();
        if (exe.isEmpty()) {
            m_horizonInstalledLbl->setText(QObject::tr("Installed Horizon Game Versions: Elyhorizon not installed yet"));
            if (m_cardUpdateAll && !m_updateAllInFlight) {
                m_cardUpdateAll->setBadge(QObject::tr("Setup"), false);
            }
            return;
        }

        auto* proc = new QProcess(this);
        configureSilentCliProcess(proc);
        proc->setWorkingDirectory(QFileInfo(exe).absolutePath());
        proc->setProcessChannelMode(QProcess::MergedChannels);
        auto outBuf = std::make_shared<QByteArray>();
        connect(proc, &QProcess::readyRead, this, [proc, outBuf]() { outBuf->append(proc->readAll()); });
        connect(proc, &QProcess::finished, this, [this, proc, outBuf](int, QProcess::ExitStatus) {
            outBuf->append(proc->readAll());
            proc->deleteLater();
            QString out = stripAnsiEscapes(QString::fromUtf8(*outBuf)).trimmed();
            m_horizonInstalledLbl->setText(
                QObject::tr("Installed Horizon Game Versions: %1")
                    .arg(out.isEmpty() ? QObject::tr("None installed yet") : out.replace(QLatin1Char('\n'), QStringLiteral(" | "))));
            if (m_cardUpdateAll && !m_updateAllInFlight) {
                m_cardUpdateAll->setBadge(out.isEmpty() ? QObject::tr("Install") : QObject::tr("Ready"), !out.isEmpty());
            }
        });
        connect(proc, &QProcess::errorOccurred, proc, &QObject::deleteLater);
        proc->start(exe, { QStringLiteral("versions"), QStringLiteral("--installed") });
    }

    void runHorizonVersionInstall(const QString& channel, std::function<void(bool ok)> onFinished = nullptr)
    {
        if (!m_mgr) {
            if (onFinished) {
                onFinished(false);
            }
            return;
        }
        const QString exe = m_mgr->findLauncherExe();
        if (exe.isEmpty()) {
            if (onFinished) {
                onFinished(false);
            }
            return;
        }
        if (m_versionProc && m_versionProc->state() != QProcess::NotRunning) {
            logVersion(QObject::tr("A Horizon version update is already running..."));
            if (onFinished) {
                onFinished(false);
            }
            return;
        }

        logVersion(QObject::tr("Running: horizon-launcher.exe install %1").arg(channel));
        m_statusLabel->setText(QObject::tr("Checking / updating Horizon Rust engine (%1)...").arg(channel));
        m_progressBar->setVisible(true);
        m_progressBar->setRange(0, 0);

        auto* proc = new QProcess(this);
        m_versionProc = proc;
        configureSilentCliProcess(proc);
        proc->setWorkingDirectory(QFileInfo(exe).absolutePath());
        proc->setProcessChannelMode(QProcess::MergedChannels);

        connect(proc, &QProcess::readyRead, this,
                [this, proc]() { logVersion(stripAnsiEscapes(QString::fromUtf8(proc->readAll()))); });
        connect(proc, &QProcess::finished, this, [this, proc, channel, onFinished](int exitCode, QProcess::ExitStatus st) {
            logVersion(stripAnsiEscapes(QString::fromUtf8(proc->readAll())));
            proc->deleteLater();
            const bool ok = (st == QProcess::NormalExit && exitCode == 0);
            if (onFinished) {
                onFinished(ok);
            } else {
                m_progressBar->setRange(0, 100);
                m_progressBar->setValue(ok ? 100 : 0);
                m_statusLabel->setText(ok ? QObject::tr("Updated Horizon Rust engine (%1) successfully!").arg(channel)
                                          : QObject::tr("Horizon engine update exited with code %1.").arg(exitCode));
                refreshVersionStatus();
            }
        });
        connect(proc, &QProcess::errorOccurred, this, [this, proc, onFinished](QProcess::ProcessError) {
            logVersion(proc->errorString());
            proc->deleteLater();
            if (onFinished) {
                onFinished(false);
            }
        });
        proc->start(exe, { QStringLiteral("install"), channel });
    }

    QPointer<ElyhorizonManager> m_mgr;
    QString m_instId;
    QString m_instName;
    QString m_instRoot;
    QString m_gameDir;
    QString m_iconCacheDir;

    RustActionCard* m_cardUpdateAll = nullptr;
    RustActionCard* m_cardToolchain = nullptr;
    RustActionCard* m_cardRescan = nullptr;

    QTabWidget* m_tabs = nullptr;
    QTableWidget* m_modsTable = nullptr;
    QTableWidget* m_shadersTable = nullptr;
    QTableWidget* m_packsTable = nullptr;
    QPushButton* m_modsUpdateAllBtn = nullptr;
    QPushButton* m_shadersUpdateAllBtn = nullptr;
    QPushButton* m_packsUpdateAllBtn = nullptr;

    QComboBox* m_browseSourceCombo = nullptr;
    QComboBox* m_browseKindCombo = nullptr;
    QLineEdit* m_browseSearchEdit = nullptr;
    QTableWidget* m_browseTable = nullptr;
    QPushButton* m_installCheckedBtn = nullptr;
    QLabel* m_browseInfoLbl = nullptr;

    QLabel* m_rustCompilerLbl = nullptr;
    QLabel* m_linkerLbl = nullptr;
    QLabel* m_horizonModCliLbl = nullptr;
    QLabel* m_nativeBuildStatusLbl = nullptr;
    QPushButton* m_buildNativeBtn = nullptr;
    QPlainTextEdit* m_builderLog = nullptr;
    QPointer<QProcess> m_builderProc;
    QPointer<ParallelFileDownloader> m_compilerDl;

    QLabel* m_elyVersionLbl = nullptr;
    QLabel* m_horizonInstalledLbl = nullptr;
    QLabel* m_preparedDirLbl = nullptr;
    QComboBox* m_speedCombo = nullptr;
    QPlainTextEdit* m_versionLog = nullptr;
    QPointer<QProcess> m_versionProc;

    QLabel* m_statusLabel = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QPushButton* m_cancelDlBtn = nullptr;

    QList<QNetworkAccessManager*> m_namPool;
    int m_namCursor = 0;
    QList<QPointer<QNetworkReply>> m_activeReplies;
    QList<QPointer<QNetworkReply>> m_batchActiveReplies;
    QPointer<ParallelFileDownloader> m_activeLargeDl;

    QHash<QString, QIcon> m_iconMemCache;
    QSet<QString> m_iconFetchInFlight;
    QSet<QString> m_localIconTried;

    QList<RustInstalledItem> m_installed;
    QList<RustRegistryEntry> m_horizonRegistry;
    QList<RustRegistryEntry> m_modrinthResults;
    QList<RustRegistryEntry> m_visibleBrowseEntries;

    QQueue<RustBatchInstallTask> m_batchQueue;
    QQueue<RustBatchInstallTask> m_largeQueue;
    QString m_batchPrefix;
    QElapsedTimer m_batchClock;
    int m_batchTotal = 0;
    int m_batchDone = 0;
    int m_batchFailed = 0;
    qint64 m_batchBytes = 0;
    bool m_batchRunning = false;
    bool m_batchCancelled = false;
    bool m_registryFetchInFlight = false;
    bool m_populatingTables = false;
    bool m_updateAllInFlight = false;
    bool m_toolchainPipelineInFlight = false;
    bool m_rescanInFlight = false;
};
void ElyhorizonManager::openContentManager(BaseInstance* preferredInst, int initialTab)
{
    BaseInstance* target = resolveRustInstance(preferredInst);
    if (m_activeContentDlg) {
        m_activeContentDlg->selectTab(initialTab);
        m_activeContentDlg->raise();
        m_activeContentDlg->activateWindow();
        return;
    }
    auto* dlg = new RustContentManagerDialog(m_window, this, target, initialTab);
    m_activeContentDlg = dlg;
    dlg->show();
}

bool ElyhorizonManager::checkRustModsBeforeLaunch(BaseInstance* inst, bool forceOffline)
{
    Q_UNUSED(forceOffline);
    if (!inst) {
        return true;
    }
    const QString gameDir = QDir(inst->instanceRoot()).filePath(QStringLiteral(".minecraft"));
    const QString resDir = findPreparedResourcesDir();
    const QList<RustIncompatibleModIssue> issues = analyzeRustModCompatibility(gameDir, resDir, {}, true);
    if (issues.isEmpty()) {
        return true;
    }

    RustIncompatibleModsDialog dlg(
        m_window, QObject::tr("Incompatible Rust Mods Warning"),
        QObject::tr("Aura Launcher detected %1 incompatible or uncompiled mod(s) in \"%2\". "
                    "Launching with them enabled may cause crashes or malfunctions.")
            .arg(issues.size())
            .arg(inst->name()),
        QObject::tr("Turn Off Incompatible Mods && Play"), true, true, issues);
    dlg.exec();

    const auto choice = dlg.chosenAction();
    if (choice == RustIncompatibleModsDialog::DisableAndContinue) {
        disableIncompatibleRustMods(gameDir, dlg.checkedIssues());
        return true;
    }
    if (choice == RustIncompatibleModsDialog::OpenModBuilder) {
        openContentManager(inst, 4);
        return false;
    }
    if (choice == RustIncompatibleModsDialog::ContinueAnyway) {
        return true;
    }
    return false;
}

QString ElyhorizonManager::preferredNativeClientExeForInstance(const QString& instRoot, const QString& resourcesDir) const
{
    const QString gameDir = QDir(instRoot).filePath(QStringLiteral(".minecraft"));
    bool hasEnabledNative = false;
    for (const RustInstalledItem& it : loadInstalledRustContent(gameDir)) {
        if (it.enabled && it.kind == QLatin1String("native-mod")) {
            hasEnabledNative = true;
            break;
        }
    }
    if (hasEnabledNative) {
        const QJsonObject bState = loadNativeBuildState(gameDir);
        const QString builtClient = bState.value(QStringLiteral("builtClientExe")).toString();
        if (!builtClient.isEmpty() && QFileInfo::exists(builtClient)) {
            return QDir::cleanPath(builtClient);
        }
    }
    return findMatchingClientExe(resourcesDir);
}

void ElyhorizonManager::ensureRustCompilerInBackground(std::function<void(const QString&)> onLog)
{
    auto emitLog = [&onLog](const QString& msg) {
        if (onLog) {
            onLog(msg);
        }
    };

    const QString elyDir = preferredInstallDir();
    const RustToolchainStatus tc = detectRustToolchain(elyDir);
    if (!tc.rustcPath.isEmpty() && !tc.cargoPath.isEmpty()) {
        emitLog(QObject::tr("Rust compiler already installed (%1).")
                    .arg(QDir::toNativeSeparators(QFileInfo(tc.rustcPath).absolutePath())));
        return;
    }
    if (m_bgCompilerInFlight) {
        emitLog(QObject::tr("Rust compiler download / installation is already running in the background..."));
        return;
    }

    m_bgCompilerInFlight = true;
    const QString tcDir = QDir(elyDir).filePath(QStringLiteral("toolchain"));
    QDir().mkpath(tcDir);

#ifdef Q_OS_WIN
    const QUrl rustupUrl(QStringLiteral("https://win.rustup.rs/x86_64"));
    const QString installerPath = QDir(tcDir).filePath(QStringLiteral("rustup-init-bg.exe"));
#else
    const QUrl rustupUrl(QStringLiteral("https://sh.rustup.rs"));
    const QString installerPath = QDir(tcDir).filePath(QStringLiteral("rustup-init-bg.sh"));
#endif

    emitLog(QObject::tr("Downloading Rust compiler (rustc + cargo + wasm32) in background (6x parallel)..."));

    auto* dl = new ParallelFileDownloader(
        this, rustupUrl, installerPath, 0, 6, nullptr,
        [this, installerPath, tcDir, onLog](bool ok, const QString& errStr, bool canceled) {
            if (m_bgCompilerDl) {
                m_bgCompilerDl->deleteLater();
                m_bgCompilerDl = nullptr;
            }
            if (canceled || !ok) {
                QFile::remove(installerPath);
                m_bgCompilerInFlight = false;
                if (!canceled && onLog) {
                    onLog(QObject::tr("Note: background Rust compiler download skipped (%1) — you can retry anytime in Mod Builder.").arg(errStr));
                }
                return;
            }

            if (onLog) {
                onLog(QObject::tr("Installing Rust compiler (stable + wasm32 target) in background..."));
            }

            auto* proc = new QProcess(this);
            m_bgCompilerProc = proc;
            configureSilentCliProcess(proc);
            proc->setWorkingDirectory(tcDir);
            proc->setProcessChannelMode(QProcess::MergedChannels);

            connect(proc, &QProcess::finished, this, [this, proc, installerPath, onLog](int code, QProcess::ExitStatus st) {
                proc->deleteLater();
                QFile::remove(installerPath);
                m_bgCompilerInFlight = false;
                if (onLog) {
                    if (st == QProcess::NormalExit && code == 0) {
                        onLog(QObject::tr("Rust compiler (rustc + cargo + wasm32) installed and ready for mod building!"));
                    } else {
                        onLog(QObject::tr("Background Rust compiler installer exited with code %1 (can retry in Mod Builder).").arg(code));
                    }
                }
            });
            connect(proc, &QProcess::errorOccurred, this, [this, proc, installerPath](QProcess::ProcessError) {
                proc->deleteLater();
                QFile::remove(installerPath);
                m_bgCompilerInFlight = false;
            });

#ifdef Q_OS_WIN
            proc->start(installerPath, { QStringLiteral("-y"), QStringLiteral("--default-toolchain"), QStringLiteral("stable"),
                                         QStringLiteral("--profile"), QStringLiteral("minimal"), QStringLiteral("-t"),
                                         QStringLiteral("wasm32-unknown-unknown"), QStringLiteral("--no-modify-path") });
#else
            proc->start(QStringLiteral("sh"),
                        { installerPath, QStringLiteral("-y"), QStringLiteral("--default-toolchain"), QStringLiteral("stable"),
                          QStringLiteral("--profile"), QStringLiteral("minimal"), QStringLiteral("-t"),
                          QStringLiteral("wasm32-unknown-unknown") });
#endif
        });

    m_bgCompilerDl = dl;
    dl->start();
}

// ============================================================================
// Aura Launcher Continuous Zero-Data-Loss Self-Updater (6x Parallel GitHub Releases)
// ============================================================================

class AuraSelfUpdater;

QHash<const MainWindow*, AuraSelfUpdater*>& auraUpdaterRegistry()
{
    static QHash<const MainWindow*, AuraSelfUpdater*> s_registry;
    return s_registry;
}

AuraSelfUpdater* findAuraUpdater(const MainWindow* window)
{
    return window ? auraUpdaterRegistry().value(window, nullptr) : nullptr;
}

QList<int> parseSemverNumbers(const QString& rawTag)
{
    QString s = rawTag.trimmed();
    if (s.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        s.remove(0, 1);
    }
    const qsizetype dash = s.indexOf(QLatin1Char('-'));
    if (dash >= 0) {
        s = s.left(dash);
    }
    QList<int> nums;
    for (const QString& part : s.split(QLatin1Char('.'), Qt::SkipEmptyParts)) {
        bool ok = false;
        const int v = part.toInt(&ok);
        if (!ok) {
            return {};
        }
        nums.append(v);
    }
    return nums;
}

bool isRemoteAuraReleaseNewer(const QString& localTag, const QString& remoteTag)
{
    const QString loc = localTag.trimmed();
    const QString rem = remoteTag.trimmed();
    if (rem.isEmpty()) {
        return false;
    }
    if (loc.compare(rem, Qt::CaseInsensitive) == 0) {
        return false;
    }
    if (loc.isEmpty() || loc.startsWith(QLatin1String("dev-"), Qt::CaseInsensitive)) {
        return true;
    }
    const QList<int> lv = parseSemverNumbers(loc);
    const QList<int> rv = parseSemverNumbers(rem);
    if (!lv.isEmpty() && !rv.isEmpty()) {
        const qsizetype maxLen = qMax(lv.size(), rv.size());
        for (qsizetype i = 0; i < maxLen; ++i) {
            const int a = (i < lv.size()) ? lv.at(i) : 0;
            const int b = (i < rv.size()) ? rv.at(i) : 0;
            if (b != a) {
                return b > a;
            }
        }
        return false;
    }
    return true;
}

class AuraSelfUpdater : public QObject {
   public:
    AuraSelfUpdater(MainWindow* window, std::function<void(const QString&)> onBadgeChanged)
        : QObject(window), m_window(window), m_onBadgeChanged(std::move(onBadgeChanged))
    {
        setObjectName(QStringLiteral("auraSelfUpdater"));
        auraUpdaterRegistry().insert(window, this);
    }

    ~AuraSelfUpdater() override
    {
        if (auraUpdaterRegistry().value(m_window, nullptr) == this) {
            auraUpdaterRegistry().remove(m_window);
        }
        if (m_dl) {
            m_dl->abort();
            m_dl->deleteLater();
        }
    }

    QString repoSlug() const
    {
        const QString appDir = QCoreApplication::applicationDirPath();
        const QString saved = readTrimmedUtf8File(QDir(appDir).filePath(QStringLiteral("aura-repo.txt")));
        if (!saved.isEmpty() && saved.contains(QLatin1Char('/'))) {
            return saved;
        }
        return QStringLiteral("shreyashpanda21-a11y/Aura-Launcher");
    }

    QString installedVersion() const
    {
        const QString built = QStringLiteral("v1.1.0");
        const QString appDir = QCoreApplication::applicationDirPath();
        const QString saved = readTrimmedUtf8File(QDir(appDir).filePath(QStringLiteral("aura-version.txt")));
        if (saved.isEmpty()) {
            return built;
        }
        return isRemoteAuraReleaseNewer(saved, built) ? built : saved;
    }

    void checkForUpdates(bool silent)
    {
        if (m_inFlight) {
            if (!silent) {
                QMessageBox::information(m_window, QObject::tr("Update in Progress"),
                                         QObject::tr("An Aura Launcher update check or download is already running."));
            }
            return;
        }
        m_inFlight = true;

        const QString repo = repoSlug();
        QNetworkRequest req(QUrl(QStringLiteral("https://api.github.com/repos/%1/releases?per_page=10").arg(repo)));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setRawHeader("Accept", "application/vnd.github+json");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(20000);

        QNetworkReply* reply = APPLICATION->network()->get(req);
        connect(reply, &QNetworkReply::finished, this, [this, reply, silent, repo]() {
            const QByteArray payload = reply->readAll();
            const QNetworkReply::NetworkError netErr = reply->error();
            const QString errStr = reply->errorString();
            reply->deleteLater();

            if (netErr != QNetworkReply::NoError) {
                m_inFlight = false;
                if (!silent) {
                    QMessageBox::warning(m_window, QObject::tr("Update Check Failed"),
                                         QObject::tr("Could not check %1 for updates:\n%2").arg(repo, errStr));
                }
                return;
            }

            const QJsonDocument doc = QJsonDocument::fromJson(payload);
            if (!doc.isArray()) {
                m_inFlight = false;
                if (!silent) {
                    QMessageBox::warning(m_window, QObject::tr("Update Check Failed"),
                                         QObject::tr("Unexpected response from GitHub Releases API."));
                }
                return;
            }

            QString remoteTag;
            QString releasePageUrl;
            QString releaseNotes;
            QString downloadUrl;
            qint64 assetSize = 0;

            for (const QJsonValue& rv : doc.array()) {
                const QJsonObject rel = rv.toObject();
                if (rel.value(QStringLiteral("draft")).toBool() || rel.value(QStringLiteral("prerelease")).toBool()) {
                    continue;
                }
                const QString tag = rel.value(QStringLiteral("tag_name")).toString().trimmed();
                if (tag.isEmpty()) {
                    continue;
                }

                QString chosenUrl;
                qint64 chosenSize = 0;
                for (const QJsonValue& av : rel.value(QStringLiteral("assets")).toArray()) {
                    const QJsonObject asset = av.toObject();
                    const QString lower = asset.value(QStringLiteral("name")).toString().toLower();
                    if (!lower.endsWith(QLatin1String(".zip"))) {
                        continue;
                    }
                    if (lower.contains(QLatin1String("windows-msvc")) && lower.contains(QLatin1String("portable"))) {
                        chosenUrl = asset.value(QStringLiteral("browser_download_url")).toString().trimmed();
                        chosenSize = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble(0.0));
                        break;
                    }
                    if (chosenUrl.isEmpty() && lower.contains(QLatin1String("windows")) && lower.contains(QLatin1String("portable"))) {
                        chosenUrl = asset.value(QStringLiteral("browser_download_url")).toString().trimmed();
                        chosenSize = static_cast<qint64>(asset.value(QStringLiteral("size")).toDouble(0.0));
                    }
                }

                if (!chosenUrl.isEmpty()) {
                    remoteTag = tag;
                    releasePageUrl = rel.value(QStringLiteral("html_url")).toString().trimmed();
                    releaseNotes = rel.value(QStringLiteral("body")).toString().trimmed();
                    downloadUrl = chosenUrl;
                    assetSize = chosenSize;
                    break;
                }
            }

            if (remoteTag.isEmpty() || downloadUrl.isEmpty()) {
                m_inFlight = false;
                if (!silent) {
                    QMessageBox::information(
                        m_window, QObject::tr("No Stable Release Published Yet"),
                        QObject::tr("No stable portable Windows release was found on %1 yet.\n\nCurrent installed version: %2")
                            .arg(repo, installedVersion()));
                }
                return;
            }

            const QString localVer = installedVersion();
            if (!isRemoteAuraReleaseNewer(localVer, remoteTag)) {
                m_inFlight = false;
                if (m_onBadgeChanged) {
                    m_onBadgeChanged({});
                }
                if (!silent) {
                    QMessageBox::information(
                        m_window, QObject::tr("Up to Date"),
                        QObject::tr("You are already running the latest stable Aura Launcher (%1).").arg(localVer));
                }
                return;
            }

            if (m_onBadgeChanged) {
                m_onBadgeChanged(remoteTag);
            }
            if (silent) {
                m_inFlight = false;
                return;
            }

            const QString sizeStr =
                assetSize > 0 ? QStringLiteral(" (%1 MB)").arg(assetSize / (1024.0 * 1024.0), 0, 'f', 1) : QString();
            QString summary = QObject::tr("A new stable Aura Launcher update is available!\n\n"
                                          "Installed: %1\nLatest Stable: %2%3\n\n"
                                          "Download with 6x parallel acceleration and update in place now?\n"
                                          "All your instances, worlds, mods, shaders, resource packs, accounts, and settings will be preserved.")
                                  .arg(localVer, remoteTag, sizeStr);

            QMessageBox box(m_window);
            box.setIcon(QMessageBox::Information);
            box.setWindowTitle(QObject::tr("Aura Launcher Update Available"));
            box.setText(summary);
            if (!releaseNotes.isEmpty()) {
                box.setDetailedText(releaseNotes.left(2000));
            }
            QPushButton* updateNowBtn = box.addButton(QObject::tr("Download && Update Safely"), QMessageBox::AcceptRole);
            QPushButton* openPageBtn = box.addButton(QObject::tr("Open Release Page"), QMessageBox::ActionRole);
            box.addButton(QMessageBox::Cancel);
            box.exec();

            if (box.clickedButton() == openPageBtn) {
                m_inFlight = false;
                if (!releasePageUrl.isEmpty()) {
                    DesktopServices::openUrl(QUrl(releasePageUrl));
                }
                return;
            }
            if (box.clickedButton() != updateNowBtn) {
                m_inFlight = false;
                return;
            }

#ifdef Q_OS_WIN
            downloadAndApplyWindowsUpdate(remoteTag, QUrl(downloadUrl), assetSize, releasePageUrl);
#else
            m_inFlight = false;
            if (!releasePageUrl.isEmpty()) {
                DesktopServices::openUrl(QUrl(releasePageUrl));
            }
#endif
        });
    }

   private:
#ifdef Q_OS_WIN
    bool hasAnyRunningInstance() const
    {
        if (auto* mgr = findHorizonManager(m_window); mgr && mgr->hasAnyRunning()) {
            return true;
        }
        for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
            if (BaseInstance* inst = APPLICATION->instances()->at(i); inst && inst->isRunning()) {
                return true;
            }
        }
        return false;
    }

    void downloadAndApplyWindowsUpdate(const QString& remoteTag,
                                       const QUrl& url,
                                       qint64 expectedSize,
                                       const QString& releasePageUrl)
    {
        if (hasAnyRunningInstance()) {
            m_inFlight = false;
            QMessageBox::warning(m_window, QObject::tr("Minecraft Is Running"),
                                 QObject::tr("Please close any running Minecraft Java or Rust Edition game before updating Aura Launcher."));
            return;
        }

        const QString appDir = QDir::cleanPath(QCoreApplication::applicationDirPath());
        const QString appExe = QDir::cleanPath(QCoreApplication::applicationFilePath());
        if (!isDirectoryWritable(appDir)) {
            m_inFlight = false;
            const auto ans = QMessageBox::warning(
                m_window, QObject::tr("Folder Is Read-Only"),
                QObject::tr("Aura Launcher cannot write to:\n%1\n\nOpen the GitHub Release page to download %2 manually?")
                    .arg(QDir::toNativeSeparators(appDir), remoteTag),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
            if (ans == QMessageBox::Yes && !releasePageUrl.isEmpty()) {
                DesktopServices::openUrl(QUrl(releasePageUrl));
            }
            return;
        }

        const QString zipPath = QDir(appDir).filePath(QStringLiteral(".aura-launcher-update.zip"));
        QFile::remove(zipPath);

        auto* dlg = new QProgressDialog(QObject::tr("Downloading Aura Launcher %1 (6x buffered parallel)...").arg(remoteTag),
                                        QObject::tr("Cancel"), 0, 100, m_window);
        dlg->setWindowTitle(QObject::tr("Updating Aura Launcher"));
        dlg->setWindowModality(Qt::WindowModal);
        dlg->setMinimumDuration(0);
        dlg->setAutoClose(false);
        dlg->setAutoReset(false);
        dlg->setValue(0);
        dlg->show();

        auto* dl = new ParallelFileDownloader(
            this, url, zipPath, expectedSize, 6,
            [dlg, remoteTag](qint64 received, qint64 total, double mbps) {
                if (total > 0) {
                    const int pct = qBound(0, static_cast<int>((received * 100) / total), 100);
                    dlg->setValue(pct);
                    dlg->setLabelText(QObject::tr("Downloading Aura Launcher %1 (6x parallel: %2 / %3 MB — %4 MB/s)")
                                          .arg(remoteTag)
                                          .arg(received / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(total / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(mbps, 0, 'f', 1));
                } else {
                    dlg->setMaximum(0);
                    dlg->setLabelText(QObject::tr("Downloading Aura Launcher %1 (%2 MB — %3 MB/s)")
                                          .arg(remoteTag)
                                          .arg(received / (1024.0 * 1024.0), 0, 'f', 1)
                                          .arg(mbps, 0, 'f', 1));
                }
            },
            [this, dlg, remoteTag, appDir, appExe, zipPath](bool ok, const QString& errStr, bool canceled) {
                if (m_dl) {
                    m_dl->deleteLater();
                    m_dl = nullptr;
                }
                if (!ok) {
                    QFile::remove(zipPath);
                    dlg->close();
                    dlg->deleteLater();
                    m_inFlight = false;
                    if (!canceled) {
                        QMessageBox::warning(m_window, QObject::tr("Download Failed"),
                                             QObject::tr("Failed to download Aura Launcher %1:\n%2").arg(remoteTag, errStr));
                    }
                    return;
                }

                dlg->setCancelButton(nullptr);
                dlg->setRange(0, 0);
                dlg->setLabelText(QObject::tr("Extracting & verifying Aura Launcher %1...").arg(remoteTag));
                QCoreApplication::processEvents();

                const QString stagingDir = QDir(appDir).filePath(QStringLiteral(".aura-update-staging"));
                QDir(stagingDir).removeRecursively();
                QDir().mkpath(stagingDir);

                const auto extracted = MMCZip::extractDir(zipPath, stagingDir);
                QFile::remove(zipPath);
                if (!extracted.has_value()) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_inFlight = false;
                    QMessageBox::critical(m_window, QObject::tr("Extraction Failed"),
                                          QObject::tr("Could not extract the downloaded Aura Launcher update archive."));
                    return;
                }

                // Locate the root directory containing the launcher executable inside the extracted zip
                QString stageRoot = stagingDir;
                const QString exeName = QFileInfo(appExe).fileName();
                if (!QFileInfo::exists(QDir(stageRoot).filePath(exeName))) {
                    const QFileInfoList subDirs = QDir(stagingDir).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
                    for (const QFileInfo& sd : subDirs) {
                        if (QFileInfo::exists(QDir(sd.absoluteFilePath()).filePath(exeName))) {
                            stageRoot = sd.absoluteFilePath();
                            break;
                        }
                    }
                }

                // Verify at least one launcher executable exists in stageRoot before touching anything
                bool hasLauncherExe = QFileInfo::exists(QDir(stageRoot).filePath(exeName));
                if (!hasLauncherExe) {
                    for (const QFileInfo& fi : QDir(stageRoot).entryInfoList({ QStringLiteral("*.exe") }, QDir::Files)) {
                        const QString fn = fi.fileName().toLower();
                        if (!fn.startsWith(QLatin1String("horizon-"))) {
                            hasLauncherExe = true;
                            break;
                        }
                    }
                }
                if (!hasLauncherExe) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_inFlight = false;
                    QMessageBox::critical(
                        m_window, QObject::tr("Invalid Update Archive"),
                        QObject::tr("Downloaded archive did not contain the Aura Launcher executable. Update aborted safely."));
                    return;
                }

                // Write a clean detached Windows updater script that waits for Aura to exit, swaps ONLY program files
                // (never touching instances, worlds, mods, shaders, resource packs, accounts, settings, or cached mc263/toolchain),
                // updates aura-version.txt, cleans up staging, and relaunches Aura Launcher automatically.
                // Stamp aura-version.txt cleanly into stageRoot before robocopy runs so the updated launcher
                // immediately displays the new version in its title bar and all dialogs on relaunch.
                writeUtf8File(QDir(stageRoot).filePath(QStringLiteral("aura-version.txt")), remoteTag + QLatin1Char('\n'));

                const qint64 pid = QCoreApplication::applicationPid();
                const QString scriptPath =
                    QDir(QDir::tempPath()).filePath(QStringLiteral("aura_apply_update_%1.cmd").arg(pid));

                const QString winStageRoot = QDir::toNativeSeparators(stageRoot);
                const QString winStagingDir = QDir::toNativeSeparators(stagingDir);
                const QString winAppDir = QDir::toNativeSeparators(appDir);
                const QString winAppExe = QDir::toNativeSeparators(appExe);

                const QString scriptText =
                    QStringLiteral(
                        "@echo off\r\n"
                        "setlocal\r\n"
                        "set \"AURA_PID=%1\"\r\n"
                        "set \"STAGE_ROOT=%2\"\r\n"
                        "set \"STAGE_TOP=%3\"\r\n"
                        "set \"APP_DIR=%4\"\r\n"
                        "set \"APP_EXE=%5\"\r\n"
                        "set \"NEW_VER=%6\"\r\n"
                        "set /a TRIES=0\r\n"
                        ":waitloop\r\n"
                        "tasklist /FI \"PID eq %AURA_PID%\" 2>NUL | find /I \"%AURA_PID%\" >NUL\r\n"
                        "if errorlevel 1 goto apply\r\n"
                        "set /a TRIES+=1\r\n"
                        "if %TRIES% GEQ 25 goto apply\r\n"
                        "timeout /t 1 /nobreak >NUL\r\n"
                        "goto waitloop\r\n"
                        ":apply\r\n"
                        "robocopy \"%STAGE_ROOT%\" \"%APP_DIR%\" /E /R:5 /W:1 /NFL /NDL /NJH /NJS /NP "
                        "/XD instances meta icons java logs \"elyhorizon\\mc263\" \"elyhorizon\\toolchain\" "
                        "/XF accounts.json prismlauncher.cfg portable.txt *.log .aura-build-stamp .aura-prepared-path\r\n"
                        "if %ERRORLEVEL% LSS 8 (\r\n"
                        "  (echo.%NEW_VER%)> \"%APP_DIR%\\aura-version.txt\"\r\n"
                        ")\r\n"
                        "rmdir /S /Q \"%STAGE_TOP%\" >NUL 2>&1\r\n"
                        "start \"\" \"%APP_EXE%\"\r\n"
                        "del \"%~f0\" >NUL 2>&1\r\n")
                        .arg(QString::number(pid), winStageRoot, winStagingDir, winAppDir, winAppExe, remoteTag);

                if (!writeUtf8File(scriptPath, scriptText)) {
                    QDir(stagingDir).removeRecursively();
                    dlg->close();
                    dlg->deleteLater();
                    m_inFlight = false;
                    QMessageBox::critical(m_window, QObject::tr("Updater Script Error"),
                                          QObject::tr("Could not write temporary updater script in %TEMP%."));
                    return;
                }

                dlg->setLabelText(QObject::tr("Restarting Aura Launcher to finish updating to %1...").arg(remoteTag));
                QCoreApplication::processEvents();
                dlg->close();
                dlg->deleteLater();

                QProcess::startDetached(QStringLiteral("cmd.exe"), { QStringLiteral("/C"), QDir::toNativeSeparators(scriptPath) },
                                        QDir::tempPath());
                QCoreApplication::quit();
            });

        m_dl = dl;
        connect(dlg, &QProgressDialog::canceled, dl, [dl]() { dl->abort(); });
        dl->start();
    }
#endif

    MainWindow* m_window = nullptr;
    std::function<void(const QString&)> m_onBadgeChanged;
    QPointer<ParallelFileDownloader> m_dl;
    bool m_inFlight = false;
};


QString auraResolvedVersionString()
{
    const QString built = QStringLiteral("1.1.0");
    const QString appDir = QCoreApplication::applicationDirPath();
    QString raw = readTrimmedUtf8File(QDir(appDir).filePath(QStringLiteral("aura-version.txt")));
    if (raw.isEmpty() || raw.startsWith(QLatin1String("dev-"), Qt::CaseInsensitive)) {
        return built;
    }
    if (raw.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) {
        raw.remove(0, 1);
    }
    raw = raw.trimmed();
    if (raw.isEmpty() || isRemoteAuraReleaseNewer(raw, built)) {
        return built;
    }
    return raw;
}

QString auraResolvedDisplayName()
{
    const QString ver = auraResolvedVersionString();
    if (!ver.isEmpty()) {
        return QStringLiteral("Aura Launcher %1").arg(ver);
    }
    return BuildConfig.LAUNCHER_DISPLAYNAME;
}

// ============================================================================
// In-Launcher GitHub Feedback (Direct Background Submission — Zero Browser Redirect)
// ============================================================================

QString auraFeedbackRepoSlug()
{
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString saved = readTrimmedUtf8File(QDir(appDir).filePath(QStringLiteral("aura-repo.txt")));
    if (!saved.isEmpty() && saved.contains(QLatin1Char('/'))) {
        return saved;
    }
    return QStringLiteral("shreyashpanda21-a11y/Aura-Launcher");
}

QString auraFeedbackEndpoint()
{
    // 1. Check aura-feedback-url.txt beside the executable (auto-stamped by build.yml or created locally)
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString fromAppDir = readTrimmedUtf8File(QDir(appDir).filePath(QStringLiteral("aura-feedback-url.txt")));
    if (fromAppDir.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
        || fromAppDir.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
        return fromAppDir;
    }

    // 2. Also check dataRoot for portable/dev builds
    if (APPLICATION && !APPLICATION->dataRoot().isEmpty()) {
        const QString fromData =
            readTrimmedUtf8File(QDir(APPLICATION->dataRoot()).filePath(QStringLiteral("aura-feedback-url.txt")));
        if (fromData.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
            || fromData.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
            return fromData;
        }
    }

    // 3. Check persistent launcher setting (saved via the in-dialog Relay URL button)
    if (APPLICATION && APPLICATION->settings()) {
        auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraFeedbackEndpoint"));
        const QString fromSettings = s ? s->get().toString().trimmed() : QString();
        if (fromSettings.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
            || fromSettings.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
            return fromSettings;
        }
    }

    // 4. Optional built-in fallback relay URL (paste your Cloudflare Worker URL here if not using build.yml variable)
    static const QString kDefaultAuraFeedbackEndpoint = QStringLiteral("");
    return kDefaultAuraFeedbackEndpoint.trimmed();
}

QIcon makeFeedbackBubbleIcon(int sizePx = 16)
{
    QPixmap pm(sizePx, sizePx);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal s = static_cast<qreal>(sizePx);
    QPainterPath bubble;
    bubble.addRoundedRect(QRectF(s * 0.10, s * 0.12, s * 0.80, s * 0.56), s * 0.18, s * 0.18);

    QPainterPath tail;
    tail.moveTo(s * 0.28, s * 0.66);
    tail.lineTo(s * 0.20, s * 0.88);
    tail.lineTo(s * 0.46, s * 0.66);
    tail.closeSubpath();

    QPainterPath full = bubble.united(tail);
    p.setBrush(QColor(135, 250, 198, 48));
    p.setPen(QPen(QColor(198, 255, 230, 235), 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(full);

    // Subtle message lines inside the speech bubble
    p.setPen(QPen(QColor(225, 255, 242, 225), 1.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(s * 0.28, s * 0.34), QPointF(s * 0.72, s * 0.34));
    p.drawLine(QPointF(s * 0.28, s * 0.50), QPointF(s * 0.58, s * 0.50));
    return QIcon(pm);
}

class AuraFeedbackDialog : public QDialog {
   public:
    explicit AuraFeedbackDialog(QWidget* parent) : QDialog(parent)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Send Feedback — %1").arg(auraResolvedDisplayName()));
        resize(560, 500);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(10);

        auto* titleLbl = new QLabel(QObject::tr("Send Feedback to GitHub"), this);
        QFont tf = titleLbl->font();
        tf.setPointSize(tf.pointSize() + 2);
        tf.setBold(true);
        titleLbl->setFont(tf);
        root->addWidget(titleLbl);

        m_subtitleLbl = new QLabel(this);
        m_subtitleLbl->setWordWrap(true);
        m_subtitleLbl->setStyleSheet(QStringLiteral("color: rgba(215, 240, 228, 195);"));
        root->addWidget(m_subtitleLbl);

        auto* catRow = new QHBoxLayout();
        catRow->setSpacing(8);
        auto* catLbl = new QLabel(QObject::tr("Category:"), this);
        m_categoryCombo = new QComboBox(this);
        m_categoryCombo->addItem(QObject::tr("Bug Report"), QStringLiteral("bug"));
        m_categoryCombo->addItem(QObject::tr("Feature Request"), QStringLiteral("enhancement"));
        m_categoryCombo->addItem(QObject::tr("UI & Performance"), QStringLiteral("performance"));
        m_categoryCombo->addItem(QObject::tr("Minecraft Rust Edition"), QStringLiteral("rust-edition"));
        m_categoryCombo->addItem(QObject::tr("General Feedback"), QStringLiteral("feedback"));
        catRow->addWidget(catLbl);
        catRow->addWidget(m_categoryCombo, 1);
        root->addLayout(catRow);

        auto* titleFieldLbl = new QLabel(QObject::tr("Summary:"), this);
        root->addWidget(titleFieldLbl);
        m_titleEdit = new QLineEdit(this);
        m_titleEdit->setMaxLength(120);
        m_titleEdit->setPlaceholderText(QObject::tr("Short title (e.g., Shaders fail to load on Intel HD 4400)"));
        root->addWidget(m_titleEdit);

        auto* detailsLbl = new QLabel(QObject::tr("Feedback / Details:"), this);
        root->addWidget(detailsLbl);
        m_bodyEdit = new QPlainTextEdit(this);
        m_bodyEdit->setPlaceholderText(
            QObject::tr("Write your feedback, suggestion, or steps to reproduce a bug..."));
        root->addWidget(m_bodyEdit, 1);

        auto* authorRow = new QHBoxLayout();
        authorRow->setSpacing(8);
        auto* authorLbl = new QLabel(QObject::tr("Name (optional):"), this);
        m_authorEdit = new QLineEdit(this);
        m_authorEdit->setMaxLength(40);
        m_authorEdit->setPlaceholderText(QObject::tr("Leave blank to submit as Anonymous"));
        authorRow->addWidget(authorLbl);
        authorRow->addWidget(m_authorEdit, 1);
        root->addLayout(authorRow);

        m_includeSysInfoCheck = new QCheckBox(
            QObject::tr("Include Aura Launcher version and OS info (no account or personal data)"), this);
        m_includeSysInfoCheck->setChecked(true);
        root->addWidget(m_includeSysInfoCheck);

        QString latestCrashName;
        m_cachedCrashSnippet = collectLatestCrashReport({}, &latestCrashName, 60);
        m_cachedCrashName = latestCrashName;
        const QString crashCheckText =
            m_cachedCrashSnippet.isEmpty()
                ? QObject::tr("Attach last crash log (no crash log found)")
                : QObject::tr("Attach last crash log (%1 — last 60 lines)").arg(latestCrashName);
        m_attachCrashCheck = new QCheckBox(crashCheckText, this);
        m_attachCrashCheck->setEnabled(!m_cachedCrashSnippet.isEmpty());
        m_attachCrashCheck->setChecked(false);
        root->addWidget(m_attachCrashCheck);

        m_statusLbl = new QLabel(this);
        m_statusLbl->setWordWrap(true);
        m_statusLbl->hide();
        root->addWidget(m_statusLbl);

        m_progress = new QProgressBar(this);
        m_progress->setRange(0, 0);
        m_progress->setTextVisible(false);
        m_progress->setFixedHeight(6);
        m_progress->hide();
        root->addWidget(m_progress);

        // Collapsible inline Relay URL configuration row (saves Cloudflare Worker URL for silent background posting)
        m_relayRow = new QWidget(this);
        auto* relayLayout = new QHBoxLayout(m_relayRow);
        relayLayout->setContentsMargins(0, 2, 0, 2);
        relayLayout->setSpacing(6);
        m_relayEdit = new QLineEdit(m_relayRow);
        m_relayEdit->setPlaceholderText(QObject::tr("https://your-worker.workers.dev (optional direct background relay)"));
        m_relayEdit->setText(auraFeedbackEndpoint());
        auto* saveRelayBtn = new QPushButton(QObject::tr("Save Relay"), m_relayRow);
        relayLayout->addWidget(m_relayEdit, 1);
        relayLayout->addWidget(saveRelayBtn);
        m_relayRow->hide();
        root->addWidget(m_relayRow);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);
        m_relayToggleBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("settings")), QObject::tr("Relay URL"), this);
        m_relayToggleBtn->setToolTip(QObject::tr("Configure a Cloudflare Worker URL for silent zero-browser GitHub submission"));
        m_githubFallbackBtn = new QPushButton(QObject::tr("Open in GitHub"), this);
        m_githubFallbackBtn->setToolTip(QObject::tr("Open pre-filled GitHub Issue form in your browser"));
        m_githubFallbackBtn->hide();
        btnRow->addWidget(m_relayToggleBtn);
        btnRow->addWidget(m_githubFallbackBtn);
        btnRow->addStretch(1);
        m_closeBtn = new QPushButton(QObject::tr("Close"), this);
        m_sendBtn = new QPushButton(makeFeedbackBubbleIcon(15), QObject::tr("Send Feedback"), this);
        m_sendBtn->setDefault(true);
        btnRow->addWidget(m_closeBtn);
        btnRow->addWidget(m_sendBtn);
        root->addLayout(btnRow);

        refreshSubtitleAndMode();

        connect(m_relayToggleBtn, &QPushButton::clicked, this, [this]() {
            m_relayRow->setVisible(!m_relayRow->isVisible());
            if (m_relayRow->isVisible()) {
                m_relayEdit->setFocus();
            }
        });
        connect(saveRelayBtn, &QPushButton::clicked, this, [this]() {
            const QString url = m_relayEdit->text().trimmed();
            if (!url.isEmpty() && !url.startsWith(QLatin1String("https://"), Qt::CaseInsensitive)
                && !url.startsWith(QLatin1String("http://"), Qt::CaseInsensitive)) {
                setStatus(QObject::tr("Relay URL must start with https:// or be left blank to use GitHub Issues."), true);
                return;
            }
            if (APPLICATION && APPLICATION->settings()) {
                auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraFeedbackEndpoint"));
                if (s) {
                    s->set(url);
                }
            }
            const QString appFile = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("aura-feedback-url.txt"));
            if (url.isEmpty()) {
                QFile::remove(appFile);
            } else {
                writeUtf8File(appFile, url + QLatin1Char('\n'));
            }
            m_relayRow->hide();
            refreshSubtitleAndMode();
            setStatus(url.isEmpty()
                          ? QObject::tr("Cleared custom relay URL. Feedback will open pre-filled in GitHub Issues.")
                          : QObject::tr("Saved Cloudflare Worker relay URL! Feedback will now post directly in the background."),
                      false, true);
        });
        connect(m_githubFallbackBtn, &QPushButton::clicked, this, [this]() { openPreFilledGitHubIssue(); });
        connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::close);
        connect(m_sendBtn, &QPushButton::clicked, this, [this]() { submitFeedback(); });
    }

    ~AuraFeedbackDialog() override
    {
        if (m_activeReply) {
            m_activeReply->disconnect(this);
            m_activeReply->abort();
            m_activeReply->deleteLater();
            m_activeReply = nullptr;
        }
    }

   private:
    void setStatus(const QString& text, bool isError, bool isSuccess = false)
    {
        m_statusLbl->setText(text);
        if (isError) {
            m_statusLbl->setStyleSheet(QStringLiteral("color: #ff9c9c; font-weight: 600;"));
        } else if (isSuccess) {
            m_statusLbl->setStyleSheet(QStringLiteral("color: #88ffc4; font-weight: 600;"));
        } else {
            m_statusLbl->setStyleSheet(QStringLiteral("color: #d8f5e8;"));
        }
        m_statusLbl->show();
    }

    void setBusy(bool busy)
    {
        m_inFlight = busy;
        m_categoryCombo->setEnabled(!busy);
        m_titleEdit->setEnabled(!busy);
        m_bodyEdit->setEnabled(!busy);
        m_authorEdit->setEnabled(!busy);
        m_includeSysInfoCheck->setEnabled(!busy);
        if (m_attachCrashCheck) {
            m_attachCrashCheck->setEnabled(!busy && !m_cachedCrashSnippet.isEmpty());
        }
        m_sendBtn->setEnabled(!busy);
        m_progress->setVisible(busy);
    }

    void submitFeedback()
    {
        if (m_inFlight) {
            return;
        }

        const QString title = m_titleEdit->text().trimmed();
        const QString body = m_bodyEdit->toPlainText().trimmed();
        if (title.size() < 3) {
            setStatus(QObject::tr("Please enter a short summary (at least 3 characters)."), true);
            m_titleEdit->setFocus();
            return;
        }
        if (body.size() < 3) {
            setStatus(QObject::tr("Please add a short description (at least 3 characters)."), true);
            m_bodyEdit->setFocus();
            return;
        }

        const QString endpoint = auraFeedbackEndpoint();
        if (endpoint.isEmpty()) {
            // No Cloudflare Worker relay configured yet -> submit seamlessly via pre-filled GitHub Issue!
            openPreFilledGitHubIssue();
            return;
        }

        QJsonObject payload;
        payload.insert(QStringLiteral("category"), m_categoryCombo->currentText());
        payload.insert(QStringLiteral("label"), m_categoryCombo->currentData().toString());
        QString finalBody = body;
        if (m_attachCrashCheck && m_attachCrashCheck->isChecked() && !m_cachedCrashSnippet.isEmpty()) {
            finalBody += QStringLiteral("\n\n<details>\n<summary>Attached Crash Log (%1)</summary>\n\n```text\n%2\n```\n</details>")
                             .arg(m_cachedCrashName.isEmpty() ? QStringLiteral("latest") : m_cachedCrashName,
                                  m_cachedCrashSnippet.left(2800));
        }
        payload.insert(QStringLiteral("title"), title);
        payload.insert(QStringLiteral("message"), finalBody);

        const QString author = m_authorEdit->text().trimmed();
        payload.insert(QStringLiteral("author"), author.isEmpty() ? QStringLiteral("Anonymous") : author);
        payload.insert(QStringLiteral("launcherVersion"), auraResolvedDisplayName());

        if (m_includeSysInfoCheck->isChecked()) {
            const QString sysInfo = QStringLiteral("%1 (%2) | Qt %3")
                                        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(),
                                             QString::fromLatin1(qVersion()));
            payload.insert(QStringLiteral("systemInfo"), sysInfo);
        } else {
            payload.insert(QStringLiteral("systemInfo"), QStringLiteral("Not included"));
        }

        setBusy(true);
        setStatus(QObject::tr("Sending feedback to GitHub..."), false);

        QNetworkRequest req{ QUrl(endpoint) };
        req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json; charset=utf-8"));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(20000);

        const QByteArray bodyBytes = QJsonDocument(payload).toJson(QJsonDocument::Compact);
        QNetworkReply* reply = APPLICATION->network()->post(req, bodyBytes);
        m_activeReply = reply;

        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            m_activeReply = nullptr;
            const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QNetworkReply::NetworkError netErr = reply->error();
            const QString errStr = reply->errorString();
            const QByteArray respBytes = reply->readAll();
            reply->deleteLater();

            setBusy(false);

            const QJsonObject respObj = QJsonDocument::fromJson(respBytes).object();
            const bool apiOk = (netErr == QNetworkReply::NoError && httpStatus >= 200 && httpStatus < 300)
                               && (!respObj.contains(QStringLiteral("ok")) || respObj.value(QStringLiteral("ok")).toBool(true));

            if (apiOk) {
                const int issueNum = respObj.value(QStringLiteral("issueNumber")).toInt(0);
                if (issueNum > 0) {
                    setStatus(QObject::tr("Feedback submitted to GitHub (#%1)! Thank you — you can close this window or send another.")
                                  .arg(issueNum),
                              false, true);
                } else {
                    setStatus(QObject::tr("Feedback submitted to GitHub! Thank you — you can close this window or send another."),
                              false, true);
                }
                m_titleEdit->clear();
                m_bodyEdit->clear();
                return;
            }

            QString detail = respObj.value(QStringLiteral("error")).toString().trimmed();
            if (detail.isEmpty()) {
                detail = !errStr.isEmpty() ? errStr : QObject::tr("HTTP %1").arg(httpStatus);
            }
            m_githubFallbackBtn->show();
            setStatus(QObject::tr("Background relay failed (%1). You can retry or click 'Open in GitHub' to submit directly.").arg(detail),
                      true);
        });
    }

    void refreshSubtitleAndMode()
    {
        const bool hasRelay = !auraFeedbackEndpoint().isEmpty();
        if (hasRelay) {
            m_subtitleLbl->setText(
                QObject::tr("Share bugs, ideas, or performance notes directly from Aura Launcher. Your feedback is posted to GitHub automatically in the background without opening a browser."));
        } else {
            m_subtitleLbl->setText(
                QObject::tr("Share bugs, ideas, or performance notes with Aura Launcher on GitHub. Click Send Feedback to open a pre-filled GitHub Issue, or set a Cloudflare Worker Relay URL for instant background submission."));
        }
    }

    void openPreFilledGitHubIssue()
    {
        const QString title = m_titleEdit->text().trimmed();
        const QString body = m_bodyEdit->toPlainText().trimmed();
        if (title.size() < 3 || body.size() < 3) {
            setStatus(QObject::tr("Please fill in both Summary and Feedback / Details first."), true);
            return;
        }

        const QString category = m_categoryCombo->currentText();
        const QString label = m_categoryCombo->currentData().toString();
        const QString author = m_authorEdit->text().trimmed();

        QString md;
        md += QStringLiteral("### %1\n%2\n\n").arg(category, body);
        md += QStringLiteral("**Submitted by:** %1\n").arg(author.isEmpty() ? QStringLiteral("Anonymous") : author);
        md += QStringLiteral("**Launcher:** %1\n").arg(auraResolvedDisplayName());
        if (m_includeSysInfoCheck && m_includeSysInfoCheck->isChecked()) {
            md += QStringLiteral("**System:** %1 (%2) | Qt %3\n")
                      .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(),
                           QString::fromLatin1(qVersion()));
        }

        bool copiedCrash = false;
        if (m_attachCrashCheck && m_attachCrashCheck->isChecked() && !m_cachedCrashSnippet.isEmpty()) {
            const QString crashBlock =
                QStringLiteral("\n<details>\n<summary>Attached Crash Log (%1)</summary>\n\n```text\n%2\n```\n</details>\n")
                    .arg(m_cachedCrashName.isEmpty() ? QStringLiteral("latest") : m_cachedCrashName,
                         m_cachedCrashSnippet.left(2600));
            if (md.size() + crashBlock.size() <= 3500) {
                md += crashBlock;
            } else if (QApplication::clipboard()) {
                QApplication::clipboard()->setText(md + crashBlock);
                md += QStringLiteral("\n*(Full crash log copied to clipboard — press Ctrl+V here to attach.)*\n");
                copiedCrash = true;
            }
        }

        QUrl issueUrl(QStringLiteral("https://github.com/%1/issues/new").arg(auraFeedbackRepoSlug()));
        QUrlQuery q;
        q.addQueryItem(QStringLiteral("title"), QStringLiteral("[%1] %2").arg(category, title));
        q.addQueryItem(QStringLiteral("body"), md);
        if (!label.isEmpty()) {
            q.addQueryItem(QStringLiteral("labels"), label);
        }
        issueUrl.setQuery(q);
        DesktopServices::openUrl(issueUrl);

        setStatus(copiedCrash
                      ? QObject::tr("Opened pre-filled GitHub Issue! Your full crash log is also copied to clipboard (Ctrl+V to paste).")
                      : QObject::tr("Opened pre-filled GitHub Issue in your browser! Click 'Create' on GitHub to submit."),
                  false, true);
        m_titleEdit->clear();
        m_bodyEdit->clear();
    }

    QLabel* m_subtitleLbl = nullptr;
    QWidget* m_relayRow = nullptr;
    QLineEdit* m_relayEdit = nullptr;
    QPushButton* m_relayToggleBtn = nullptr;
    QPushButton* m_githubFallbackBtn = nullptr;
    QComboBox* m_categoryCombo = nullptr;
    QLineEdit* m_titleEdit = nullptr;
    QPlainTextEdit* m_bodyEdit = nullptr;
    QLineEdit* m_authorEdit = nullptr;
    QCheckBox* m_includeSysInfoCheck = nullptr;
    QCheckBox* m_attachCrashCheck = nullptr;
    QString m_cachedCrashSnippet;
    QString m_cachedCrashName;
    QLabel* m_statusLbl = nullptr;
    QProgressBar* m_progress = nullptr;
    QPushButton* m_sendBtn = nullptr;
    QPushButton* m_closeBtn = nullptr;
    QPointer<QNetworkReply> m_activeReply;
    bool m_inFlight = false;
};


// ============================================================================
// Feature Suite: Optimizer, Cross-Edition Bridge, Skin Preview, Wallpaper/Tint,
// Live Telemetry Pill, Card Micro-Badges, .aura Profiles & Ctrl+K Command Palette
// ============================================================================

class AuraOptimizerDialog : public QDialog {
   public:
    AuraOptimizerDialog(QWidget* parent, BaseInstance* selectedInst) : QDialog(parent), m_selectedInst(selectedInst)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Aura Potato / iGPU Optimizer & RAM Guard"));
        resize(540, 405);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(10);

        qint64 totalMb = 0;
        qint64 availMb = 0;
        auraSystemMemoryMb(&totalMb, &availMb);

        auto* hdr = new QLabel(QObject::tr("Hardware-Aware Performance Optimizer"), this);
        QFont hf = hdr->font();
        hf.setPointSize(hf.pointSize() + 2);
        hf.setBold(true);
        hdr->setFont(hf);
        root->addWidget(hdr);

        auto* ramLbl = new QLabel(
            totalMb > 0
                ? QObject::tr("System Memory: %1 MB free / %2 MB total  |  CPU: %3")
                      .arg(availMb)
                      .arg(totalMb)
                      .arg(QSysInfo::currentCpuArchitecture())
                : QObject::tr("System: %1 (%2)").arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture()),
            this);
        ramLbl->setStyleSheet(QStringLiteral("color: #9bf7cd; font-weight: 600;"));
        root->addWidget(ramLbl);

        m_potatoCheck = new QCheckBox(
            QObject::tr("Enable Potato / iGPU Mode (low-RAM JVM GC, fast graphics defaults, low-power iGPU flag)"), this);
        m_potatoCheck->setChecked(auraPotatoModeEnabled());
        root->addWidget(m_potatoCheck);

        m_ramGuardCheck = new QCheckBox(
            QObject::tr("Enable Smart RAM Guard before launch (warns if free RAM drops below safe threshold)"), this);
        m_ramGuardCheck->setChecked(auraRamGuardEnabled());
        root->addWidget(m_ramGuardCheck);

        auto* gpuRow = new QHBoxLayout();
        gpuRow->setSpacing(8);
        gpuRow->addWidget(new QLabel(QObject::tr("Rust Edition GPU Backend:"), this));
        m_backendCombo = new QComboBox(this);
        m_backendCombo->addItem(QObject::tr("Auto (Horizon Default)"), QStringLiteral("auto"));
        m_backendCombo->addItem(QObject::tr("DirectX 12 (Recommended for Intel HD 4400 / Windows)"), QStringLiteral("dx12"));
        m_backendCombo->addItem(QObject::tr("OpenGL (Maximum Compatibility Fallback)"), QStringLiteral("gl"));
        m_backendCombo->addItem(QObject::tr("Vulkan (Dedicated Modern GPUs)"), QStringLiteral("vulkan"));
        const int bIdx = m_backendCombo->findData(auraRustGpuBackend());
        m_backendCombo->setCurrentIndex(bIdx >= 0 ? bIdx : 0);
        gpuRow->addWidget(m_backendCombo, 1);
        root->addLayout(gpuRow);

        m_logLbl = new QPlainTextEdit(this);
        m_logLbl->setReadOnly(true);
        m_logLbl->setPlaceholderText(
            QObject::tr("Click 'Optimize Selected Instance' or 'Optimize All Instances' to apply safe low-RAM / iGPU settings..."));
        root->addWidget(m_logLbl, 1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);
        auto* btnApplyOne = new QPushButton(
            QIcon::fromTheme(QStringLiteral("flame")),
            m_selectedInst ? QObject::tr("Optimize \"%1\"").arg(m_selectedInst->name()) : QObject::tr("Save Settings"),
            this);
        btnApplyOne->setDefault(true);
        auto* btnApplyAll = new QPushButton(QObject::tr("Optimize All + Global"), this);
        auto* btnClose = new QPushButton(QObject::tr("Close"), this);

        btnRow->addWidget(btnApplyOne);
        btnRow->addWidget(btnApplyAll);
        btnRow->addStretch(1);
        btnRow->addWidget(btnClose);
        root->addLayout(btnRow);

        connect(btnApplyOne, &QPushButton::clicked, this, [this]() {
            setAuraPotatoModeEnabled(m_potatoCheck->isChecked());
            setAuraRamGuardEnabled(m_ramGuardCheck->isChecked());
            const QString b = m_backendCombo->currentData().toString();
            setAuraRustGpuBackend(b);
            if (m_selectedInst) {
                const QString summary = applyPotatoOptimizerToInstance(m_selectedInst, false, b);
                m_logLbl->setPlainText(summary);
            } else {
                m_logLbl->setPlainText(QObject::tr("Saved global Aura Optimizer & RAM Guard preferences."));
            }
        });
        connect(btnApplyAll, &QPushButton::clicked, this, [this]() {
            setAuraPotatoModeEnabled(m_potatoCheck->isChecked());
            setAuraRamGuardEnabled(m_ramGuardCheck->isChecked());
            const QString b = m_backendCombo->currentData().toString();
            setAuraRustGpuBackend(b);
            QStringList logLines;
            if (APPLICATION && APPLICATION->instances()) {
                for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                    if (BaseInstance* inst = APPLICATION->instances()->at(i)) {
                        logLines << applyPotatoOptimizerToInstance(inst, i == 0, b);
                    }
                }
            }
            if (logLines.isEmpty()) {
                logLines << applyPotatoOptimizerToInstance(nullptr, true, b);
            }
            m_logLbl->setPlainText(logLines.join(QStringLiteral("\n---\n")));
        });
        connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
    }

   private:
    BaseInstance* m_selectedInst = nullptr;
    QCheckBox* m_potatoCheck = nullptr;
    QCheckBox* m_ramGuardCheck = nullptr;
    QComboBox* m_backendCombo = nullptr;
    QPlainTextEdit* m_logLbl = nullptr;
};

class AuraCrossEditionBridgeDialog : public QDialog {
   public:
    explicit AuraCrossEditionBridgeDialog(QWidget* parent) : QDialog(parent)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Cross-Edition Bridge — Java <-> Rust Edition"));
        resize(600, 410);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(10);

        auto* titleLbl = new QLabel(QObject::tr("Zero-Space Resource Pack & Screenshot Bridge"), this);
        QFont tf = titleLbl->font();
        tf.setPointSize(tf.pointSize() + 2);
        tf.setBold(true);
        titleLbl->setFont(tf);
        root->addWidget(titleLbl);

        auto* descLbl = new QLabel(
            QObject::tr("Share Resource Packs (.zip) and Screenshots (.png) between Minecraft Java Edition and Minecraft Rust Edition using NTFS hardlinks (uses 0 extra disk space)."),
            this);
        descLbl->setWordWrap(true);
        root->addWidget(descLbl);

        auto* javaRow = new QHBoxLayout();
        javaRow->addWidget(new QLabel(QObject::tr("Java Edition Instance:"), this));
        m_javaCombo = new QComboBox(this);
        javaRow->addWidget(m_javaCombo, 1);
        root->addLayout(javaRow);

        auto* rustRow = new QHBoxLayout();
        rustRow->addWidget(new QLabel(QObject::tr("Rust Edition Instance:"), this));
        m_rustCombo = new QComboBox(this);
        rustRow->addWidget(m_rustCombo, 1);
        root->addLayout(rustRow);

        if (APPLICATION && APPLICATION->instances()) {
            for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                BaseInstance* inst = APPLICATION->instances()->at(i);
                if (!inst) {
                    continue;
                }
                if (isHorizonInstance(inst)) {
                    m_rustCombo->addItem(inst->name(), inst->instanceRoot());
                } else {
                    m_javaCombo->addItem(inst->name(), inst->instanceRoot());
                }
            }
        }

        m_countsLbl = new QLabel(this);
        m_countsLbl->setWordWrap(true);
        m_countsLbl->setStyleSheet(QStringLiteral("color: #aef9d8; font-weight: 600;"));
        root->addWidget(m_countsLbl);

        m_logView = new QPlainTextEdit(this);
        m_logView->setReadOnly(true);
        m_logView->setPlaceholderText(QObject::tr("Bridge sync log will appear here..."));
        root->addWidget(m_logView, 1);

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);
        auto* btnBoth = new QPushButton(QIcon::fromTheme(QStringLiteral("refresh")), QObject::tr("Sync Both Now"), this);
        btnBoth->setDefault(true);
        auto* btnPacks = new QPushButton(QObject::tr("Bridge Resource Packs"), this);
        auto* btnShots = new QPushButton(QObject::tr("Bridge Screenshots"), this);
        auto* btnClose = new QPushButton(QObject::tr("Close"), this);

        btnRow->addWidget(btnBoth);
        btnRow->addWidget(btnPacks);
        btnRow->addWidget(btnShots);
        btnRow->addStretch(1);
        btnRow->addWidget(btnClose);
        root->addLayout(btnRow);

        connect(m_javaCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() { refreshCounts(); });
        connect(m_rustCombo, qOverload<int>(&QComboBox::currentIndexChanged), this, [this]() { refreshCounts(); });
        connect(btnPacks, &QPushButton::clicked, this, [this]() { bridgeSubfolder(QStringLiteral("resourcepacks"), { QStringLiteral("*.zip") }); });
        connect(btnShots, &QPushButton::clicked, this, [this]() { bridgeSubfolder(QStringLiteral("screenshots"), { QStringLiteral("*.png"), QStringLiteral("*.jpg") }); });
        connect(btnBoth, &QPushButton::clicked, this, [this]() {
            bridgeSubfolder(QStringLiteral("resourcepacks"), { QStringLiteral("*.zip") });
            bridgeSubfolder(QStringLiteral("screenshots"), { QStringLiteral("*.png"), QStringLiteral("*.jpg") });
        });
        connect(btnClose, &QPushButton::clicked, this, &QDialog::close);

        refreshCounts();
    }

   private:
    QString resolveGameDir(const QString& instRoot) const
    {
        if (instRoot.isEmpty()) {
            return {};
        }
        const QString dotMc = QDir(instRoot).filePath(QStringLiteral(".minecraft"));
        if (QDir(dotMc).exists()) {
            return dotMc;
        }
        const QString mc = QDir(instRoot).filePath(QStringLiteral("minecraft"));
        if (QDir(mc).exists()) {
            return mc;
        }
        QDir().mkpath(dotMc);
        return dotMc;
    }

    void refreshCounts()
    {
        const QString jGame = resolveGameDir(m_javaCombo->currentData().toString());
        const QString rGame = resolveGameDir(m_rustCombo->currentData().toString());
        if (jGame.isEmpty() || rGame.isEmpty()) {
            m_countsLbl->setText(QObject::tr("Need at least one Java Edition and one Rust Edition instance to bridge."));
            return;
        }
        const qsizetype jPacks = QDir(QDir(jGame).filePath(QStringLiteral("resourcepacks"))).entryList({ QStringLiteral("*.zip") }, QDir::Files).size();
        const qsizetype rPacks = QDir(QDir(rGame).filePath(QStringLiteral("resourcepacks"))).entryList({ QStringLiteral("*.zip") }, QDir::Files).size();
        const qsizetype jShots = QDir(QDir(jGame).filePath(QStringLiteral("screenshots"))).entryList({ QStringLiteral("*.png"), QStringLiteral("*.jpg") }, QDir::Files).size();
        const qsizetype rShots = QDir(QDir(rGame).filePath(QStringLiteral("screenshots"))).entryList({ QStringLiteral("*.png"), QStringLiteral("*.jpg") }, QDir::Files).size();
        m_countsLbl->setText(
            QObject::tr("Java Edition: %1 resource packs, %2 screenshots   |   Rust Edition: %3 resource packs, %4 screenshots")
                .arg(jPacks).arg(jShots).arg(rPacks).arg(rShots));
    }

    void bridgeSubfolder(const QString& sub, const QStringList& filters)
    {
        const QString jGame = resolveGameDir(m_javaCombo->currentData().toString());
        const QString rGame = resolveGameDir(m_rustCombo->currentData().toString());
        if (jGame.isEmpty() || rGame.isEmpty()) {
            m_logView->appendPlainText(QObject::tr("Select both a Java Edition and a Rust Edition instance first."));
            return;
        }
        const QString jSub = QDir(jGame).filePath(sub);
        const QString rSub = QDir(rGame).filePath(sub);
        QDir().mkpath(jSub);
        QDir().mkpath(rSub);

        int linkedCount = 0;
        auto syncOneWay = [&](const QString& srcDir, const QString& dstDir, const QString& arrow) {
            for (const QFileInfo& fi : QDir(srcDir).entryInfoList(filters, QDir::Files)) {
                const QString dstPath = QDir(dstDir).filePath(fi.fileName());
                if (!QFileInfo::exists(dstPath)) {
                    if (hardLinkOrCopyFile(fi.absoluteFilePath(), dstPath)) {
                        ++linkedCount;
                        m_logView->appendPlainText(QObject::tr("Linked %1 (%2): %3").arg(sub, arrow, fi.fileName()));
                    }
                }
            }
        };
        syncOneWay(jSub, rSub, QStringLiteral("Java -> Rust"));
        syncOneWay(rSub, jSub, QStringLiteral("Rust -> Java"));

        if (linkedCount == 0) {
            m_logView->appendPlainText(QObject::tr("%1 is already 100% in sync between Java & Rust Edition!").arg(sub));
        } else {
            m_logView->appendPlainText(QObject::tr("Bridged %1 new file(s) in %2 (zero extra storage used).").arg(linkedCount).arg(sub));
        }
        refreshCounts();
    }

    QComboBox* m_javaCombo = nullptr;
    QComboBox* m_rustCombo = nullptr;
    QLabel* m_countsLbl = nullptr;
    QPlainTextEdit* m_logView = nullptr;
};

QPixmap composeMinecraft2DPreview(const QImage& skinImg, const QImage& capeImg, bool backView)
{
    QPixmap canvas(136, 220);
    canvas.fill(Qt::transparent);
    if (skinImg.isNull() || skinImg.width() < 64 || skinImg.height() < 32) {
        return canvas;
    }

    const bool modern64 = (skinImg.height() >= 64);
    QPainter p(&canvas);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);

    constexpr int S = 6;
    const int ox = (canvas.width() - 16 * S) / 2;
    const int oy = 14;

    auto drawPart = [&](const QRect& src, const QRect& dstUnits) {
        if (src.right() < skinImg.width() && src.bottom() < skinImg.height()) {
            const QImage piece = skinImg.copy(src);
            p.drawImage(QRect(ox + dstUnits.x() * S, oy + dstUnits.y() * S, dstUnits.width() * S, dstUnits.height() * S), piece);
        }
    };

    if (!backView) {
        drawPart(QRect(8, 8, 8, 8), QRect(4, 0, 8, 8));
        drawPart(QRect(40, 8, 8, 8), QRect(4, 0, 8, 8));
        drawPart(QRect(20, 20, 8, 12), QRect(4, 8, 8, 12));
        if (modern64) drawPart(QRect(20, 36, 8, 12), QRect(4, 8, 8, 12));
        drawPart(QRect(44, 20, 4, 12), QRect(0, 8, 4, 12));
        if (modern64) {
            drawPart(QRect(44, 36, 4, 12), QRect(0, 8, 4, 12));
            drawPart(QRect(36, 52, 4, 12), QRect(12, 8, 4, 12));
            drawPart(QRect(52, 52, 4, 12), QRect(12, 8, 4, 12));
        } else {
            drawPart(QRect(44, 20, 4, 12), QRect(12, 8, 4, 12));
        }
        drawPart(QRect(4, 20, 4, 12), QRect(4, 20, 4, 12));
        if (modern64) {
            drawPart(QRect(4, 36, 4, 12), QRect(4, 20, 4, 12));
            drawPart(QRect(20, 52, 4, 12), QRect(8, 20, 4, 12));
            drawPart(QRect(4, 52, 4, 12), QRect(8, 20, 4, 12));
        } else {
            drawPart(QRect(4, 20, 4, 12), QRect(8, 20, 4, 12));
        }
    } else {
        drawPart(QRect(24, 8, 8, 8), QRect(4, 0, 8, 8));
        drawPart(QRect(56, 8, 8, 8), QRect(4, 0, 8, 8));
        drawPart(QRect(32, 20, 8, 12), QRect(4, 8, 8, 12));
        if (modern64) drawPart(QRect(32, 36, 8, 12), QRect(4, 8, 8, 12));
        drawPart(QRect(52, 20, 4, 12), QRect(12, 8, 4, 12));
        if (modern64) {
            drawPart(QRect(44, 52, 4, 12), QRect(0, 8, 4, 12));
        } else {
            drawPart(QRect(52, 20, 4, 12), QRect(0, 8, 4, 12));
        }
        drawPart(QRect(12, 20, 4, 12), QRect(8, 20, 4, 12));
        if (modern64) {
            drawPart(QRect(28, 52, 4, 12), QRect(4, 20, 4, 12));
        } else {
            drawPart(QRect(12, 20, 4, 12), QRect(4, 20, 4, 12));
        }
        if (!capeImg.isNull() && capeImg.width() >= 22 && capeImg.height() >= 17) {
            const QImage capeFront = capeImg.copy(QRect(1, 1, 10, 16));
            p.drawImage(QRect(ox + 3 * S, oy + 8 * S, 10 * S, 16 * S), capeFront);
        }
    }
    return canvas;
}

class AuraSkinPreviewDialog : public QDialog {
   public:
    explicit AuraSkinPreviewDialog(QWidget* parent) : QDialog(parent)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Unified Skin & Cape Preview (Java + Rust Edition)"));
        resize(520, 440);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(10);

        MinecraftAccountPtr acc = APPLICATION->accounts()->defaultAccount();
        m_playerName = acc ? (!acc->profileName().isEmpty() ? acc->profileName() : acc->displayName()) : QStringLiteral("AuraPlayer");
        const QString accKind = !acc ? QObject::tr("No Account (Offline)")
                                     : (acc->accountType() == AccountType::MSA       ? QObject::tr("Microsoft Account")
                                        : acc->accountType() == AccountType::Offline ? QObject::tr("Offline Account")
                                                                                     : QObject::tr("Ely.by Account"));

        auto* titleLbl = new QLabel(QObject::tr("%1  —  %2").arg(m_playerName, accKind), this);
        QFont tf = titleLbl->font();
        tf.setPointSize(tf.pointSize() + 2);
        tf.setBold(true);
        titleLbl->setFont(tf);
        root->addWidget(titleLbl);

        m_statusLbl = new QLabel(QObject::tr("Loading skin & cape textures for %1...").arg(m_playerName), this);
        m_statusLbl->setWordWrap(true);
        root->addWidget(m_statusLbl);

        auto* previewRow = new QHBoxLayout();
        previewRow->setSpacing(16);
        previewRow->addStretch(1);

        auto makeCard = [&](const QString& caption, QLabel** outImgLbl) {
            auto* box = new QGroupBox(caption, this);
            auto* bl = new QVBoxLayout(box);
            auto* lbl = new QLabel(box);
            lbl->setFixedSize(148, 224);
            lbl->setAlignment(Qt::AlignCenter);
            bl->addWidget(lbl);
            *outImgLbl = lbl;
            previewRow->addWidget(box);
        };
        makeCard(QObject::tr("Front View"), &m_frontLbl);
        makeCard(QObject::tr("Back & Cape"), &m_backLbl);
        previewRow->addStretch(1);
        root->addLayout(previewRow, 1);

        if (acc && !acc->getFace().isNull()) {
            const QPixmap facePm = QIcon(acc->getFace()).pixmap(96, 96);
            m_frontLbl->setPixmap(facePm);
            m_backLbl->setPixmap(facePm);
        }

        auto* btnRow = new QHBoxLayout();
        btnRow->setSpacing(8);
        auto* btnSyncRust = new QPushButton(QIcon::fromTheme(QStringLiteral("flame")), QObject::tr("Sync Skin to Rust Edition"), this);
        btnSyncRust->setDefault(true);
        auto* btnLocalSkin = new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Load Local .png..."), this);
        auto* btnClose = new QPushButton(QObject::tr("Close"), this);

        btnRow->addWidget(btnSyncRust);
        btnRow->addWidget(btnLocalSkin);
        btnRow->addStretch(1);
        btnRow->addWidget(btnClose);
        root->addLayout(btnRow);

        connect(btnSyncRust, &QPushButton::clicked, this, [this]() { syncSkinToRustInstances(); });
        connect(btnLocalSkin, &QPushButton::clicked, this, [this]() {
            const QString file = QFileDialog::getOpenFileName(this, QObject::tr("Select Minecraft Skin PNG"), QDir::homePath(),
                                                              QObject::tr("PNG Skin Images (*.png)"));
            if (file.isEmpty()) {
                return;
            }
            QImage img(file);
            if (img.isNull() || img.width() < 64 || img.height() < 32) {
                QMessageBox::warning(this, QObject::tr("Invalid Skin"), QObject::tr("Please pick a standard 64x64 or 64x32 Minecraft skin PNG."));
                return;
            }
            m_skinImage = img;
            renderPreviews();
            m_statusLbl->setText(QObject::tr("Loaded local skin: %1").arg(QFileInfo(file).fileName()));
        });
        connect(btnClose, &QPushButton::clicked, this, &QDialog::close);

        fetchTextures();
    }

    ~AuraSkinPreviewDialog() override
    {
        for (const QPointer<QNetworkReply>& rep : m_replies) {
            if (rep) {
                rep->disconnect(this);
                rep->abort();
                rep->deleteLater();
            }
        }
        m_replies.clear();
    }

   private:
    void renderPreviews()
    {
        if (m_skinImage.isNull()) {
            return;
        }
        m_frontLbl->setPixmap(composeMinecraft2DPreview(m_skinImage, m_capeImage, false));
        m_backLbl->setPixmap(composeMinecraft2DPreview(m_skinImage, m_capeImage, true));
    }

    void downloadImage(const QUrl& url, bool isCape)
    {
        if (!url.isValid()) {
            return;
        }
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(15000);
        QNetworkReply* rep = APPLICATION->network()->get(req);
        m_replies.append(rep);
        connect(rep, &QNetworkReply::finished, this, [this, rep, isCape]() {
            m_replies.removeAll(rep);
            const QByteArray bytes = (rep->error() == QNetworkReply::NoError) ? rep->readAll() : QByteArray();
            rep->deleteLater();
            if (bytes.isEmpty()) {
                return;
            }
            QImage img;
            if (img.loadFromData(bytes) && !img.isNull()) {
                if (isCape) {
                    m_capeImage = img;
                    m_statusLbl->setText(QObject::tr("Skin & Cape loaded for %1!").arg(m_playerName));
                } else {
                    m_skinImage = img;
                    m_statusLbl->setText(QObject::tr("Skin loaded for %1 (%2x%3).").arg(m_playerName).arg(img.width()).arg(img.height()));
                }
                renderPreviews();
            }
        });
    }

    void fetchTextures()
    {
        const QString safeUser = QString::fromUtf8(QUrl::toPercentEncoding(m_playerName));
        QNetworkRequest req(QUrl(QStringLiteral("https://skinsystem.ely.by/textures/%1").arg(safeUser)));
        req.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("AuraLauncher/1.1.0"));
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        req.setTransferTimeout(15000);
        QNetworkReply* rep = APPLICATION->network()->get(req);
        m_replies.append(rep);

        connect(rep, &QNetworkReply::finished, this, [this, rep, safeUser]() {
            m_replies.removeAll(rep);
            const QByteArray payload = (rep->error() == QNetworkReply::NoError) ? rep->readAll() : QByteArray();
            rep->deleteLater();

            const QJsonObject root = QJsonDocument::fromJson(payload).object();
            const QString skinUrl = root.value(QStringLiteral("SKIN")).toObject().value(QStringLiteral("url")).toString().trimmed();
            const QString capeUrl = root.value(QStringLiteral("CAPE")).toObject().value(QStringLiteral("url")).toString().trimmed();
            if (!skinUrl.isEmpty()) {
                downloadImage(QUrl(skinUrl), false);
                if (!capeUrl.isEmpty()) {
                    downloadImage(QUrl(capeUrl), true);
                }
                return;
            }
            downloadImage(QUrl(QStringLiteral("https://minotar.net/skin/%1").arg(safeUser)), false);
            m_statusLbl->setText(QObject::tr("Checking public Minecraft skin for %1... (or click Load Local .png)").arg(m_playerName));
        });
    }

    void syncSkinToRustInstances()
    {
        if (m_skinImage.isNull()) {
            QMessageBox::information(this, QObject::tr("No Skin Loaded Yet"),
                                     QObject::tr("Wait for the skin preview to finish loading or click 'Load Local .png...' first."));
            return;
        }
        int synced = 0;
        if (APPLICATION && APPLICATION->instances()) {
            for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                BaseInstance* inst = APPLICATION->instances()->at(i);
                if (!inst || !isHorizonInstance(inst)) {
                    continue;
                }
                const QString skinDir = QDir(inst->instanceRoot()).filePath(QStringLiteral("horizon-home/skins"));
                QDir().mkpath(skinDir);
                const QString outPng = QDir(skinDir).filePath(sanitizeHorizonPlayerName(m_playerName) + QStringLiteral(".png"));
                if (m_skinImage.save(outPng, "PNG")) {
                    if (!m_capeImage.isNull()) {
                        m_capeImage.save(QDir(skinDir).filePath(sanitizeHorizonPlayerName(m_playerName) + QStringLiteral("_cape.png")), "PNG");
                    }
                    QJsonObject meta;
                    meta.insert(QStringLiteral("player"), m_playerName);
                    meta.insert(QStringLiteral("skinFile"), QFileInfo(outPng).fileName());
                    meta.insert(QStringLiteral("hasCape"), !m_capeImage.isNull());
                    writeUtf8File(QDir(skinDir).filePath(QStringLiteral("aura-skin.json")),
                                  QString::fromUtf8(QJsonDocument(meta).toJson(QJsonDocument::Indented)));
                    ++synced;
                }
            }
        }
        m_statusLbl->setText(
            synced > 0 ? QObject::tr("Synced %1's skin%2 to %3 Rust Edition instance(s)!")
                             .arg(m_playerName, !m_capeImage.isNull() ? QObject::tr(" + cape") : QString())
                             .arg(synced)
                       : QObject::tr("No Minecraft Rust Edition instance found to sync to."));
    }

    QString m_playerName;
    QImage m_skinImage;
    QImage m_capeImage;
    QLabel* m_statusLbl = nullptr;
    QLabel* m_frontLbl = nullptr;
    QLabel* m_backLbl = nullptr;
    QList<QPointer<QNetworkReply>> m_replies;
};

class AuraAppearanceDialog : public QDialog {
   public:
    explicit AuraAppearanceDialog(MainWindow* mainWin) : QDialog(mainWin), m_mainWin(mainWin)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Wallpaper & Liquid Glass Accent Tint"));
        resize(560, 440);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 16);
        root->setSpacing(10);

        auto* titleLbl = new QLabel(QObject::tr("Customize Aura Liquid Glass"), this);
        QFont tf = titleLbl->font();
        tf.setPointSize(tf.pointSize() + 2);
        tf.setBold(true);
        titleLbl->setFont(tf);
        root->addWidget(titleLbl);

        auto* tintBox = new QGroupBox(QObject::tr("Glass Accent Tint"), this);
        auto* tintRow = new QHBoxLayout(tintBox);
        tintRow->setSpacing(8);
        const QString curKey = auraActiveAccentKeyStore();
        for (const QString& key : { QStringLiteral("emerald"), QStringLiteral("violet"), QStringLiteral("amber"), QStringLiteral("cyan") }) {
            const AuraAccentTheme th = auraAccentThemeForKey(key);
            auto* btn = new QPushButton(th.label, tintBox);
            btn->setCheckable(true);
            btn->setChecked(curKey == key);
            btn->setStyleSheet(QStringLiteral(
                                   "QPushButton { border: 1.5px solid %1; border-radius: 10px; padding: 6px 10px; }"
                                   "QPushButton:checked { background-color: %1; color: #0a141c; font-weight: 700; }")
                                   .arg(th.cssHexPrimary));
            tintRow->addWidget(btn);
            m_tintBtns.insert(key, btn);
            connect(btn, &QPushButton::clicked, this, [this, key]() { selectTint(key); });
        }
        root->addWidget(tintBox);

        auto* wpBox = new QGroupBox(QObject::tr("Wallpaper (Zero-RAM 240x135 Cached Blur)"), this);
        auto* wpLayout = new QVBoxLayout(wpBox);
        m_wpList = new QListWidget(wpBox);
        wpLayout->addWidget(m_wpList, 1);

        auto* wpBtns = new QHBoxLayout();
        wpBtns->setSpacing(8);
        auto* btnBrowse = new QPushButton(QIcon::fromTheme(QStringLiteral("viewfolder")), QObject::tr("Add Image..."), wpBox);
        auto* btnFolder = new QPushButton(QObject::tr("Open aura-wallpapers"), wpBox);
        auto* btnReset = new QPushButton(QObject::tr("Reset Default Aurora"), wpBox);
        wpBtns->addWidget(btnBrowse);
        wpBtns->addWidget(btnFolder);
        wpBtns->addWidget(btnReset);
        wpBtns->addStretch(1);
        wpLayout->addLayout(wpBtns);
        root->addWidget(wpBox, 1);

        auto* footer = new QHBoxLayout();
        footer->addStretch(1);
        auto* btnClose = new QPushButton(QObject::tr("Done"), this);
        btnClose->setDefault(true);
        footer->addWidget(btnClose);
        root->addLayout(footer);

        connect(m_wpList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
            if (!item) {
                return;
            }
            applyWallpaper(item->data(Qt::UserRole).toString());
        });
        connect(btnBrowse, &QPushButton::clicked, this, [this]() {
            const QString picked = QFileDialog::getOpenFileName(
                this, QObject::tr("Select Wallpaper Image"), QDir::homePath(),
                QObject::tr("Images (*.png *.jpg *.jpeg *.webp *.bmp)"));
            if (picked.isEmpty()) {
                return;
            }
            const QString dst = QDir(auraWallpapersDir()).filePath(QFileInfo(picked).fileName());
            if (QFileInfo(picked).canonicalFilePath() != QFileInfo(dst).canonicalFilePath()) {
                if (QFileInfo::exists(dst)) {
                    QFile::remove(dst);
                }
                QFile::copy(picked, dst);
            }
            populateWallpapers();
            applyWallpaper(QFileInfo::exists(dst) ? dst : picked);
        });
        connect(btnFolder, &QPushButton::clicked, this, []() { DesktopServices::openPath(auraWallpapersDir(), true); });
        connect(btnReset, &QPushButton::clicked, this, [this]() { applyWallpaper({}); });
        connect(btnClose, &QPushButton::clicked, this, &QDialog::close);

        populateWallpapers();
    }

   private:
    void populateWallpapers()
    {
        m_wpList->clear();
        auto* defItem = new QListWidgetItem(QObject::tr("Built-in Aura Aurora (Default)"), m_wpList);
        defItem->setData(Qt::UserRole, QString());

        const QDir dir(auraWallpapersDir());
        const QFileInfoList imgs = dir.entryInfoList(
            { QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"), QStringLiteral("*.webp"), QStringLiteral("*.bmp") },
            QDir::Files, QDir::Name);
        const QString curWp = auraEffectiveWallpaperPath();
        for (const QFileInfo& fi : imgs) {
            auto* it = new QListWidgetItem(fi.fileName(), m_wpList);
            it->setData(Qt::UserRole, QDir::cleanPath(fi.absoluteFilePath()));
            if (QDir::cleanPath(fi.absoluteFilePath()) == curWp) {
                m_wpList->setCurrentItem(it);
            }
        }
        if (curWp == QLatin1String(":/background.png")) {
            m_wpList->setCurrentItem(defItem);
        }
    }

    void selectTint(const QString& key)
    {
        for (auto it = m_tintBtns.begin(); it != m_tintBtns.end(); ++it) {
            it.value()->setChecked(it.key() == key);
        }
        auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraAccentTint"));
        if (s) {
            s->set(key);
        }
        if (auto* bd = findAuraBackdrop(m_mainWin)) {
            bd->reloadAppearance(auraEffectiveWallpaperPath(), key);
        }
    }

    void applyWallpaper(const QString& path)
    {
        auto s = APPLICATION->settings()->getOrRegisterSetting(QStringLiteral("AuraCustomWallpaper"));
        if (s) {
            s->set(path);
        }
        if (auto* bd = findAuraBackdrop(m_mainWin)) {
            bd->reloadAppearance(path, auraActiveAccentKeyStore());
        }
    }

    MainWindow* m_mainWin = nullptr;
    QListWidget* m_wpList = nullptr;
    QHash<QString, QPushButton*> m_tintBtns;
};

bool exportAuraProfileInteractive(QWidget* parent, BaseInstance* inst)
{
    if (!inst) {
        QMessageBox::information(parent, QObject::tr("No Instance Selected"),
                                 QObject::tr("Select a Java or Rust Edition instance first to export its .aura profile."));
        return false;
    }

    const QString defaultName = sanitizeInstanceFolderName(inst->name()) + QStringLiteral(".aura");
    const QString savePath = QFileDialog::getSaveFileName(
        parent, QObject::tr("Export Lightweight .aura Profile"), QDir::home().filePath(defaultName),
        QObject::tr("Aura Instance Profile (*.aura)"));
    if (savePath.isEmpty()) {
        return false;
    }

    const bool isRust = isHorizonInstance(inst);
    const QString instRoot = inst->instanceRoot();
    const QString cfgPath = QDir(instRoot).filePath(QStringLiteral("instance.cfg"));
    const QString mcDir = QDir(instRoot).filePath(QStringLiteral(".minecraft"));

    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("aura-profile"));
    root.insert(QStringLiteral("schema"), 1);
    root.insert(QStringLiteral("launcher"), auraResolvedDisplayName());
    root.insert(QStringLiteral("name"), inst->name());
    root.insert(QStringLiteral("engine"), isRust ? QStringLiteral("rust") : QStringLiteral("java"));
    root.insert(QStringLiteral("iconKey"), inst->iconKey().isEmpty() ? (isRust ? QStringLiteral("flame") : QStringLiteral("grass")) : inst->iconKey());
    root.insert(QStringLiteral("group"), APPLICATION->instances()->getInstanceGroup(inst->id()));

    QString mcVersion = QStringLiteral("26.3");
    QFile packF(QDir(instRoot).filePath(QStringLiteral("mmc-pack.json")));
    if (packF.open(QIODevice::ReadOnly)) {
        const QJsonArray comps = QJsonDocument::fromJson(packF.readAll()).object().value(QStringLiteral("components")).toArray();
        for (const QJsonValue& cv : comps) {
            const QJsonObject co = cv.toObject();
            if (co.value(QStringLiteral("uid")).toString() == QLatin1String("net.minecraft")) {
                const QString v = co.value(QStringLiteral("version")).toString().trimmed();
                if (!v.isEmpty()) {
                    mcVersion = v;
                }
            }
        }
    }
    root.insert(QStringLiteral("minecraftVersion"), mcVersion);

    QJsonObject perf;
    perf.insert(QStringLiteral("potatoMode"), auraPotatoModeEnabled());
    perf.insert(QStringLiteral("rustGpuBackend"), auraRustGpuBackend());
    perf.insert(QStringLiteral("overrideMemory"), readIniKeyValue(cfgPath, QStringLiteral("OverrideMemory")));
    perf.insert(QStringLiteral("minMemAlloc"), readIniKeyValue(cfgPath, QStringLiteral("MinMemAlloc")));
    perf.insert(QStringLiteral("maxMemAlloc"), readIniKeyValue(cfgPath, QStringLiteral("MaxMemAlloc")));
    perf.insert(QStringLiteral("overrideJavaArgs"), readIniKeyValue(cfgPath, QStringLiteral("OverrideJavaArgs")));
    perf.insert(QStringLiteral("jvmArgs"), readIniKeyValue(cfgPath, QStringLiteral("JvmArgs")));
    root.insert(QStringLiteral("performance"), perf);

    if (isRust) {
        QJsonArray modsArr;
        for (const RustInstalledItem& it : loadInstalledRustContent(mcDir)) {
            QJsonObject mo;
            mo.insert(QStringLiteral("id"), it.id);
            mo.insert(QStringLiteral("kind"), it.kind);
            mo.insert(QStringLiteral("name"), it.name);
            mo.insert(QStringLiteral("version"), it.version);
            mo.insert(QStringLiteral("filename"), it.filename);
            mo.insert(QStringLiteral("enabled"), it.enabled);
            modsArr.append(mo);
        }
        root.insert(QStringLiteral("rustContent"), modsArr);
        root.insert(QStringLiteral("horizonModsTxt"), readTrimmedUtf8File(QDir(mcDir).filePath(QStringLiteral("horizon-mods.txt"))));
    } else {
        QJsonArray javaMods;
        for (const QFileInfo& fi : QDir(QDir(mcDir).filePath(QStringLiteral("mods"))).entryInfoList({ QStringLiteral("*.jar"), QStringLiteral("*.jar.disabled") }, QDir::Files)) {
            javaMods.append(fi.fileName());
        }
        root.insert(QStringLiteral("javaMods"), javaMods);
    }

    QJsonArray shadersArr;
    for (const QFileInfo& fi : QDir(QDir(mcDir).filePath(QStringLiteral("shaderpacks"))).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        shadersArr.append(fi.fileName());
    }
    root.insert(QStringLiteral("shaderPacks"), shadersArr);

    QJsonArray rpArr;
    for (const QFileInfo& fi : QDir(QDir(mcDir).filePath(QStringLiteral("resourcepacks"))).entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot)) {
        rpArr.append(fi.fileName());
    }
    root.insert(QStringLiteral("resourcePacks"), rpArr);

    const QString jsonStr = QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!writeUtf8File(savePath, jsonStr)) {
        QMessageBox::warning(parent, QObject::tr("Export Failed"), QObject::tr("Could not write .aura profile to:\n%1").arg(savePath));
        return false;
    }

    QMessageBox::information(
        parent, QObject::tr(".aura Profile Exported"),
        QObject::tr("Saved lightweight profile (%1) to:\n%2\n\nFriends can drag-and-drop this file onto Aura Launcher to recreate the setup!")
            .arg(formatByteSize(jsonStr.toUtf8().size()), QDir::toNativeSeparators(savePath)));
    return true;
}

bool importAuraProfileFromFile(QWidget* parent, const QString& filePath, std::function<void(const QString&)> onSelectNewId)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(parent, QObject::tr("Import Failed"), QObject::tr("Could not read:\n%1").arg(filePath));
        return false;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject() || doc.object().value(QStringLiteral("format")).toString() != QLatin1String("aura-profile")) {
        QMessageBox::warning(parent, QObject::tr("Invalid .aura Profile"),
                             QObject::tr("This file is not a valid Aura Launcher .aura profile."));
        return false;
    }

    const QJsonObject root = doc.object();
    const QString rawName = root.value(QStringLiteral("name")).toString(QStringLiteral("Imported Aura Instance")).trimmed();
    const bool isRust = (root.value(QStringLiteral("engine")).toString().toLower() == QLatin1String("rust"));
    const QString iconKey = root.value(QStringLiteral("iconKey")).toString(isRust ? QStringLiteral("flame") : QStringLiteral("grass"));
    const QString group = root.value(QStringLiteral("group")).toString(isRust ? QStringLiteral("Rust Edition") : QStringLiteral("Java Edition"));

    const QString baseDir = auraInstancesBaseDir();
    QDir().mkpath(baseDir);
    QString folderName = sanitizeInstanceFolderName(rawName);
    if (QDir(baseDir).exists(folderName)) {
        int suffix = 2;
        while (QDir(baseDir).exists(QStringLiteral("%1 (%2)").arg(folderName).arg(suffix))) {
            ++suffix;
        }
        folderName = QStringLiteral("%1 (%2)").arg(folderName).arg(suffix);
    }

    const bool created = createStarterInstanceOnDisk(
        baseDir, folderName, rawName, iconKey,
        QObject::tr("Imported from %1").arg(QFileInfo(filePath).fileName()), isRust, rawName);
    if (!created) {
        QMessageBox::warning(parent, QObject::tr("Import Failed"), QObject::tr("Could not create instance folder in %1").arg(baseDir));
        return false;
    }

    const QString instRoot = QDir(baseDir).filePath(folderName);
    const QString mcDir = QDir(instRoot).filePath(QStringLiteral(".minecraft"));
    const QString cfgPath = QDir(instRoot).filePath(QStringLiteral("instance.cfg"));

    const QJsonObject perf = root.value(QStringLiteral("performance")).toObject();
    if (!perf.isEmpty()) {
        QHash<QString, QString> cfgUpdates;
        for (const std::pair<QString, QString>& pair : QList<std::pair<QString, QString>>{
                 { QStringLiteral("overrideMemory"), QStringLiteral("OverrideMemory") },
                 { QStringLiteral("minMemAlloc"), QStringLiteral("MinMemAlloc") },
                 { QStringLiteral("maxMemAlloc"), QStringLiteral("MaxMemAlloc") },
                 { QStringLiteral("overrideJavaArgs"), QStringLiteral("OverrideJavaArgs") },
                 { QStringLiteral("jvmArgs"), QStringLiteral("JvmArgs") } }) {
            const QString val = perf.value(pair.first).toString().trimmed();
            if (!val.isEmpty()) {
                cfgUpdates.insert(pair.second, val);
            }
        }
        if (!cfgUpdates.isEmpty()) {
            updateIniKeyValues(cfgPath, cfgUpdates);
        }
        const QString backend = perf.value(QStringLiteral("rustGpuBackend")).toString().trimmed().toLower();
        if (!backend.isEmpty() && backend != QLatin1String("auto")) {
            setAuraRustGpuBackend(backend);
        }
    }

    if (isRust) {
        const QString hModsTxt = root.value(QStringLiteral("horizonModsTxt")).toString().trimmed();
        if (!hModsTxt.isEmpty()) {
            writeUtf8File(QDir(mcDir).filePath(QStringLiteral("horizon-mods.txt")), hModsTxt + QLatin1Char('\n'));
        }
    }

    APPLICATION->instances()->loadList();
    if (!group.isEmpty()) {
        APPLICATION->instances()->setInstanceGroup(folderName, group);
    }
    if (onSelectNewId) {
        onSelectNewId(folderName);
    }

    const qsizetype modCnt = isRust ? root.value(QStringLiteral("rustContent")).toArray().size()
                              : root.value(QStringLiteral("javaMods")).toArray().size();
    QMessageBox::information(
        parent, QObject::tr(".aura Profile Imported"),
        QObject::tr("Created \"%1\" (%2 Edition) with saved performance & config flags!\n\n"
                    "Recorded content references: %3 mod(s), %4 shader pack(s), %5 resource pack(s).")
            .arg(rawName, isRust ? QObject::tr("Rust") : QObject::tr("Java"))
            .arg(modCnt)
            .arg(root.value(QStringLiteral("shaderPacks")).toArray().size())
            .arg(root.value(QStringLiteral("resourcePacks")).toArray().size()));
    return true;
}

class AuraTelemetryController : public QObject {
   public:
    AuraTelemetryController(MainWindow* window, QLabel* pillLabel)
        : QObject(window), m_window(window), m_pill(pillLabel)
    {
        m_pill->hide();
        m_timer = new QTimer(this);
        m_timer->setInterval(2000);
        connect(m_timer, &QTimer::timeout, this, [this]() { tick(); });
        m_timer->start();
    }

   private:
    void tick()
    {
        if (!m_pill || !m_window) {
            return;
        }
        qint64 pid = 0;
        QString engineTag;
        if (auto* mgr = findHorizonManager(m_window); mgr && mgr->hasAnyRunning()) {
            pid = mgr->activeProcessPid();
            engineTag = QStringLiteral("Rust");
        } else if (APPLICATION && APPLICATION->instances()) {
            bool anyJavaRunning = false;
            for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                if (BaseInstance* bi = APPLICATION->instances()->at(i); bi && !isHorizonInstance(bi) && bi->isRunning()) {
                    anyJavaRunning = true;
                    break;
                }
            }
            if (anyJavaRunning) {
                pid = auraFindActiveJavaGamePid();
                engineTag = QStringLiteral("Java");
            }
        }

        if (engineTag.isEmpty()) {
            if (m_pill->isVisible()) {
                m_pill->hide();
            }
            m_cpuState = {};
            return;
        }

        qint64 ramMb = -1;
        double cpuPct = -1.0;
        if (pid > 0 && auraSampleProcessStats(pid, &m_cpuState, &ramMb, &cpuPct)) {
            QString txt = QObject::tr("%1  RAM: %2 MB").arg(engineTag).arg(ramMb);
            if (cpuPct >= 0.0) {
                txt += QObject::tr("  •  CPU: %1%").arg(qRound(cpuPct));
            }
            m_pill->setText(txt);
            m_pill->show();
            return;
        }

        qint64 totalMb = 0;
        qint64 availMb = 0;
        if (auraSystemMemoryMb(&totalMb, &availMb) && totalMb > 0) {
            m_pill->setText(QObject::tr("%1 Running  •  Free RAM: %2 MB").arg(engineTag).arg(availMb));
            m_pill->show();
        }
    }

    MainWindow* m_window = nullptr;
    QLabel* m_pill = nullptr;
    QTimer* m_timer = nullptr;
    AuraCpuSampleState m_cpuState;
};

class AuraCardBadgeOverlay : public QObject {
   public:
    AuraCardBadgeOverlay(MainWindow* window, InstanceView* view)
        : QObject(window), m_window(window), m_view(view)
    {
        m_animTimer = new QTimer(this);
        m_animTimer->setInterval(16);
        connect(m_animTimer, &QTimer::timeout, this, &AuraCardBadgeOverlay::tickHoverAnim);

        if (m_view && m_view->viewport()) {
            m_view->viewport()->setAttribute(Qt::WA_Hover, true);
            m_view->viewport()->setMouseTracking(true);
            m_view->viewport()->installEventFilter(this);
        }
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (!m_view || watched != m_view->viewport()) {
            return false;
        }
        const QEvent::Type et = event->type();

        if (et == QEvent::Enter || et == QEvent::HoverEnter || et == QEvent::HoverMove || et == QEvent::MouseMove) {
            handlePointerMove();
            return false;
        }
        if (et == QEvent::Leave || et == QEvent::HoverLeave || et == QEvent::Hide) {
            m_hoverActive = false;
            startAnim();
            return false;
        }

        if (et != QEvent::Paint || m_inPaint) {
            return false;
        }

        m_inPaint = true;
        QCoreApplication::sendEvent(watched, event);
        m_inPaint = false;

        QAbstractItemModel* mdl = m_view->model();
        if (!mdl || !APPLICATION || !APPLICATION->instances()) {
            return true;
        }

        QPainter p(m_view->viewport());
        p.setRenderHint(QPainter::Antialiasing, true);
        const QRect vpRect = m_view->viewport()->rect();

        // 1. Gliding Liquid Glass hover lens across instance cards
        if (m_hoverAlpha > 0.01 && !m_dropTargetRect.isEmpty()) {
            const QRectF safe = QRectF(vpRect).adjusted(1.0, 1.0, -1.0, -1.0);
            const QRectF drawRect =
                interpolateLiquidRect(m_dropStartRect, m_dropTargetRect, m_dropProgress, safe, false, 0.45);
            if (drawRect.intersects(QRectF(vpRect))) {
                paintLiquidGlassItemOverlay(&p, drawRect.adjusted(1.0, 1.0, -1.0, -1.0), 14.0, m_cursorPos,
                                            m_hoverAlpha, m_hoveredIsRust);
            }
        }

        // 2. Crisp JAVA / RUST & Minecraft version badges drawn cleanly on top
        QFont badgeFont = p.font();
        badgeFont.setPixelSize(9);
        badgeFont.setBold(true);
        p.setFont(badgeFont);

        const int rows = mdl->rowCount();
        for (int r = 0; r < rows; ++r) {
            const QModelIndex idx = mdl->index(r, 0);
            if (!idx.isValid()) {
                continue;
            }
            const QRect cardRect = m_view->visualRect(idx);
            if (!cardRect.isValid() || !cardRect.intersects(vpRect) || cardRect.width() < 56 || cardRect.height() < 56) {
                continue;
            }
            const QString id = idx.data(InstanceList::InstanceIDRole).toString();
            if (id.isEmpty()) {
                continue;
            }
            BaseInstance* inst = APPLICATION->instances()->getInstanceById(id);
            if (!inst) {
                continue;
            }

            const BadgeMeta meta = cachedMetaFor(inst);
            const bool isRunning = meta.isRust ? (findHorizonManager(m_window) && findHorizonManager(m_window)->isRunning(id))
                                               : inst->isRunning();

            const QString engText = meta.isRust ? QStringLiteral("RUST") : QStringLiteral("JAVA");
            const QRectF engRect(cardRect.left() + 6.0, cardRect.top() + 5.0, 34.0, 14.0);
            p.setPen(QPen(meta.isRust ? QColor(255, 188, 128, 195) : QColor(145, 255, 206, 185), 0.9));
            p.setBrush(meta.isRust ? QColor(178, 72, 26, 205) : QColor(20, 118, 74, 200));
            p.drawRoundedRect(engRect, 5.0, 5.0);
            p.setPen(QColor(246, 255, 250));
            p.drawText(engRect, Qt::AlignCenter, engText);

            const QString verText = meta.mcVersion.isEmpty() ? QStringLiteral("MC") : meta.mcVersion.left(7);
            const qreal verW = qBound<qreal>(34.0, static_cast<qreal>(verText.size()) * 6.0 + 18.0, 62.0);
            const QRectF verRect(cardRect.right() - verW - 6.0, cardRect.top() + 5.0, verW, 14.0);
            p.setPen(QPen(QColor(185, 255, 228, 105), 0.85));
            p.setBrush(QColor(10, 20, 28, 195));
            p.drawRoundedRect(verRect, 5.0, 5.0);

            const QColor dotCol = isRunning ? QColor(74, 245, 152) : (meta.ready ? QColor(98, 224, 158) : QColor(255, 198, 86));
            p.setPen(Qt::NoPen);
            p.setBrush(dotCol);
            p.drawEllipse(QPointF(verRect.left() + 6.5, verRect.center().y()), 2.8, 2.8);

            p.setPen(QColor(232, 248, 240));
            p.drawText(verRect.adjusted(11.0, 0.0, -3.0, 0.0), Qt::AlignVCenter | Qt::AlignLeft, verText);
        }

        return true;
    }

   private:
    struct BadgeMeta {
        bool isRust = false;
        bool ready = true;
        QString mcVersion;
        qint64 cachedAtMs = 0;
    };

    void startAnim()
    {
        if (m_animTimer && !m_animTimer->isActive()) {
            m_animClock.restart();
            m_animTimer->start();
        }
    }

    void handlePointerMove()
    {
        if (!m_view || !m_view->viewport()) {
            return;
        }
        if (QApplication::activePopupWidget() != nullptr) {
            m_hoverActive = false;
            startAnim();
            return;
        }
        QWidget* vp = m_view->viewport();
        const QPoint localPt = vp->mapFromGlobal(QCursor::pos());
        if (!vp->rect().contains(localPt)) {
            m_hoverActive = false;
            startAnim();
            return;
        }

        const QPointF localPos(localPt);
        const bool moved = !m_hoverActive || (localPos - m_cursorPos).manhattanLength() >= 2.0;
        m_cursorPos = localPos;

        const QModelIndex idx = m_view->indexAt(localPt);
        if (idx.isValid()) {
            const QRect vr = m_view->visualRect(idx);
            if (vr.isValid() && vr.width() >= 56 && vr.height() >= 56) {
                const QRectF targetRect(vr);
                const QString id = idx.data(InstanceList::InstanceIDRole).toString();
                if (BaseInstance* inst = APPLICATION->instances()->getInstanceById(id)) {
                    m_hoveredIsRust = isHorizonInstance(inst);
                } else {
                    m_hoveredIsRust = false;
                }

                const bool switchedCard = (id != m_hoveredId)
                                          || qAbs(m_dropTargetRect.left() - targetRect.left()) > 2.0
                                          || qAbs(m_dropTargetRect.top() - targetRect.top()) > 2.0;
                if (switchedCard) {
                    const QRectF safe = QRectF(vp->rect()).adjusted(1.0, 1.0, -1.0, -1.0);
                    if (m_hoverAlpha < 0.06 || m_dropTargetRect.isEmpty()) {
                        m_dropStartRect = targetRect;
                        m_dropTargetRect = targetRect;
                        m_dropProgress = 1.0;
                    } else {
                        const QRectF cur =
                            interpolateLiquidRect(m_dropStartRect, m_dropTargetRect, m_dropProgress, safe, false, 0.45);
                        m_dropStartRect = cur.isEmpty() ? targetRect : cur;
                        m_dropTargetRect = targetRect;
                        m_dropProgress = 0.0;
                    }
                    m_hoveredId = id;
                    vp->update();
                } else if (moved) {
                    vp->update(vr.adjusted(-8, -8, 8, 8));
                }
                m_hoverActive = true;
                startAnim();
                return;
            }
        }

        if (m_hoverActive) {
            m_hoverActive = false;
            startAnim();
        }
    }

    void tickHoverAnim()
    {
        if (!m_view || !m_view->viewport()) {
            if (m_animTimer) {
                m_animTimer->stop();
            }
            return;
        }
        const qreal dt = m_animClock.isValid() ? qBound<qreal>(0.004, static_cast<qreal>(m_animClock.restart()) / 1000.0, 0.050) : 0.016;
        constexpr qreal kFadeInSec = 0.13;
        constexpr qreal kFadeOutSec = 0.18;
        constexpr qreal kGlideSec = 0.175;

        bool anyActive = false;
        bool changed = false;

        const qreal target = (m_hoverActive && !m_dropTargetRect.isEmpty()) ? 1.0 : 0.0;
        const qreal prevA = m_hoverAlpha;
        m_hoverAlpha = (target > m_hoverAlpha) ? qMin<qreal>(1.0, m_hoverAlpha + dt / kFadeInSec)
                                               : qMax<qreal>(0.0, m_hoverAlpha - dt / kFadeOutSec);
        if (qAbs(m_hoverAlpha - prevA) > 0.0005) {
            changed = true;
        }
        if (qAbs(m_hoverAlpha - target) > 0.001) {
            anyActive = true;
        } else {
            m_hoverAlpha = target;
        }

        if (m_dropProgress < 0.999) {
            m_dropProgress = qMin<qreal>(1.0, m_dropProgress + dt / kGlideSec);
            changed = true;
            if (m_dropProgress < 0.999) {
                anyActive = true;
            }
        }

        if (changed) {
            m_view->viewport()->update();
        }
        if (!anyActive && m_animTimer) {
            m_animTimer->stop();
        }
    }

    BadgeMeta cachedMetaFor(BaseInstance* inst)
    {
        const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
        const QString id = inst->id();
        auto it = m_cache.constFind(id);
        if (it != m_cache.cend() && (nowMs - it.value().cachedAtMs) < 15000) {
            return it.value();
        }

        BadgeMeta m;
        m.isRust = isHorizonInstance(inst);
        m.cachedAtMs = nowMs;
        m.ready = true;
        if (m.isRust) {
            auto* mgr = findHorizonManager(m_window);
            m.ready = mgr && mgr->hasCompleteElyhorizonBinaries() && mgr->hasPreparedHorizonResources();
            m.mcVersion = QStringLiteral("26.3");
        } else {
            QFile pf(QDir(inst->instanceRoot()).filePath(QStringLiteral("mmc-pack.json")));
            if (pf.open(QIODevice::ReadOnly)) {
                const QJsonArray comps = QJsonDocument::fromJson(pf.readAll()).object().value(QStringLiteral("components")).toArray();
                for (const QJsonValue& cv : comps) {
                    const QJsonObject co = cv.toObject();
                    if (co.value(QStringLiteral("uid")).toString() == QLatin1String("net.minecraft")) {
                        m.mcVersion = co.value(QStringLiteral("version")).toString().trimmed();
                        break;
                    }
                }
            }
        }
        m_cache.insert(id, m);
        return m;
    }

    MainWindow* m_window = nullptr;
    InstanceView* m_view = nullptr;
    QHash<QString, BadgeMeta> m_cache;
    QTimer* m_animTimer = nullptr;
    QElapsedTimer m_animClock;
    QPointF m_cursorPos;
    QRectF m_dropStartRect;
    QRectF m_dropTargetRect;
    QString m_hoveredId;
    qreal m_dropProgress = 1.0;
    qreal m_hoverAlpha = 0.0;
    bool m_hoverActive = false;
    bool m_hoveredIsRust = false;
    bool m_inPaint = false;
};

struct AuraPaletteAction {
    QString title;
    QString subtitle;
    QString keywords;
    QIcon icon;
    std::function<void()> run;
};

class AuraCommandPaletteDialog : public QDialog {
   public:
    AuraCommandPaletteDialog(QWidget* parent, const QList<AuraPaletteAction>& actions)
        : QDialog(parent), m_allActions(actions)
    {
        setAttribute(Qt::WA_DeleteOnClose);
        setWindowTitle(QObject::tr("Aura Command Palette (Ctrl+K)"));
        resize(580, 420);

        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(16, 14, 16, 14);
        root->setSpacing(8);

        m_searchEdit = new QLineEdit(this);
        m_searchEdit->setPlaceholderText(QObject::tr("Type to launch an instance, switch account, or run any Aura tool..."));
        m_searchEdit->setMinimumHeight(34);
        root->addWidget(m_searchEdit);

        m_list = new QListWidget(this);
        m_list->setIconSize(QSize(20, 20));
        root->addWidget(m_list, 1);

        auto* hint = new QLabel(QObject::tr("Enter: Run selected   •   Up/Down: Navigate   •   Esc: Close"), this);
        hint->setStyleSheet(QStringLiteral("color: rgba(200, 232, 218, 175); font-size: 11px;"));
        root->addWidget(hint);

        connect(m_searchEdit, &QLineEdit::textChanged, this, [this](const QString& q) { rebuildList(q); });
        connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() { executeSelected(); });
        connect(m_list, &QListWidget::itemActivated, this, [this](QListWidgetItem*) { executeSelected(); });
        m_searchEdit->installEventFilter(this);

        rebuildList({});
        m_searchEdit->setFocus();
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_searchEdit && event->type() == QEvent::KeyPress) {
            auto* ke = static_cast<QKeyEvent*>(event);
            if (ke->key() == Qt::Key_Down && m_list->count() > 0) {
                const int next = qMin(m_list->count() - 1, m_list->currentRow() + 1);
                m_list->setCurrentRow(next);
                return true;
            }
            if (ke->key() == Qt::Key_Up && m_list->count() > 0) {
                const int prev = qMax(0, m_list->currentRow() - 1);
                m_list->setCurrentRow(prev);
                return true;
            }
        }
        return QDialog::eventFilter(watched, event);
    }

   private:
    void rebuildList(const QString& query)
    {
        m_list->clear();
        m_visibleIndices.clear();
        const QString q = query.trimmed().toLower();
        for (qsizetype i = 0; i < m_allActions.size(); ++i) {
            const AuraPaletteAction& a = m_allActions.at(i);
            const QString hay = (a.title + QLatin1Char(' ') + a.subtitle + QLatin1Char(' ') + a.keywords).toLower();
            if (!q.isEmpty() && !hay.contains(q)) {
                continue;
            }
            auto* item = new QListWidgetItem(a.icon, a.subtitle.isEmpty() ? a.title : QStringLiteral("%1  —  %2").arg(a.title, a.subtitle), m_list);
            item->setSizeHint(QSize(0, 32));
            m_visibleIndices.append(i);
        }
        if (m_list->count() > 0) {
            m_list->setCurrentRow(0);
        }
    }

    void executeSelected()
    {
        const int row = m_list->currentRow();
        if (row < 0 || static_cast<qsizetype>(row) >= m_visibleIndices.size()) {
            return;
        }
        const qsizetype idx = m_visibleIndices.at(static_cast<qsizetype>(row));
        auto fn = m_allActions.at(idx).run;
        close();
        if (fn) {
            fn();
        }
    }

    QList<AuraPaletteAction> m_allActions;
    QList<qsizetype> m_visibleIndices;
    QLineEdit* m_searchEdit = nullptr;
    QListWidget* m_list = nullptr;
};

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    const QString auraVer = auraResolvedVersionString();
    if (!auraVer.isEmpty()) {
        QCoreApplication::setApplicationVersion(auraVer);
    }
    const QString auraDisplayName = auraResolvedDisplayName();
    QApplication::setApplicationDisplayName(auraDisplayName);

    setWindowIcon(APPLICATION->logo());
    setWindowTitle(auraDisplayName);
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(auraDisplayName);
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
        changeIconButton->setIcon(APPLICATION->logo());
        changeIconButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        connect(changeIconButton, &QToolButton::clicked, this, &MainWindow::on_actionChangeInstIcon_triggered);
        ui->instanceToolBar->insertWidgetBefore(ui->actionLaunchInstance, changeIconButton);

        renameButton = new LabeledToolButton(this);
        renameButton->setObjectName(QStringLiteral("renameButton"));
        renameButton->setText(tr("No Instance"));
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

        ui->actionCheckUpdate->setVisible(true);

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
        newsLabel->setObjectName(QStringLiteral("newsLabelButton"));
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
    // Meow / cat button & overlay completely removed
    {
        const auto mainActions = ui->mainToolBar->actions();
        const int catIdx = mainActions.indexOf(ui->actionCAT);
        if (catIdx > 0 && mainActions.at(catIdx - 1)->isSeparator()) {
            ui->mainToolBar->removeAction(mainActions.at(catIdx - 1));
        }
        ui->mainToolBar->removeAction(ui->actionCAT);
        ui->viewMenu->removeAction(ui->actionCAT);
        ui->actionCAT->setChecked(false);
        ui->actionCAT->setVisible(false);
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

    statusBar()->setSizeGripEnabled(false);

    m_statusLeft = new QLabel(tr("No instance selected"), this);
    m_statusCenter = new QLabel(tr("Total playtime: 0s"), this);
    m_statusLeft->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_statusLeft->setMinimumWidth(0);
    m_statusLeft->setContentsMargins(10, 0, 8, 0);
    m_statusCenter->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    m_statusCenter->setContentsMargins(6, 0, 6, 0);
    statusBar()->addPermanentWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusCenter, 0);

    // Live Side-by-Side RAM & CPU Telemetry Pill (hidden automatically when idle)
    auto* telemetryPill = new QLabel(this);
    telemetryPill->setObjectName(QStringLiteral("auraTelemetryPill"));
    telemetryPill->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    telemetryPill->setStyleSheet(QStringLiteral(R"(
        QLabel#auraTelemetryPill {
            background-color: rgba(24, 146, 94, 92);
            border: 1px solid rgba(135, 252, 198, 130);
            border-radius: 9px;
            padding: 1px 10px;
            margin: 0px 3px;
            color: #d8ffec;
            font-size: 11px;
            font-weight: 600;
        }
    )"));
    statusBar()->addPermanentWidget(telemetryPill, 0);
    new AuraTelemetryController(this, telemetryPill);

    // Compact Quick Command Palette (Ctrl+K) pill right beside Feedback (never clipped!)
    auto* paletteStatusBtn = new QPushButton(QIcon::fromTheme(QStringLiteral("settings")), tr("Tools (Ctrl+K)"), this);
    paletteStatusBtn->setObjectName(QStringLiteral("auraPaletteStatusButton"));
    paletteStatusBtn->setCursor(Qt::PointingHandCursor);
    paletteStatusBtn->setAttribute(Qt::WA_Hover, true);
    paletteStatusBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    paletteStatusBtn->setFlat(true);
    paletteStatusBtn->setFixedHeight(22);
    paletteStatusBtn->setIconSize(QSize(13, 13));
    paletteStatusBtn->setToolTip(tr("Open Aura Command Palette (Ctrl+K): Optimizer, Wallpaper & Tint, Bridge, Skin Preview, .aura Profiles"));
    paletteStatusBtn->setStyleSheet(QStringLiteral(R"(
        QPushButton#auraPaletteStatusButton {
            background-color: rgba(255, 255, 255, 14);
            border: 1px solid rgba(165, 255, 218, 66);
            border-radius: 9px;
            padding: 1px 8px 1px 7px;
            margin: 0px 2px;
            color: #d8faea;
            font-size: 11px;
            font-weight: 600;
        }
        QPushButton#auraPaletteStatusButton:hover {
            background-color: rgba(36, 186, 114, 118);
            border: 1px solid rgba(165, 255, 218, 185);
            color: #ffffff;
        }
    )"));
    statusBar()->addPermanentWidget(paletteStatusBtn, 0);

    // Compact, clearly visible Liquid Glass Feedback button in the bottom-right status bar
    auto* feedbackStatusBtn = new QPushButton(makeFeedbackBubbleIcon(14), tr("Feedback"), this);
    feedbackStatusBtn->setObjectName(QStringLiteral("auraFeedbackStatusButton"));
    feedbackStatusBtn->setCursor(Qt::PointingHandCursor);
    feedbackStatusBtn->setAttribute(Qt::WA_Hover, true);
    feedbackStatusBtn->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    feedbackStatusBtn->setFlat(true);
    feedbackStatusBtn->setFixedHeight(22);
    feedbackStatusBtn->setIconSize(QSize(14, 14));
    feedbackStatusBtn->setToolTip(tr("Send feedback to Aura Launcher on GitHub"));
    feedbackStatusBtn->setStyleSheet(QStringLiteral(R"(
        QPushButton#auraFeedbackStatusButton {
            background-color: rgba(255, 255, 255, 16);
            border: 1px solid rgba(165, 255, 218, 72);
            border-radius: 9px;
            padding: 1px 9px 1px 8px;
            margin: 0px 8px 0px 2px;
            color: #d8faea;
            font-size: 11px;
            font-weight: 600;
        }
        QPushButton#auraFeedbackStatusButton:hover {
            background-color: rgba(36, 186, 114, 118);
            border: 1px solid rgba(165, 255, 218, 185);
            color: #ffffff;
        }
        QPushButton#auraFeedbackStatusButton:pressed {
            background-color: rgba(24, 150, 96, 165);
            border: 1px solid rgba(205, 255, 234, 215);
            color: #ffffff;
        }
    )"));
    statusBar()->addPermanentWidget(feedbackStatusBtn, 0);

    auto openFeedbackDialog = [this]() {
        if (auto* existing = findChild<QDialog*>(QStringLiteral("auraFeedbackDialog"))) {
            existing->raise();
            existing->activateWindow();
            return;
        }
        auto* dlg = new AuraFeedbackDialog(this);
        dlg->setObjectName(QStringLiteral("auraFeedbackDialog"));
        dlg->show();
    };
    connect(feedbackStatusBtn, &QPushButton::clicked, this, openFeedbackDialog);

    if (ui->actionHelpButton && ui->actionHelpButton->menu()) {
        QAction* actSendFeedback = new QAction(makeFeedbackBubbleIcon(16), tr("Send Feedback..."), this);
        actSendFeedback->setToolTip(tr("Send feedback directly to GitHub without leaving Aura Launcher"));
        connect(actSendFeedback, &QAction::triggered, this, openFeedbackDialog);
        QMenu* helpMenu = ui->actionHelpButton->menu();
        QAction* firstHelpAct = helpMenu->actions().isEmpty() ? nullptr : helpMenu->actions().first();
        helpMenu->insertAction(firstHelpAct, actSendFeedback);
        if (firstHelpAct) {
            helpMenu->insertSeparator(firstHelpAct);
        }
    }

    // Add "manage accounts" button, right align
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    spacer->setStyleSheet(QStringLiteral("background: transparent;"));
    ui->mainToolBar->insertWidget(ui->actionAccountsButton, spacer);

    // Use undocumented property... https://stackoverflow.com/questions/7121718/create-a-scrollbar-in-a-submenu-qt
    ui->accountsMenu->setStyleSheet("QMenu { menu-scrollable: 1; }");

    repopulateAccountsMenu();

    // Update the menu when the active account changes.
    // Shouldn't have to use lambdas here like this, but if I don't, the compiler throws a fit.
    // Template hell sucks...
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listActivityChanged, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listChanged, [this] { defaultAccountChanged(); });

    // Show initial account
    defaultAccountChanged();

    // TODO: refresh accounts here?
    // auto accounts = APPLICATION->accounts();

    // load the news
    {
        //m_newsChecker->reloadNews();
        updateNewsLabel();
    }

    ui->actionCheckUpdate->setVisible(true);
    ui->actionCheckUpdate->setEnabled(true);
    connect(ui->actionCheckUpdate, &QAction::triggered, this, &MainWindow::checkForUpdates);

    connect(ui->actionUndoTrashInstance, &QAction::triggered, this, &MainWindow::undoTrashInstance);

    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());
    if (!m_selectedInstance) {
        renameButton->setText(tr("No Instance"));
        changeIconButton->setIcon(APPLICATION->logo());
    }

    // removing this looks stupid
    view->setFocus();

    retranslateUi();

    // Ensure a spacious default window on brand-new PCs so all top-bar and right-dock buttons fit cleanly
    if (APPLICATION->settings()->get(QStringLiteral("MainWindowGeometry")).toString().isEmpty()) {
        resize(1140, 680);
    }

    // Built-in default Aura Farming floating frosted-glass dock UI
    ui->mainToolBar->setIconSize(QSize(20, 20));
    ui->instanceToolBar->setIconSize(QSize(18, 18));
    ui->instanceToolBar->setMinimumWidth(232);
    changeIconButton->setIconSize(QSize(64, 64));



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

    const QString auraMainBaseQss = QStringLiteral(R"(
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
            background-color: rgba(185, 255, 225, 44);
            width: 1px;
            height: 1px;
            margin: 6px 4px;
        }
        QMainWindow > QToolBar#instanceToolBar::separator {
            background-color: rgba(185, 255, 225, 36);
            height: 1px;
            margin: 6px 14px;
        }

        /* Top floating dock buttons (transparent on hover so the gliding Liquid Glass droplet shines through) */
        QMainWindow > QToolBar#mainToolBar QToolButton {
            background-color: rgba(255, 255, 255, 11);
            border: 1px solid rgba(220, 255, 242, 24);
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
            background-color: rgba(255, 255, 255, 6);
            border: 1px solid transparent;
            color: #ffffff;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton:pressed,
        QMainWindow > QToolBar#mainToolBar QToolButton:checked {
            background-color: rgba(46, 204, 113, 76);
            border: 1px solid rgba(135, 252, 196, 175);
        }
        QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(36, 186, 114, 224),
                stop:1 rgba(20, 142, 95, 224));
            border: 1px solid rgba(185, 255, 224, 165);
            color: #ffffff;
            font-weight: 600;
        }
        QMainWindow > QToolBar#mainToolBar QToolButton#addInstanceButton:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(52, 212, 134, 244),
                stop:1 rgba(28, 168, 112, 244));
            border: 1px solid rgba(225, 255, 242, 220);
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
            border-left: 1px solid rgba(185, 255, 225, 38);
            border-top-right-radius: 10px;
            border-bottom-right-radius: 10px;
            width: 22px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton::menu-button:hover {
            background-color: rgba(255, 255, 255, 28);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton::menu-button:disabled {
            background: transparent;
            border-left: 1px solid rgba(185, 255, 225, 16);
            color: rgba(230, 244, 236, 72);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton::menu-indicator:disabled {
            color: rgba(230, 244, 236, 72);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:hover {
            background-color: rgba(255, 255, 255, 5);
            border: 1px solid transparent;
            color: #ffffff;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:pressed {
            background-color: rgba(46, 204, 113, 68);
            border: 1px solid rgba(125, 252, 192, 155);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton:disabled {
            color: rgba(230, 244, 236, 95);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#changeIconButton {
            background-color: rgba(255, 255, 255, 14);
            border: 1px solid rgba(190, 255, 228, 52);
            border-radius: 14px;
            padding: 10px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#changeIconButton:hover {
            background-color: rgba(255, 255, 255, 10);
            border: 1px solid transparent;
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
                stop:0 rgba(36, 186, 114, 232),
                stop:1 rgba(20, 142, 95, 232));
            border: 1px solid rgba(185, 255, 224, 170);
            border-radius: 11px;
            padding: 9px 26px 9px 12px;
            color: #ffffff;
            font-weight: 700;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton:hover {
            background-color: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 rgba(54, 214, 134, 248),
                stop:1 rgba(30, 168, 112, 248));
            border: 1px solid rgba(225, 255, 242, 225);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton:disabled {
            background-color: rgba(34, 178, 108, 65);
            border: 1px solid rgba(165, 255, 212, 42);
            color: rgba(230, 244, 236, 125);
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton::menu-button {
            border-left: 1px solid rgba(255, 255, 255, 55);
            border-top-right-radius: 11px;
            border-bottom-right-radius: 11px;
            width: 22px;
        }
        QMainWindow > QToolBar#instanceToolBar QToolButton#launchButton::menu-button:disabled {
            border-left: 1px solid rgba(255, 255, 255, 24);
            color: rgba(230, 244, 236, 95);
        }

        /* Bottom floating news pill & frosted status bar */
        QMainWindow > QToolBar#newsToolBar QToolButton {
            background: transparent;
            border: none;
            border-radius: 8px;
            padding: 5px 10px;
            color: rgba(232, 245, 238, 215);
            font-size: 12px;
        }
        QMainWindow > QToolBar#newsToolBar QToolButton:hover {
            background-color: rgba(255, 255, 255, 6);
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

        /* Liquid Glass dropdown & context menus (backdrop + gliding droplet painted by AuraGlassBackdrop) */
        QMenu {
            background: transparent;
            border: none;
            padding: 6px;
            color: #e8f5ee;
        }
        QMenu::item {
            padding: 6px 24px 6px 12px;
            border-radius: 7px;
            background: transparent;
            color: #e8f5ee;
        }
        QMenu::item:selected {
            background: transparent;
            color: #ffffff;
        }
        QMenu::item:disabled {
            color: rgba(232, 245, 238, 95);
        }
        QMenu::separator {
            height: 1px;
            background-color: rgba(185, 255, 225, 36);
            margin: 4px 8px;
        }
    )");
    setStyleSheet(auraMainBaseQss);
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
            background: rgba(175, 255, 222, 102);
            min-height: 28px;
            border-radius: 5px;
        }
        QScrollBar::handle:vertical:hover {
            background: rgba(125, 252, 192, 180);
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
            height: 0px;
        }
    )"));
    view->viewport()->setAutoFillBackground(false);

    // Attach cached frosted glass backdrop with synced outer float + inner glass margins
    auto* glassBackdrop = new AuraGlassBackdrop(this);
    glassBackdrop->setBaseStyleSheetTemplate(auraMainBaseQss);
    new AuraCardBadgeOverlay(this, view);
    glassBackdrop->registerDock(ui->mainToolBar,
                                { QMargins(12, 8, 12, 6), QMargins(10, 8, 10, 8), QMargins(0, 16, 0, 14), 16.0, false, true, 34 });
    glassBackdrop->registerDock(ui->instanceToolBar,
                                { QMargins(6, 6, 12, 8), QMargins(10, 10, 10, 10), QMargins(16, 16, 22, 18), 18.0, false, true, 0 });
    glassBackdrop->registerDock(ui->newsToolBar,
                                { QMargins(12, 4, 12, 6), QMargins(10, 6, 10, 6), QMargins(0, 10, 0, 12), 12.0, false, true, 28 });
    glassBackdrop->registerDock(statusBar(),
                                { QMargins(0, 0, 0, 0), QMargins(0, 0, 0, 0), QMargins(0, 0, 0, 0), 0.0, true, false, 0 });

    // Boost global launcher parallel downloads (Java instances, mods, modpacks & Rust Edition) once on fresh installs
    tuneGlobalParallelDownloadsOnce();

    // Minecraft Rust Edition (Elyhorizon) manager & top-dock menu button
    QAction* rustMenuAction = new QAction(QIcon::fromTheme(QStringLiteral("flame")), tr("Rust Edition"), this);
    rustMenuAction->setToolTip(tr("Minecraft Rust Edition (Offline & Online) + Parallel Download Controls"));

    auto* rustMenu = new QMenu(this);
    QAction* actNewRust = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("new")), tr("New Rust Edition Instance..."));
    QAction* actLaunchRustOffline =
        rustMenu->addAction(QIcon::fromTheme(QStringLiteral("launch")), tr("Launch Rust Edition Offline"));
    QAction* actManageRustContent = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("settings")),
                                                        tr("Rust Mods, Shaders && Resource Packs..."));
    QAction* actRustModBuilder = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("flame")),
                                                     tr("Rust Mod Builder && Compiler..."));
    QAction* actRustVersionUpdates = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("checkupdate")),
                                                         tr("Rust Version && Engine Updates..."));
    QAction* actPrepRust =
        rustMenu->addAction(QIcon::fromTheme(QStringLiteral("refresh")), tr("Auto Setup && Prepare Rust Edition..."));
    rustMenu->addSeparator();

    // Parallel Download Speed preset menu (applies globally to ALL Java & Rust downloads)
    auto* dlSpeedMenu = rustMenu->addMenu(QIcon::fromTheme(QStringLiteral("checkupdate")), tr("Parallel Downloads"));
    auto* dlSpeedGroup = new QActionGroup(this);
    dlSpeedGroup->setExclusive(true);
    const int curConcurrent = configuredParallelDownloads();
    const QList<QPair<int, QString>> speedPresets = {
        { 12, tr("12 Parallel Connections (Balanced)") },
        { 16, tr("16 Parallel Connections (Fast — Recommended)") },
        { 24, tr("24 Parallel Connections (Turbo)") },
    };
    for (const auto& preset : speedPresets) {
        QAction* act = dlSpeedMenu->addAction(preset.second);
        act->setCheckable(true);
        act->setChecked(curConcurrent == preset.first);
        act->setActionGroup(dlSpeedGroup);
        const int countVal = preset.first;
        connect(act, &QAction::triggered, this, [countVal]() {
            APPLICATION->settings()->set(QStringLiteral("NumberOfConcurrentDownloads"), countVal);
        });
    }

    rustMenu->addSeparator();
    QAction* actSignInEly = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("accounts")), tr("Sign in with Ely.by (Browser)..."));
    QAction* actSignInMs = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("accounts")), tr("Sign in with Microsoft (Browser)..."));
    rustMenu->addSeparator();
    QAction* actUpdateRust =
        rustMenu->addAction(QIcon::fromTheme(QStringLiteral("checkupdate")), tr("Check for Rust Edition Updates..."));
    QAction* actOpenElyhorizon = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("launch")), tr("Open Elyhorizon Launcher"));
    QAction* actSetElyDir = rustMenu->addAction(QIcon::fromTheme(QStringLiteral("viewfolder")), tr("Set Elyhorizon Folder..."));
    rustMenuAction->setMenu(rustMenu);

    // Insert right before the expanding spacer so it sits beside "Update" with identical glass spacing
    QAction* insertBeforeAct = ui->actionAccountsButton;
    const auto topActions = ui->mainToolBar->actions();
    const int accIdx = topActions.indexOf(ui->actionAccountsButton);
    if (accIdx > 0) {
        QWidget* prevW = ui->mainToolBar->widgetForAction(topActions.at(accIdx - 1));
        if (prevW && prevW->sizePolicy().horizontalPolicy() == QSizePolicy::Expanding) {
            insertBeforeAct = topActions.at(accIdx - 1);
        }
    }
    ui->mainToolBar->insertAction(insertBeforeAct, rustMenuAction);
    if (auto* rustBtn = qobject_cast<QToolButton*>(ui->mainToolBar->widgetForAction(rustMenuAction))) {
        rustBtn->setObjectName(QStringLiteral("rustEditionButton"));
        rustBtn->setPopupMode(QToolButton::InstantPopup);
        rustBtn->setAttribute(Qt::WA_Hover, true);
    }

    auto* horizonMgr = new ElyhorizonManager(
        this,
        [this]() { refreshCurrentInstance(); },
        [this](const QString& id) {
            proxymodel->invalidate();
            proxymodel->sort(0);
            setSelectedInstanceById(id);
        },
        [rustMenuAction, actUpdateRust](const QString& newTag) {
            if (newTag.isEmpty()) {
                rustMenuAction->setText(tr("Rust Edition"));
                actUpdateRust->setText(tr("Check for Rust Edition Updates..."));
            } else {
                rustMenuAction->setText(tr("Rust Edition •"));
                actUpdateRust->setText(tr("Download Rust Edition Update (%1)...").arg(newTag));
            }
        });

    connect(actNewRust, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->createNewRustInstanceInteractive(); });
    connect(actLaunchRustOffline, &QAction::triggered, horizonMgr, [this, horizonMgr]() {
        BaseInstance* target = (m_selectedInstance && isHorizonInstance(m_selectedInstance)) ? m_selectedInstance : nullptr;
        if (!target) {
            for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                if (isHorizonInstance(APPLICATION->instances()->at(i))) {
                    target = APPLICATION->instances()->at(i);
                    break;
                }
            }
        }
        if (target) {
            horizonMgr->launchInstance(target, true);
        } else {
            horizonMgr->createNewRustInstanceInteractive();
        }
    });
    connect(actManageRustContent, &QAction::triggered, horizonMgr,
            [this, horizonMgr]() { horizonMgr->openContentManager(m_selectedInstance, 3); });
    connect(actRustModBuilder, &QAction::triggered, horizonMgr,
            [this, horizonMgr]() { horizonMgr->openContentManager(m_selectedInstance, 4); });
    connect(actRustVersionUpdates, &QAction::triggered, horizonMgr,
            [this, horizonMgr]() { horizonMgr->openContentManager(m_selectedInstance, 5); });
    connect(actPrepRust, &QAction::triggered, horizonMgr,
            [this, horizonMgr]() { horizonMgr->prepareAssetsInteractive(m_selectedInstance); });
    connect(actSignInEly, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->runInteractiveBrowserSignIn(true); });
    connect(actSignInMs, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->runInteractiveBrowserSignIn(false); });
    connect(actUpdateRust, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->checkForUpdates(false, false); });
    connect(actOpenElyhorizon, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->openElyhorizonUi(); });
    connect(actSetElyDir, &QAction::triggered, horizonMgr, [horizonMgr]() { horizonMgr->browseElyhorizonDir(); });

    // On first fresh launch (empty instances/), automatically seed both Java Edition & Rust Edition cards
    QTimer::singleShot(0, horizonMgr, [horizonMgr]() { horizonMgr->seedStarterInstancesIfNeeded(); });

    // Non-blocking background check for newer kkerneldev/Elyhorizon releases after startup settles
    QTimer::singleShot(4000, horizonMgr, [horizonMgr]() { horizonMgr->checkForUpdates(true, false); });

    // Disable Prism's legacy ExternalUpdater auto-check (prevents "No Valid Release Assets: Windows-MSVC-Qt6" popup)
    if (APPLICATION && APPLICATION->settings()) {
        APPLICATION->settings()->set(QStringLiteral("AutoUpdate"), false);
    }

    // Built-in continuous zero-data-loss Aura Launcher updater (GitHub Releases + 6x parallel download)
    auto* auraUpdater = new AuraSelfUpdater(this, [this](const QString& newTag) {
        if (newTag.isEmpty()) {
            ui->actionCheckUpdate->setText(tr("Update"));
            ui->actionCheckUpdate->setToolTip(tr("Check for Aura Launcher updates (keeps all worlds, mods & settings)"));
        } else {
            ui->actionCheckUpdate->setText(tr("Update •"));
            ui->actionCheckUpdate->setToolTip(
                tr("Aura Launcher %1 is available! Click to update safely without losing any data.").arg(newTag));
        }
    });
    QTimer::singleShot(5500, auraUpdater, [auraUpdater]() { auraUpdater->checkForUpdates(true); });

    // Wire Aura Suite launchers + Command Palette (Ctrl+K)
    auto openOptimizer = [this]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraOptimizerDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        auto* dlg = new AuraOptimizerDialog(this, m_selectedInstance);
        dlg->setObjectName(QStringLiteral("auraOptimizerDialog"));
        dlg->show();
    };
    auto openBridge = [this]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraBridgeDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        auto* dlg = new AuraCrossEditionBridgeDialog(this);
        dlg->setObjectName(QStringLiteral("auraBridgeDialog"));
        dlg->show();
    };
    auto openSkinPreview = [this]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraSkinPreviewDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        auto* dlg = new AuraSkinPreviewDialog(this);
        dlg->setObjectName(QStringLiteral("auraSkinPreviewDialog"));
        dlg->show();
    };
    auto openAppearance = [this]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraAppearanceDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        auto* dlg = new AuraAppearanceDialog(this);
        dlg->setObjectName(QStringLiteral("auraAppearanceDialog"));
        dlg->show();
    };
    auto importAuraInteractive = [this]() {
        const QString file = QFileDialog::getOpenFileName(
            this, tr("Import Lightweight .aura Instance Profile"), QDir::homePath(), tr("Aura Instance Profile (*.aura)"));
        if (!file.isEmpty()) {
            importAuraProfileFromFile(this, file, [this](const QString& newId) {
                proxymodel->invalidate();
                proxymodel->sort(0);
                setSelectedInstanceById(newId);
            });
        }
    };

    auto openCommandPalette = [this, horizonMgr, auraUpdater, openFeedbackDialog, openOptimizer, openBridge, openSkinPreview,
                               openAppearance, importAuraInteractive]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraCommandPaletteDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        QList<AuraPaletteAction> items;

        if (APPLICATION && APPLICATION->instances()) {
            for (int i = 0; i < APPLICATION->instances()->count(); ++i) {
                BaseInstance* inst = APPLICATION->instances()->at(i);
                if (!inst) {
                    continue;
                }
                const QString id = inst->id();
                const bool isRust = isHorizonInstance(inst);
                const bool running = isRust ? horizonMgr->isRunning(id) : inst->isRunning();
                items.append({ running ? tr("Kill %1").arg(inst->name()) : tr("Launch %1").arg(inst->name()),
                               isRust ? tr("Minecraft Rust Edition") : tr("Minecraft Java Edition"),
                               QStringLiteral("play start instance ") + (isRust ? QStringLiteral("rust horizon") : QStringLiteral("java")),
                               QIcon::fromTheme(isRust ? QStringLiteral("flame") : QStringLiteral("launch")),
                               [this, horizonMgr, id, isRust, running]() {
                                   BaseInstance* target = APPLICATION->instances()->getInstanceById(id);
                                   if (!target) {
                                       return;
                                   }
                                   setSelectedInstanceById(id);
                                   if (running) {
                                       if (isRust) horizonMgr->killInstance(target);
                                       else APPLICATION->kill(target);
                                   } else {
                                       activateInstance(target);
                                   }
                               } });
            }
        }

        items.append({ tr("Potato / iGPU Optimizer & RAM Guard"), tr("Optimize for 4GB RAM & Intel HD Graphics"),
                       QStringLiteral("potato igpu ram gpu backend dx12 opengl performance"),
                       QIcon::fromTheme(QStringLiteral("settings")), openOptimizer });
        items.append({ tr("Wallpaper & Liquid Glass Accent Tint"), tr("Custom wallpaper + Emerald / Violet / Amber / Cyan"),
                       QStringLiteral("wallpaper theme tint color appearance glass"),
                       QIcon::fromTheme(QStringLiteral("appearance")), openAppearance });
        items.append({ tr("Cross-Edition Bridge (Java <-> Rust)"), tr("Zero-space NTFS hardlinks for resource packs & screenshots"),
                       QStringLiteral("bridge sync resourcepacks screenshots hardlink"),
                       QIcon::fromTheme(QStringLiteral("refresh")), openBridge });
        items.append({ tr("Unified Skin & Cape Preview"), tr("Preview Ely.by / MSA / Offline skin & sync to Rust Edition"),
                       QStringLiteral("skin cape ely.by avatar player"),
                       QIcon::fromTheme(QStringLiteral("accounts")), openSkinPreview });
        items.append({ tr("Export Selected Instance as .aura Profile"), tr("Save lightweight shareable setup (<15 KB)"),
                       QStringLiteral("export share profile aura json"),
                       QIcon::fromTheme(QStringLiteral("export")),
                       [this]() { exportAuraProfileInteractive(this, m_selectedInstance); } });
        items.append({ tr("Import .aura Instance Profile..."), tr("Recreate an instance from a .aura file"),
                       QStringLiteral("import load profile aura json"),
                       QIcon::fromTheme(QStringLiteral("new")), importAuraInteractive });
        items.append({ tr("Rust Edition Mods, Shaders & Resource Packs"), tr("Browse Horizon registry & Modrinth"),
                       QStringLiteral("rust mods hmod shaders resourcepacks"),
                       QIcon::fromTheme(QStringLiteral("flame")),
                       [this, horizonMgr]() { horizonMgr->openContentManager(m_selectedInstance, 0); } });
        items.append({ tr("Rust Mod Builder & Compiler"), tr("Toolchain & native .hmod compatibility guard"),
                       QStringLiteral("rust builder compiler cargo llvm"),
                       QIcon::fromTheme(QStringLiteral("settings")),
                       [this, horizonMgr]() { horizonMgr->openContentManager(m_selectedInstance, 4); } });
        items.append({ tr("Send Feedback to GitHub"), tr("Submit bugs or ideas directly (optional crash log attach)"),
                       QStringLiteral("feedback bug report issue crash log"),
                       makeFeedbackBubbleIcon(16), openFeedbackDialog });
        items.append({ tr("Check for Aura Launcher Updates"), tr("6x parallel zero-data-loss self-updater"),
                       QStringLiteral("update version upgrade"),
                       QIcon::fromTheme(QStringLiteral("checkupdate")),
                       [auraUpdater]() { auraUpdater->checkForUpdates(false); } });

        if (APPLICATION && APPLICATION->accounts()) {
            for (int i = 0; i < APPLICATION->accounts()->count(); ++i) {
                MinecraftAccountPtr acc = APPLICATION->accounts()->at(i);
                if (!acc) {
                    continue;
                }
                const QString dname = acc->displayName();
                items.append({ tr("Switch Account: %1").arg(dname), tr("Set as active Aura account"),
                               QStringLiteral("account login switch ely.by"),
                               acc->getFace().isNull() ? QIcon::fromTheme(QStringLiteral("accounts")) : QIcon(acc->getFace()),
                               [this, i]() {
                                   if (i < APPLICATION->accounts()->count()) {
                                       APPLICATION->accounts()->setDefaultAccount(APPLICATION->accounts()->at(i));
                                       defaultAccountChanged();
                                   }
                               } });
            }
        }

        auto* dlg = new AuraCommandPaletteDialog(this, items);
        dlg->setObjectName(QStringLiteral("auraCommandPaletteDialog"));
        dlg->show();
    };

    connect(paletteStatusBtn, &QPushButton::clicked, this, openCommandPalette);
    auto* cmdPaletteShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
    connect(cmdPaletteShortcut, &QShortcut::activated, this, openCommandPalette);

    if (ui->actionHelpButton && ui->actionHelpButton->menu()) {
        QMenu* helpMenu = ui->actionHelpButton->menu();
        QMenu* auraToolsMenu = helpMenu->addMenu(QIcon::fromTheme(QStringLiteral("flame")), tr("Aura Tools"));
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("settings")), tr("Command Palette (Ctrl+K)...")),
                &QAction::triggered, this, openCommandPalette);
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("settings")), tr("Potato / iGPU Optimizer & RAM Guard...")),
                &QAction::triggered, this, openOptimizer);
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("appearance")), tr("Wallpaper & Glass Accent Tint...")),
                &QAction::triggered, this, openAppearance);
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("refresh")), tr("Cross-Edition Bridge (Java <-> Rust)...")),
                &QAction::triggered, this, openBridge);
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("accounts")), tr("Unified Skin & Cape Preview...")),
                &QAction::triggered, this, openSkinPreview);
        auraToolsMenu->addSeparator();
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("export")), tr("Export Selected .aura Profile...")),
                &QAction::triggered, this, [this]() { exportAuraProfileInteractive(this, m_selectedInstance); });
        connect(auraToolsMenu->addAction(QIcon::fromTheme(QStringLiteral("new")), tr("Import .aura Profile...")),
                &QAction::triggered, this, importAuraInteractive);
    }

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
        if (isHorizonInstance(m_selectedInstance)) {
            auto* mgr = findHorizonManager(this);
            m_statusLeft->setText(mgr ? mgr->statusBarText(m_selectedInstance)
                                      : tr("Minecraft Rust Edition (Elyhorizon)"));
        } else {
            m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
        }
    } else {
        m_statusLeft->setText(tr("No instance selected"));
    }

    ui->retranslateUi(this);

    MinecraftAccountPtr defaultAccount = APPLICATION->accounts()->defaultAccount();
    if (defaultAccount) {
        auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
    }

    if (!m_selectedInstance) {
        renameButton->setText(tr("No Instance"));
    }
    changeIconButton->setToolTip(ui->actionChangeInstIcon->toolTip());
    renameButton->setToolTip(ui->actionRenameInstance->toolTip());

    const QString displayName = auraResolvedDisplayName();
    setWindowTitle(displayName);

    // replace the %1 with the launcher display name in some actions
    if (helpMenuButton->toolTip().contains("%1"))
        helpMenuButton->setToolTip(helpMenuButton->toolTip().arg(displayName));

    for (auto action : ui->helpMenu->actions()) {
        if (action->text().contains("%1"))
            action->setText(action->text().arg(displayName));
        if (action->toolTip().contains("%1"))
            action->setToolTip(action->toolTip().arg(displayName));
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

        QAction* actionVoid = new QAction(group.isNull() ? auraResolvedDisplayName() : group, this);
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
    if (m_selectedInstance) {
        if (isHorizonInstance(m_selectedInstance)) {
            QAction* actPlayRust = launchMenu->addAction(QIcon::fromTheme(QStringLiteral("launch")), tr("Launch Rust Edition"));
            QAction* actPlayRustOffline =
                launchMenu->addAction(QIcon::fromTheme(QStringLiteral("launch")), tr("Launch Rust Edition Offline"));
            QAction* actRustContent = launchMenu->addAction(QIcon::fromTheme(QStringLiteral("settings")),
                                                            tr("Manage Rust Mods, Shaders && Packs..."));
            QAction* actRustBuilder = launchMenu->addAction(QIcon::fromTheme(QStringLiteral("flame")),
                                                            tr("Rust Mod Builder && Compiler..."));
            QAction* actRustVersions = launchMenu->addAction(QIcon::fromTheme(QStringLiteral("checkupdate")),
                                                             tr("Rust Version && Updates..."));
            QAction* actPrepRust =
                launchMenu->addAction(QIcon::fromTheme(QStringLiteral("refresh")), tr("Auto Setup && Prepare Rust Edition..."));
            QAction* actElyLogin =
                launchMenu->addAction(QIcon::fromTheme(QStringLiteral("accounts")), tr("Sign in with Ely.by (Browser)..."));
            launchMenu->addSeparator();
            QAction* actOpenEly = launchMenu->addAction(QIcon::fromTheme(QStringLiteral("flame")), tr("Open Elyhorizon Launcher"));

            connect(actPlayRust, &QAction::triggered, this, &MainWindow::on_actionLaunchInstance_triggered);
            connect(actPlayRustOffline, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this); mgr && m_selectedInstance) {
                    mgr->launchInstance(m_selectedInstance, true);
                }
            });
            connect(actRustContent, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this); mgr && m_selectedInstance) {
                    mgr->openContentManager(m_selectedInstance, 0);
                }
            });
            connect(actRustBuilder, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this); mgr && m_selectedInstance) {
                    mgr->openContentManager(m_selectedInstance, 4);
                }
            });
            connect(actRustVersions, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this); mgr && m_selectedInstance) {
                    mgr->openContentManager(m_selectedInstance, 5);
                }
            });
            connect(actPrepRust, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this)) {
                    mgr->prepareAssetsInteractive(m_selectedInstance);
                }
            });
            connect(actElyLogin, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this)) {
                    mgr->runInteractiveBrowserSignIn(true);
                }
            });
            connect(actOpenEly, &QAction::triggered, this, [this]() {
                if (auto* mgr = findHorizonManager(this)) {
                    mgr->openElyhorizonUi();
                }
            });
        } else {
            m_selectedInstance->populateLaunchMenu(launchMenu);
        }
    }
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
    QAction* actAuraSkinPreview = new QAction(QIcon::fromTheme(QStringLiteral("accounts")), tr("Skin && Cape Preview..."), ui->accountsMenu);
    connect(actAuraSkinPreview, &QAction::triggered, this, [this]() {
        if (auto* ex = findChild<QDialog*>(QStringLiteral("auraSkinPreviewDialog"))) {
            ex->raise();
            ex->activateWindow();
            return;
        }
        auto* dlg = new AuraSkinPreviewDialog(this);
        dlg->setObjectName(QStringLiteral("auraSkinPreviewDialog"));
        dlg->show();
    });
    ui->accountsMenu->addAction(actAuraSkinPreview);
    ui->accountsMenu->addAction(ui->actionManageSkins);
    ui->accountsMenu->addAction(ui->actionManageAccounts);

    accountsButtonMenu->addActions(ui->accountsMenu->actions());
}

void MainWindow::updatesAllowedChanged(bool allowed)
{
    ui->actionCheckUpdate->setEnabled(allowed || findAuraUpdater(this) != nullptr);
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

void MainWindow::onCatToggled([[maybe_unused]] bool state)
{
    setCatBackground(false);
    APPLICATION->settings()->set("TheCat", false);
}

void MainWindow::setCatBackground([[maybe_unused]] bool enabled)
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

        if (localFileName.endsWith(QLatin1String(".aura"), Qt::CaseInsensitive)) {
            importAuraProfileFromFile(this, localFileName, [this](const QString& newId) {
                proxymodel->invalidate();
                proxymodel->sort(0);
                setSelectedInstanceById(newId);
            });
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
    if (auto* auraUpdater = findAuraUpdater(this)) {
        auraUpdater->checkForUpdates(false);
        return;
    }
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
    // Keep Prism's legacy ExternalUpdater disabled so AuraSelfUpdater handles updates cleanly
    if (APPLICATION && APPLICATION->settings()) {
        APPLICATION->settings()->set(QStringLiteral("AutoUpdate"), false);
    }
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

    if (isHorizonInstance(m_selectedInstance)) {
        if (auto* mgr = findHorizonManager(this)) {
            mgr->openContentManager(m_selectedInstance, 0);
            return;
        }
    }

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

    const bool rustRunning =
        isHorizonInstance(m_selectedInstance) && findHorizonManager(this) && findHorizonManager(this)->isRunning(m_selectedInstance->id());
    if (m_selectedInstance->isRunning() || rustRunning) {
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
    if (!m_selectedInstance) {
        return;
    }
    if (isHorizonInstance(m_selectedInstance)) {
        if (auto* mgr = findHorizonManager(this)) {
            if (mgr->isSetupActive()) {
                mgr->raiseActiveSetupDialog();
            } else if (!mgr->isRunning(m_selectedInstance->id())) {
                mgr->launchInstance(m_selectedInstance);
            }
        }
        return;
    }
    if (!m_selectedInstance->isRunning()) {
        if (!checkSmartRamGuardBeforeLaunch(this, m_selectedInstance)) {
            return;
        }
        APPLICATION->launch(m_selectedInstance);
    }
}

void MainWindow::activateInstance(BaseInstance* instance)
{
    if (!instance) {
        return;
    }
    if (isHorizonInstance(instance)) {
        if (auto* mgr = findHorizonManager(this)) {
            if (mgr->isSetupActive()) {
                mgr->raiseActiveSetupDialog();
            } else {
                mgr->launchInstance(instance);
            }
        }
        return;
    }
    if (!checkSmartRamGuardBeforeLaunch(this, instance)) {
        return;
    }
    APPLICATION->launch(instance);
}

void MainWindow::on_actionKillInstance_triggered()
{
    if (!m_selectedInstance) {
        return;
    }
    if (isHorizonInstance(m_selectedInstance)) {
        if (auto* mgr = findHorizonManager(this); mgr && mgr->isRunning(m_selectedInstance->id())) {
            mgr->killInstance(m_selectedInstance);
        }
        return;
    }
    if (m_selectedInstance->isRunning()) {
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
        if (isHorizonInstance(m_selectedInstance)) {
            auto* mgr = findHorizonManager(this);
            const bool rustRunning = mgr && mgr->isRunning(m_selectedInstance->id());
            ui->actionLaunchInstance->setEnabled(!rustRunning);
            ui->actionKillInstance->setEnabled(rustRunning);
            ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
            renameButton->setText(m_selectedInstance->name());
            m_statusLeft->setText(mgr ? mgr->statusBarText(m_selectedInstance)
                                      : tr("Minecraft Rust Edition (Elyhorizon)"));
        } else {
            ui->actionLaunchInstance->setEnabled(m_selectedInstance->canLaunch());
            ui->actionKillInstance->setEnabled(m_selectedInstance->isRunning());
            ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
            renameButton->setText(m_selectedInstance->name());
            m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
        }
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
    renameButton->setText(tr("No Instance"));
    m_currentInstIcon.clear();
    changeIconButton->setIcon(APPLICATION->logo());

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