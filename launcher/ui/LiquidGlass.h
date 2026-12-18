// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QChildEvent>
#include <QEasingCurve>
#include <QEnterEvent>
#include <QEvent>
#include <QHoverEvent>
#include <QLinearGradient>
#include <QMenu>
#include <QModelIndex>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QRadialGradient>
#include <QScrollBar>
#include <QTabBar>
#include <QTableView>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QVariantAnimation>
#include <QWidget>

namespace LiquidGlass {

// Shared ultra-lightweight specular Liquid Glass renderer.
// Pure 2D QPainter gradients + clip path: zero GPU shaders, zero realtime blur, <0.05ms per dirty repaint.
inline void paintDroplet(QPainter& p,
                         const QRectF& rect,
                         qreal alpha,
                         qreal maxRadius,
                         const QPointF& cursorPos,
                         bool hasCursor,
                         bool emeraldTint = false,
                         bool subtleOverlay = false)
{
    if (alpha < 0.01 || rect.width() < 4.0 || rect.height() < 4.0) {
        return;
    }

    const qreal radius = qMin(maxRadius, qMin(rect.width(), rect.height()) * 0.5);

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setOpacity(qBound(0.0, alpha, 1.0));

    QPainterPath path;
    path.addRoundedRect(rect, radius, radius);
    p.setClipPath(path);

    // 1. Translucent liquid glass body fill
    QLinearGradient fill(rect.topLeft(), rect.bottomLeft());
    if (subtleOverlay) {
        if (emeraldTint) {
            fill.setColorAt(0.0, QColor(145, 255, 210, 48));
            fill.setColorAt(0.5, QColor(46, 204, 113, 18));
            fill.setColorAt(1.0, QColor(125, 235, 255, 28));
        } else {
            fill.setColorAt(0.0, QColor(255, 255, 255, 42));
            fill.setColorAt(0.5, QColor(185, 255, 230, 12));
            fill.setColorAt(1.0, QColor(150, 220, 255, 22));
        }
    } else {
        if (emeraldTint) {
            fill.setColorAt(0.0, QColor(72, 225, 152, 128));
            fill.setColorAt(0.52, QColor(34, 178, 108, 92));
            fill.setColorAt(1.0, QColor(22, 138, 102, 118));
        } else {
            fill.setColorAt(0.0, QColor(255, 255, 255, 68));
            fill.setColorAt(0.5, QColor(185, 255, 228, 22));
            fill.setColorAt(1.0, QColor(145, 225, 255, 40));
        }
    }
    p.fillRect(rect, fill);

    // 2. Interactive cursor-reactive specular liquid caustic light
    if (hasCursor) {
        const QPointF clamped(qBound(rect.left(), cursorPos.x(), rect.right()),
                              qBound(rect.top(), cursorPos.y(), rect.bottom()));
        const qreal causticR = qMax(42.0, qMax(rect.width(), rect.height()) * 0.68);
        QRadialGradient caustic(clamped, causticR);
        if (emeraldTint) {
            caustic.setColorAt(0.0, QColor(225, 255, 240, subtleOverlay ? 72 : 95));
            caustic.setColorAt(0.45, QColor(115, 250, 190, subtleOverlay ? 28 : 42));
            caustic.setColorAt(1.0, QColor(115, 250, 190, 0));
        } else {
            caustic.setColorAt(0.0, QColor(255, 255, 255, subtleOverlay ? 66 : 86));
            caustic.setColorAt(0.45, QColor(175, 255, 232, subtleOverlay ? 24 : 34));
            caustic.setColorAt(1.0, QColor(145, 225, 255, 0));
        }
        p.fillRect(rect, caustic);
    }

    // 3. Soft top crescent specular sheen
    const qreal sheenH = qMin(rect.height() * 0.44, 22.0);
    if (sheenH >= 4.0) {
        QLinearGradient sheen(rect.topLeft(), QPointF(rect.left(), rect.top() + sheenH));
        sheen.setColorAt(0.0, QColor(255, 255, 255, subtleOverlay ? 36 : 52));
        sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(QRectF(rect.left(), rect.top(), rect.width(), sheenH), sheen);
    }

    p.setClipping(false);

    // 4. Diagonal refractive glass rim
    QLinearGradient rim(rect.topLeft(), rect.bottomRight());
    if (emeraldTint) {
        rim.setColorAt(0.0, QColor(230, 255, 242, 215));
        rim.setColorAt(0.45, QColor(125, 250, 192, 110));
        rim.setColorAt(1.0, QColor(145, 230, 255, 165));
    } else {
        rim.setColorAt(0.0, QColor(255, 255, 255, subtleOverlay ? 165 : 195));
        rim.setColorAt(0.48, QColor(180, 255, 228, subtleOverlay ? 45 : 60));
        rim.setColorAt(1.0, QColor(140, 215, 255, subtleOverlay ? 125 : 150));
    }
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(rim, 1.25));
    p.drawRoundedRect(rect.adjusted(0.6, 0.6, -0.6, -0.6), radius, radius);

