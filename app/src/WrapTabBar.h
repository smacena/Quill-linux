// Barra de abas que quebra em várias linhas (Exibir > Barra de abas em várias linhas).
// Sem o modo ligado, comporta-se como o QTabBar comum.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QMouseEvent>
#include <QStyleOptionTab>
#include <QStylePainter>
#include <QTabBar>
#include <QTabWidget>

class WrapTabBar : public QTabBar {
public:
    explicit WrapTabBar(QWidget* parent = nullptr) : QTabBar(parent) {}

    bool multiLine() const { return multi_; }
    void setMultiLine(bool on) {
        if (multi_ == on) return;
        multi_ = on;
        if (on) {
            wasClosable_ = tabsClosable();
            wasMovable_ = isMovable();
            setTabsClosable(false);  // o botão de fechar é desenhado aqui
            setMovable(false);
            setUsesScrollButtons(false);
        } else {
            setTabsClosable(wasClosable_);
            setMovable(wasMovable_);
            setUsesScrollButtons(true);
        }
        relayout();
    }

    // Em vez de tabAt/tabRect do QTabBar, que não conhecem as linhas.
    int indexAt(const QPoint& p) const {
        if (!multi_) return tabAt(p);
        for (int i = 0; i < count(); ++i) if (rects_.value(i).contains(p)) return i;
        return -1;
    }
    QRect rectOf(int i) const { return multi_ ? rects_.value(i) : tabRect(i); }

    QSize sizeHint() const override {
        if (!multi_) return QTabBar::sizeHint();
        return QSize(QTabBar::sizeHint().width(), rows_ * rowHeight());
    }
    QSize minimumSizeHint() const override {
        if (!multi_) return QTabBar::minimumSizeHint();
        return QSize(100, rows_ * rowHeight());
    }

protected:
    void resizeEvent(QResizeEvent* e) override {
        QTabBar::resizeEvent(e);
        if (multi_) relayout();
    }
    void tabInserted(int i) override { QTabBar::tabInserted(i); if (multi_) relayout(); }
    void tabRemoved(int i) override { QTabBar::tabRemoved(i); if (multi_) relayout(); }
    void tabLayoutChange() override { QTabBar::tabLayoutChange(); if (multi_) relayout(); }

    void paintEvent(QPaintEvent* e) override {
        if (!multi_) {
            QTabBar::paintEvent(e);
            return;
        }
        QStylePainter p(this);
        for (int i = 0; i < count(); ++i) {
            QStyleOptionTab opt;
            initStyleOption(&opt, i);
            opt.rect = rects_.value(i);
            opt.shape = QTabBar::RoundedNorth;
            if (i == currentIndex()) opt.state |= QStyle::State_Selected;
            p.drawControl(QStyle::CE_TabBarTab, opt);
            if (tabsClosableWanted_) {
                const QRect r = rects_.value(i);
                p.drawText(QRect(r.right() - 18, r.top(), 16, r.height()), Qt::AlignCenter, QStringLiteral("×"));
            }
        }
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (!multi_) {
            QTabBar::mousePressEvent(e);
            return;
        }
        const int i = indexAt(e->position().toPoint());
        if (i < 0) return;
        if (e->button() == Qt::LeftButton) {
            if (tabsClosableWanted_ && rects_.value(i).right() - e->position().x() < 20) emit tabCloseRequested(i);
            else setCurrentIndex(i);
        } else if (e->button() == Qt::MiddleButton) {
            emit tabCloseRequested(i);
        }
    }
    void mouseMoveEvent(QMouseEvent* e) override { if (!multi_) QTabBar::mouseMoveEvent(e); }
    void mouseReleaseEvent(QMouseEvent* e) override { if (!multi_) QTabBar::mouseReleaseEvent(e); }

private:
    int rowHeight() const { return fontMetrics().height() + 14; }
    void relayout() {
        rects_.clear();
        int x = 0, row = 0;
        const int w = qMax(100, width());
        for (int i = 0; i < count(); ++i) {
            const int tw = fontMetrics().horizontalAdvance(tabText(i)) + 34 + (tabIcon(i).isNull() ? 0 : 20);
            if (x + tw > w && x > 0) {
                x = 0;
                ++row;
            }
            rects_.insert(i, QRect(x, row * rowHeight(), tw, rowHeight()));
            x += tw;
        }
        rows_ = row + 1;
        tabsClosableWanted_ = wasClosable_;
        updateGeometry();
        update();
    }

    bool multi_ = false;
    bool wasClosable_ = true;
    bool wasMovable_ = true;
    bool tabsClosableWanted_ = true;
    int rows_ = 1;
    QHash<int, QRect> rects_;
};

class WrapTabWidget : public QTabWidget {
public:
    explicit WrapTabWidget(QWidget* parent = nullptr) : QTabWidget(parent) { setTabBar(new WrapTabBar(this)); }
    WrapTabBar* wrapBar() const { return static_cast<WrapTabBar*>(tabBar()); }
    void setClosableWanted(bool on) { setTabsClosable(on); }
};
