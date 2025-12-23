#ifndef ELAZYLISTVIEW_H
#define ELAZYLISTVIEW_H

#include "elazyitem.h"
#include <QAbstractScrollArea>
#include <QTimer>
#include <QPainter>
#include <memory>
#include <deque>
#include <vector>
#include <QRectF>

class ELazyListView : public QAbstractScrollArea
{
    Q_OBJECT

public:
    explicit ELazyListView(QWidget *parent = nullptr);
    ~ELazyListView() override = default;

    int maxItemCount = 300;
    int preloadBuffer = 800;

    void setHasMoreTop(bool hasMore);
    void setHasMoreBottom(bool hasMore);

    void notifyLoadFinished(bool top, bool hasMore);

    void prependItems(const std::vector<std::shared_ptr<ELazyItem>> &newItems);
    void appendItems(const std::vector<std::shared_ptr<ELazyItem>> &newItems);

    void forceScrollToBottom();
    void clear();
    void relayoutItems();

signals:
    void requestPrepend(qint64 firstId);
    void requestAppend(qint64 lastId);
    void itemClicked(qint64 id);

protected:
    void keyPressEvent(QKeyEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void scrollContentsBy(int dx, int dy) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onVelocityScrollDrive();
    void checkPreload(int val);

private:
    std::deque<std::shared_ptr<ELazyItem>> m_items;
    int m_totalHeight = 0;
    ELazyItem *m_hoveredItem = nullptr;

    QTimer *m_scrollDriver = nullptr;
    bool m_isScrollBarPressed = false;
    bool m_inVelocityMode = false;
    qreal m_wheelPixelAccum = 0.0;
    bool m_userInteracted = false;

    bool m_preloadTopArmed = true;
    bool m_preloadBottomArmed = true;
    bool m_hasMoreTop = true;
    bool m_hasMoreBottom = true;

    bool m_suppressPreload = false;
    struct PreloadGuard
    {
        ELazyListView *v;
        explicit PreloadGuard(ELazyListView *vv);
        ~PreloadGuard();
    };

    int getValidWidth() const;
    bool canPreload() const;
    bool handleWheelScroll(QWheelEvent *e);
    void resetHoverState();
    void updateScrollBars();
    void pruneTop(int count);
    void pruneBottom(int count);
};

#endif