    p.restore();
}

// Reusable spring-glide animation state for any liquid droplet controller.
struct GlideState {
    QVariantAnimation anim;
    QEasingCurve jelly{ QEasingCurve::OutBack };
    QRectF from;
    QRectF to;
    QRectF now;
    qreal fromAlpha = 0.0;
    qreal toAlpha = 0.0;
    qreal alpha = 0.0;
    QPointF cursorPos;
    bool hasCursor = false;

    explicit GlideState(QObject* parent, int durationMs = 240, qreal overshoot = 1.05) : anim(parent)
    {
        jelly.setOvershoot(overshoot);
        anim.setStartValue(0.0);
        anim.setEndValue(1.0);
        anim.setDuration(durationMs);
    }

    QRect startGlide(const QRectF& target, qreal targetAlpha, qreal maxTeleportDist = 340.0)
    {
        QRect dirty = now.toAlignedRect().adjusted(-4, -4, 4, 4);
        anim.stop();

        if (targetAlpha > 0.01 &&
            (alpha < 0.05 || now.isEmpty() || (target.center() - now.center()).manhattanLength() > maxTeleportDist)) {
            const qreal insetX = qMin(6.0, target.width() * 0.14);
            const qreal insetY = qMin(4.0, target.height() * 0.14);
            now = target.adjusted(insetX, insetY, -insetX, -insetY);
            alpha = 0.0;
        }

        from = now;
        to = target;
        fromAlpha = alpha;
        toAlpha = targetAlpha;
        anim.start();
        return dirty.united(now.toAlignedRect().adjusted(-4, -4, 4, 4));
    }

    QRect advance(qreal t)
    {
        const qreal lead = jelly.valueForProgress(t);
        const qreal trail = t * t * (3.0 - 2.0 * t);
        const QPointF d = to.center() - from.center();
        const bool vertical = qAbs(d.y()) > qAbs(d.x());
        auto mix = [](qreal a, qreal b, qreal k) { return a + (b - a) * k; };

        const QRectF old = now;
        now.setCoords(mix(from.left(), to.left(), !vertical && d.x() > 0.0 ? trail : lead),
                      mix(from.top(), to.top(), vertical && d.y() > 0.0 ? trail : lead),
                      mix(from.right(), to.right(), !vertical && d.x() < 0.0 ? trail : lead),
                      mix(from.bottom(), to.bottom(), vertical && d.y() < 0.0 ? trail : lead));
        alpha = mix(fromAlpha, toAlpha, trail);
        return old.united(now).toAlignedRect().adjusted(-4, -4, 4, 4);
    }
};

}  // namespace LiquidGlass

// 1. Gliding liquid glass droplet for QToolBar docks (top dock, right instance dock, bottom news pill).
class LiquidDroplet : public QObject {
   public:
    explicit LiquidDroplet(QWidget* bar) : QObject(bar), m_bar(bar), m_glide(this, 240, 1.05)
    {
        connect(&m_glide.anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            if (!m_bar) {
                return;
            }
            m_bar->update(m_glide.advance(v.toReal()));
        });
        for (QObject* child : bar->children()) {
            attachChild(child);
        }
        bar->installEventFilter(this);
    }

    void paint(QPainter& p) const
    {
        LiquidGlass::paintDroplet(p, m_glide.now, m_glide.alpha, 12.0, m_glide.cursorPos, m_glide.hasCursor, false, false);
    }

   protected:
    bool eventFilter(QObject* obj, QEvent* e) override
    {
        if (!m_bar) {
            return false;
        }
        const QEvent::Type et = e->type();

        if (obj == m_bar) {
            if (et == QEvent::ChildAdded) {
                attachChild(static_cast<QChildEvent*>(e)->child());
            } else if (et == QEvent::Leave || et == QEvent::Hide || et == QEvent::WindowDeactivate) {
                m_hoveredButton = nullptr;
                fadeOutNow();
            }
            return false;
        }

        auto* button = qobject_cast<QAbstractButton*>(obj);
        if (!button) {
            return false;
        }

        switch (et) {
            case QEvent::Enter: {
                if (!button->isEnabled()) {
                    m_hoveredButton = nullptr;
                    scheduleFadeCheck();
                    break;
                }
                m_hoveredButton = button;
                const auto* ee = static_cast<QEnterEvent*>(e);
                m_glide.cursorPos = button->mapTo(m_bar, ee->position().toPoint());
                m_glide.hasCursor = true;
                const QRectF target = buttonRect(button);
                m_bar->update(m_glide.startGlide(target, 1.0));
                break;
            }
            case QEvent::MouseMove: {
                if (button == m_hoveredButton && button->isEnabled() && m_glide.alpha > 0.05) {
                    const auto* me = static_cast<QMouseEvent*>(e);
                    const QPointF pt = button->mapTo(m_bar, me->position().toPoint());
                    if ((pt - m_glide.cursorPos).manhattanLength() >= 3.0) {
                        m_glide.cursorPos = pt;
                        m_glide.hasCursor = true;
                        m_bar->update(m_glide.now.toAlignedRect().adjusted(-4, -4, 4, 4));
                    }
                }
                break;
            }
            case QEvent::MouseButtonPress: {
                if (button->isEnabled()) {
                    m_hoveredButton = button;
                    const QRectF target = buttonRect(button).adjusted(2.5, 2.0, -2.5, -2.0);
                    m_bar->update(m_glide.startGlide(target, 1.0));
                }
                break;
            }
            case QEvent::MouseButtonRelease: {
                if (button->isEnabled() && button->underMouse()) {
                    m_hoveredButton = button;
                    m_bar->update(m_glide.startGlide(buttonRect(button), 1.0));
                } else {
                    scheduleFadeCheck();
                }
                break;
            }
            case QEvent::Leave: {
                if (m_hoveredButton == button) {
                    m_hoveredButton = nullptr;
                }
                scheduleFadeCheck();
                break;
            }
            case QEvent::EnabledChange:
            case QEvent::Hide: {
                if (m_hoveredButton == button && (!button->isEnabled() || button->isHidden())) {
                    m_hoveredButton = nullptr;
                    fadeOutNow();
                }
                break;
            }
            default:
                break;
        }
        return false;
    }

   private:
    void attachChild(QObject* child)
    {
        if (auto* btn = qobject_cast<QAbstractButton*>(child)) {
            if (btn->objectName() == QLatin1String("qt_toolbar_ext_button")) {
                return;
            }
            btn->setMouseTracking(true);
            btn->installEventFilter(this);
        }
    }

    QRectF buttonRect(QAbstractButton* btn) const
    {
        return QRectF(btn->geometry()).adjusted(-1.0, -1.0, 1.0, 1.0);
    }

    void scheduleFadeCheck()
    {
        if (m_fadeQueued) {
            return;
        }
        m_fadeQueued = true;
        QPointer<LiquidDroplet> self(this);
        QTimer::singleShot(0, this, [self]() {
            if (!self) {
                return;
            }
            self->m_fadeQueued = false;
            if (!self->m_hoveredButton || !self->m_hoveredButton->isEnabled() || !self->m_hoveredButton->underMouse()) {
                self->fadeOutNow();
            }
        });
    }

    void fadeOutNow()
    {
        if (!m_bar || (m_glide.alpha < 0.01 && m_glide.toAlpha < 0.01)) {
            return;
        }
        m_bar->update(m_glide.startGlide(m_glide.now, 0.0));
    }

    QPointer<QWidget> m_bar;
    QPointer<QAbstractButton> m_hoveredButton;
    LiquidGlass::GlideState m_glide;
    bool m_fadeQueued = false;
};

// 2. Gliding liquid glass droplet for ALL QMenu popups (Folders, Help, Accounts, Export, Context menus).
class LiquidMenuDroplet : public QObject {
   public:
    explicit LiquidMenuDroplet(QMenu* menu) : QObject(menu), m_menu(menu), m_glide(this, 190, 0.9)
    {
        menu->setMouseTracking(true);
        connect(&m_glide.anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            if (!m_menu) {
                return;
            }
            m_menu->update(m_glide.advance(v.toReal()));
        });
        menu->installEventFilter(this);
    }

    void paint(QPainter& p) const
    {
        LiquidGlass::paintDroplet(p, m_glide.now, m_glide.alpha, 8.0, m_glide.cursorPos, m_glide.hasCursor, true, false);
    }

   protected:
    bool eventFilter(QObject* obj, QEvent* e) override
    {
        if (obj != m_menu || !m_menu) {
            return false;
        }

        switch (e->type()) {
            case QEvent::MouseMove: {
                const auto* me = static_cast<QMouseEvent*>(e);
                const QPointF pt = me->position();
                const bool moved = (pt - m_glide.cursorPos).manhattanLength() >= 2.5;
                if (moved) {
                    m_glide.cursorPos = pt;
                    m_glide.hasCursor = true;
                }
                syncActiveAction(moved);
                break;
            }
            case QEvent::HoverMove: {
                const auto* he = static_cast<QHoverEvent*>(e);
                const QPointF pt = he->position();
                const bool moved = (pt - m_glide.cursorPos).manhattanLength() >= 2.5;
                if (moved) {
                    m_glide.cursorPos = pt;
                    m_glide.hasCursor = true;
                }
                syncActiveAction(moved);
                break;
            }
            case QEvent::KeyPress: {
                QPointer<LiquidMenuDroplet> self(this);
                QTimer::singleShot(0, this, [self]() {
                    if (self) {
                        self->m_glide.hasCursor = false;
                        self->syncActiveAction(false);
                    }
                });
                break;
            }
            case QEvent::Leave:
            case QEvent::Hide: {
                m_lastAction = nullptr;
                if (m_glide.alpha > 0.01 || m_glide.toAlpha > 0.01) {
                    m_menu->update(m_glide.startGlide(m_glide.now, 0.0));
                }
                break;
            }
            case QEvent::Show: {
                m_lastAction = nullptr;
                m_glide.alpha = 0.0;
                m_glide.toAlpha = 0.0;
                m_glide.now = QRectF();
                break;
            }
            default:
                break;
        }
        return false;
    }

   private:
    void syncActiveAction(bool cursorMoved)
    {
        if (!m_menu) {
            return;
        }
        QAction* act = m_menu->activeAction();
        if (act && act->isEnabled() && !act->isSeparator()) {
            const QRect raw = m_menu->actionGeometry(act);
            if (raw.width() > 4 && raw.height() > 4) {
                const QRectF target = QRectF(raw).adjusted(2.0, 1.0, -2.0, -1.0);
                if (act != m_lastAction || m_glide.toAlpha < 0.5) {
                    m_lastAction = act;
                    m_menu->update(m_glide.startGlide(target, 1.0, 260.0));
                } else if (cursorMoved && m_glide.alpha > 0.05) {
                    m_menu->update(m_glide.now.toAlignedRect().adjusted(-4, -4, 4, 4));
                }
                return;
            }
        }
        if (m_lastAction != nullptr || m_glide.toAlpha > 0.01) {
            m_lastAction = nullptr;
            m_menu->update(m_glide.startGlide(m_glide.now, 0.0));
        }
    }

    QPointer<QMenu> m_menu;
    QPointer<QAction> m_lastAction;
    LiquidGlass::GlideState m_glide;
};

// 3. Lightweight cursor-reactive liquid glass overlay for EVERY QPushButton / QToolButton in dialogs.
// Attached lazily on first hover so untouched buttons use 0 bytes and 0 CPU.
class LiquidButtonOverlay : public QWidget {
   public:
    explicit LiquidButtonOverlay(QAbstractButton* button)
        : QWidget(button), m_button(button), m_anim(this)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAutoFillBackground(false);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(button->rect());
        show();
        raise();

        button->setMouseTracking(true);
        button->installEventFilter(this);

        m_anim.setDuration(170);
        m_anim.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_alpha = v.toReal();
            update();
        });
    }

    void triggerEnter(const QPointF& localPos)
    {
        if (!m_button || !m_button->isEnabled()) {
            return;
        }
        m_cursorPos = localPos;
        m_hasCursor = true;
        m_pressed = false;
        animateTo(1.0);
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        if (m_alpha < 0.01 || !m_button || !m_button->isEnabled()) {
            return;
        }
        QPainter p(this);
        const qreal inset = m_pressed ? 2.0 : 0.5;
        const QRectF r = QRectF(rect()).adjusted(inset, inset, -inset, -inset);
        const bool isDefaultBtn = m_button->property("default").toBool();
        LiquidGlass::paintDroplet(p, r, m_alpha, 10.0, m_cursorPos, m_hasCursor, isDefaultBtn, true);
    }

    bool eventFilter(QObject* obj, QEvent* e) override
    {
        if (obj != m_button || !m_button) {
            return false;
        }

        switch (e->type()) {
            case QEvent::Resize:
                setGeometry(m_button->rect());
                break;
            case QEvent::Enter: {
                if (m_button->isEnabled()) {
                    const auto* ee = static_cast<QEnterEvent*>(e);
                    m_cursorPos = ee->position();
                    m_hasCursor = true;
                    m_pressed = false;
                    animateTo(1.0);
                }
                break;
            }
            case QEvent::MouseMove: {
                if (m_button->isEnabled() && m_alpha > 0.05) {
                    const auto* me = static_cast<QMouseEvent*>(e);
                    if ((me->position() - m_cursorPos).manhattanLength() >= 2.5) {
                        m_cursorPos = me->position();
                        m_hasCursor = true;
                        update();
                    }
                }
                break;
            }
            case QEvent::MouseButtonPress:
                if (m_button->isEnabled()) {
                    m_pressed = true;
                    update();
                }
                break;
            case QEvent::MouseButtonRelease:
                m_pressed = false;
                update();
                break;
            case QEvent::Leave:
            case QEvent::Hide:
            case QEvent::EnabledChange:
                m_pressed = false;
                animateTo(0.0);
                break;
            default:
                break;
        }
        return false;
    }

   private:
    void animateTo(qreal target)
    {
        if (qAbs(m_targetAlpha - target) < 0.01 && m_anim.state() == QAbstractAnimation::Running) {
            return;
        }
        m_targetAlpha = target;
        m_anim.stop();
        m_anim.setStartValue(m_alpha);
        m_anim.setEndValue(target);
        m_anim.start();
    }

    QPointer<QAbstractButton> m_button;
    QVariantAnimation m_anim;
    qreal m_alpha = 0.0;
    qreal m_targetAlpha = 0.0;
    QPointF m_cursorPos;
    bool m_hasCursor = false;
    bool m_pressed = false;
};

// 4. Gliding liquid glass overlay for ALL QTabBar widgets inside dialogs (Minecraft, Java, FTB tabs, etc.).
class LiquidTabBarOverlay : public QWidget {
   public:
    explicit LiquidTabBarOverlay(QTabBar* tabBar)
        : QWidget(tabBar), m_tabBar(tabBar), m_glide(this, 210, 0.95)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAutoFillBackground(false);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(tabBar->rect());
        show();
        raise();

        tabBar->setMouseTracking(true);
        tabBar->installEventFilter(this);

        connect(&m_glide.anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            update(m_glide.advance(v.toReal()));
        });
    }

    void trackAt(const QPointF& pos)
    {
        if (!m_tabBar) {
            return;
        }
        const int idx = m_tabBar->tabAt(pos.toPoint());
        if (idx >= 0 && m_tabBar->isTabEnabled(idx)) {
            const QRect r = m_tabBar->tabRect(idx);
            const QRectF target = QRectF(r).adjusted(0.0, 0.0, -4.0, -4.0);
            const bool moved = (pos - m_glide.cursorPos).manhattanLength() >= 2.5;
            if (moved) {
                m_glide.cursorPos = pos;
                m_glide.hasCursor = true;
            }
            if (idx != m_hoveredTab || m_glide.toAlpha < 0.5) {
                m_hoveredTab = idx;
                update(m_glide.startGlide(target, 1.0, 320.0));
            } else if (moved && m_glide.alpha > 0.05) {
                update(m_glide.now.toAlignedRect().adjusted(-4, -4, 4, 4));
            }
        } else if (m_hoveredTab >= 0 || m_glide.toAlpha > 0.01) {
            m_hoveredTab = -1;
            update(m_glide.startGlide(m_glide.now, 0.0));
        }
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        if (m_glide.alpha < 0.01) {
            return;
        }
        QPainter p(this);
        const bool isSelected = (m_tabBar && m_hoveredTab >= 0 && m_hoveredTab == m_tabBar->currentIndex());
        LiquidGlass::paintDroplet(p, m_glide.now, m_glide.alpha, 9.0, m_glide.cursorPos, m_glide.hasCursor, isSelected, true);
    }

    bool eventFilter(QObject* obj, QEvent* e) override
    {
        if (obj != m_tabBar || !m_tabBar) {
            return false;
        }
        switch (e->type()) {
            case QEvent::Resize:
                setGeometry(m_tabBar->rect());
                break;
            case QEvent::Enter:
                trackAt(static_cast<QEnterEvent*>(e)->position());
                break;
            case QEvent::MouseMove:
                trackAt(static_cast<QMouseEvent*>(e)->position());
                break;
            case QEvent::HoverMove:
                trackAt(static_cast<QHoverEvent*>(e)->position());
                break;
            case QEvent::Leave:
            case QEvent::Hide:
                m_hoveredTab = -1;
                if (m_glide.alpha > 0.01 || m_glide.toAlpha > 0.01) {
                    update(m_glide.startGlide(m_glide.now, 0.0));
                }
                break;
            default:
                break;
        }
        return false;
    }

   private:
    QPointer<QTabBar> m_tabBar;
    LiquidGlass::GlideState m_glide;
    int m_hoveredTab = -1;
};

// 5. Gliding liquid glass overlay for ALL QAbstractItemView lists, sidebars, tables, and home InstanceView cards.
class LiquidItemViewOverlay : public QWidget {
   public:
    explicit LiquidItemViewOverlay(QAbstractItemView* view, bool cardMode = false)
        : QWidget(view->viewport()),
          m_view(view),
          m_viewport(view->viewport()),
          m_glide(this, cardMode ? 230 : 195, cardMode ? 1.0 : 0.85),
          m_cardMode(cardMode)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAutoFillBackground(false);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(m_viewport->rect());
        show();
        raise();

        m_viewport->setMouseTracking(true);
        m_viewport->installEventFilter(this);

        connect(&m_glide.anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            update(m_glide.advance(v.toReal()));
        });

        auto clearOnScroll = [this]() {
            m_hoveredIndex = QPersistentModelIndex();
            if (m_glide.alpha > 0.01 || m_glide.toAlpha > 0.01) {
                m_glide.anim.stop();
                const QRect dirty = m_glide.now.toAlignedRect().adjusted(-4, -4, 4, 4);
                m_glide.alpha = 0.0;
                m_glide.toAlpha = 0.0;
                update(dirty);
            }
        };
        if (auto* vbar = view->verticalScrollBar()) {
            connect(vbar, &QScrollBar::valueChanged, this, clearOnScroll);
        }
        if (auto* hbar = view->horizontalScrollBar()) {
            connect(hbar, &QScrollBar::valueChanged, this, clearOnScroll);
        }
    }

    void trackAt(const QPointF& pos)
    {
        if (!m_view || !m_viewport) {
            return;
        }
        const QModelIndex idx = m_view->indexAt(pos.toPoint());
        if (idx.isValid() && (idx.flags() & Qt::ItemIsEnabled)) {
            QRect itemRect = m_view->visualRect(idx);
            if (itemRect.width() > 4 && itemRect.height() > 4) {
                QRectF target;
                const bool isRowView =
                    (!m_cardMode && (qobject_cast<QTreeView*>(m_view) != nullptr || qobject_cast<QTableView*>(m_view) != nullptr));
                if (m_cardMode) {
                    target = QRectF(itemRect).adjusted(2.0, 2.0, -2.0, -2.0);
                } else if (isRowView) {
                    target = QRectF(2.0, itemRect.top() + 1.0, qMax(8, m_viewport->width() - 4), itemRect.height() - 2.0);
                } else {
                    target = QRectF(itemRect).adjusted(1.0, 1.0, -1.0, -1.0);
                }

                const bool sameRow =
                    (m_hoveredIndex.isValid() && m_hoveredIndex.row() == idx.row() && m_hoveredIndex.parent() == idx.parent() &&
                     (m_cardMode || isRowView || m_hoveredIndex.column() == idx.column()));
                const bool moved = (pos - m_glide.cursorPos).manhattanLength() >= 3.0;
                if (moved) {
                    m_glide.cursorPos = pos;
                    m_glide.hasCursor = true;
                }

                if (!sameRow || m_glide.toAlpha < 0.5) {
                    m_hoveredIndex = idx;
                    update(m_glide.startGlide(target, 1.0, m_cardMode ? 420.0 : 280.0));
                } else if (moved && m_glide.alpha > 0.05) {
                    update(m_glide.now.toAlignedRect().adjusted(-4, -4, 4, 4));
                }
                return;
            }
        }

        if (m_hoveredIndex.isValid() || m_glide.toAlpha > 0.01) {
            m_hoveredIndex = QPersistentModelIndex();
            update(m_glide.startGlide(m_glide.now, 0.0));
        }
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        if (m_glide.alpha < 0.01) {
            return;
        }
        QPainter p(this);
        bool selected = false;
        if (m_view && m_view->selectionModel() && m_hoveredIndex.isValid()) {
            selected = m_view->selectionModel()->isSelected(m_hoveredIndex);
        }
        const qreal radius = m_cardMode ? 14.0 : 8.0;
        LiquidGlass::paintDroplet(p, m_glide.now, m_glide.alpha, radius, m_glide.cursorPos, m_glide.hasCursor, selected, true);
    }

    bool eventFilter(QObject* obj, QEvent* e) override
    {
        if (obj != m_viewport || !m_viewport) {
            return false;
        }
        switch (e->type()) {
            case QEvent::Resize:
                setGeometry(m_viewport->rect());
                break;
            case QEvent::Enter:
                trackAt(static_cast<QEnterEvent*>(e)->position());
                break;
            case QEvent::MouseMove:
                trackAt(static_cast<QMouseEvent*>(e)->position());
                break;
            case QEvent::Leave:
            case QEvent::Hide:
                m_hoveredIndex = QPersistentModelIndex();
                if (m_glide.alpha > 0.01 || m_glide.toAlpha > 0.01) {
                    update(m_glide.startGlide(m_glide.now, 0.0));
                }
                break;
            default:
                break;
        }
        return false;
    }

   private:
    QPointer<QAbstractItemView> m_view;
    QPointer<QWidget> m_viewport;
    QPersistentModelIndex m_hoveredIndex;
    LiquidGlass::GlideState m_glide;
    bool m_cardMode = false;
};
