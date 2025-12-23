#include "elazylistview.h"
#include <QScrollBar>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QStyleOptionSlider>
#include <QScroller>
#include <QScrollerProperties>
#include <QStyle>
#include <QPalette>
#include <cmath>
#include <algorithm>

ELazyListView::PreloadGuard::PreloadGuard(ELazyListView *vv) : v(vv)
{
    v->m_suppressPreload = true;
}

ELazyListView::PreloadGuard::~PreloadGuard()
{
    v->m_suppressPreload = false;
}

ELazyListView::ELazyListView(QWidget *parent) : QAbstractScrollArea(parent)
{
    viewport()->setAutoFillBackground(false);
    viewport()->setMouseTracking(true);
    viewport()->setAttribute(Qt::WA_AcceptTouchEvents, true);

    setFocusPolicy(Qt::StrongFocus);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    verticalScrollBar()->setSingleStep(1);

    QScroller::grabGesture(viewport(), QScroller::TouchGesture);
    QScrollerProperties props = QScroller::scroller(viewport())->scrollerProperties();
    props.setScrollMetric(QScrollerProperties::DecelerationFactor, 0.5);
    props.setScrollMetric(QScrollerProperties::MaximumVelocity, 0.8);
    QScroller::scroller(viewport())->setScrollerProperties(props);

    verticalScrollBar()->installEventFilter(this);

    m_scrollDriver = new QTimer(this);
    m_scrollDriver->setInterval(16);
    connect(m_scrollDriver, &QTimer::timeout, this, &ELazyListView::onVelocityScrollDrive);

    connect(verticalScrollBar(), &QScrollBar::valueChanged, this, &ELazyListView::checkPreload);
}

void ELazyListView::setHasMoreTop(bool hasMore)
{
    m_hasMoreTop = hasMore;
    if (!hasMore)
        m_preloadTopArmed = false;
    else
        m_preloadTopArmed = true;
}

void ELazyListView::setHasMoreBottom(bool hasMore)
{
    m_hasMoreBottom = hasMore;
    if (!hasMore)
        m_preloadBottomArmed = false;
    else
        m_preloadBottomArmed = true;
}

void ELazyListView::notifyLoadFinished(bool top, bool hasMore)
{
    if (top)
        setHasMoreTop(hasMore);
    else
        setHasMoreBottom(hasMore);

    if (hasMore)
    {
        if (top)
            m_preloadTopArmed = true;
        else
            m_preloadBottomArmed = true;
    }
}

void ELazyListView::prependItems(const std::vector<std::shared_ptr<ELazyItem>> &newItems)
{
    if (newItems.empty())
        return;
    resetHoverState();

    int addedH = 0;
    int w = getValidWidth();

    for (auto it = newItems.rbegin(); it != newItems.rend(); ++it)
    {
        (*it)->layout(w);
        addedH += (*it)->height;
    }

    for (auto &item : m_items)
        item->y += addedH;

    int curY = 0;
    for (const auto &item : newItems)
    {
        item->y = curY;
        curY += item->height;
    }

    m_items.insert(m_items.begin(), newItems.begin(), newItems.end());
    m_totalHeight += addedH;

    updateScrollBars();

    {
        PreloadGuard g(this);
        verticalScrollBar()->setValue(verticalScrollBar()->value() + addedH);
    }

    if (m_hasMoreTop)
        m_preloadTopArmed = true;

    if ((int)m_items.size() > maxItemCount)
    {
        pruneBottom((int)m_items.size() - maxItemCount);
    }
    viewport()->update();
}

void ELazyListView::appendItems(const std::vector<std::shared_ptr<ELazyItem>> &newItems)
{
    if (newItems.empty())
        return;
    resetHoverState();

    int w = getValidWidth();
    int startY = m_totalHeight;

    bool stickToBottom = (verticalScrollBar()->value() >= verticalScrollBar()->maximum() - 10);
    bool userIsInteracting = m_isScrollBarPressed;

    for (const auto &item : newItems)
    {
        item->layout(w);
        item->y = startY;
        startY += item->height;
        m_items.push_back(item);
    }

    m_totalHeight = startY;
    updateScrollBars();

    if (stickToBottom && !userIsInteracting)
    {
        PreloadGuard g(this);
        verticalScrollBar()->setValue(verticalScrollBar()->maximum());
    }

    if (m_hasMoreBottom)
        m_preloadBottomArmed = true;

    if ((int)m_items.size() > maxItemCount)
    {
        pruneTop((int)m_items.size() - maxItemCount);
    }
    viewport()->update();
}

void ELazyListView::forceScrollToBottom()
{
    updateScrollBars();
    PreloadGuard g(this);
    verticalScrollBar()->setValue(verticalScrollBar()->maximum());
}

void ELazyListView::clear()
{
    resetHoverState();
    m_items.clear();
    m_totalHeight = 0;
    updateScrollBars();
    viewport()->update();
}

int ELazyListView::getValidWidth() const
{
    int w = viewport()->width();
    return (w > 0) ? w : 400;
}

bool ELazyListView::canPreload() const
{
    return verticalScrollBar()->maximum() > 0;
}

void ELazyListView::keyPressEvent(QKeyEvent *e)
{
    if (e->key() == Qt::Key_Down || e->key() == Qt::Key_Up)
    {
        m_userInteracted = true;
        const int step = 60;
        auto *bar = verticalScrollBar();
        const int oldVal = bar->value();
        const int delta = (e->key() == Qt::Key_Down) ? step : -step;
        bar->setValue(oldVal + delta);
        const int curVal = bar->value();
        if (curVal == oldVal)
        {
            checkPreload(curVal);
        }
        e->accept();
        return;
    }
    switch (e->key())
    {
    case Qt::Key_PageDown:
    case Qt::Key_PageUp:
    case Qt::Key_End:
    case Qt::Key_Home:
    case Qt::Key_Space:
        m_userInteracted = true;
        break;
    default:
        break;
    }
    QAbstractScrollArea::keyPressEvent(e);
}

bool ELazyListView::handleWheelScroll(QWheelEvent *e)
{
    if (m_items.empty())
    {
        e->accept();
        return true;
    }
    if (!canPreload())
    {
        e->accept();
        return true;
    }

    m_userInteracted = true;

    const qreal pixelsPerStep = 60.0;
    const qreal angleStep = 120.0;

    qreal addPx = 0.0;
    if (!e->pixelDelta().isNull())
    {
        addPx = -e->pixelDelta().y();
    }
    else if (!e->angleDelta().isNull())
    {
        addPx = -(e->angleDelta().y() / angleStep) * pixelsPerStep;
    }

    const int oldVal = verticalScrollBar()->value();

    m_wheelPixelAccum += addPx;
    const int apply = (int)std::trunc(m_wheelPixelAccum);
    if (apply != 0)
    {
        verticalScrollBar()->setValue(oldVal + apply);
        m_wheelPixelAccum -= apply;
    }

    const int curVal = verticalScrollBar()->value();
    if (curVal == oldVal)
    {
        checkPreload(curVal);
    }

    e->accept();
    return true;
}

bool ELazyListView::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == verticalScrollBar())
    {
        if (event->type() == QEvent::Wheel)
        {
            return handleWheelScroll(static_cast<QWheelEvent *>(event));
        }

        if (event->type() == QEvent::MouseButtonPress)
        {
            m_userInteracted = true;
            m_isScrollBarPressed = true;
            m_scrollDriver->start();
        }
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            m_isScrollBarPressed = false;
            m_inVelocityMode = false;
            m_scrollDriver->stop();
        }
        else if (event->type() == QEvent::MouseMove)
        {
            if (m_isScrollBarPressed && m_inVelocityMode)
                return true;
        }
    }
    return QAbstractScrollArea::eventFilter(obj, event);
}

void ELazyListView::onVelocityScrollDrive()
{
    if (!m_isScrollBarPressed)
        return;
    if (!canPreload())
        return;

    m_userInteracted = true;

    QScrollBar *sb = verticalScrollBar();
    QPoint mousePos = sb->mapFromGlobal(QCursor::pos());

    QStyleOptionSlider opt;
    opt.initFrom(sb);
    opt.subControls = QStyle::SC_None;
    opt.activeSubControls = QStyle::SC_None;
    opt.orientation = Qt::Vertical;
    opt.minimum = sb->minimum();
    opt.maximum = sb->maximum();
    opt.sliderPosition = sb->sliderPosition();
    opt.sliderValue = sb->value();
    opt.singleStep = sb->singleStep();
    opt.pageStep = sb->pageStep();

    QRect sliderRect = sb->style()->subControlRect(QStyle::CC_ScrollBar, &opt, QStyle::SC_ScrollBarSlider, sb);

    int delta = 0;
    if (mousePos.y() < sliderRect.top())
        delta = mousePos.y() - sliderRect.top();
    else if (mousePos.y() > sliderRect.bottom())
        delta = mousePos.y() - sliderRect.bottom();

    if (delta != 0)
    {
        m_inVelocityMode = true;
        double speedFactor = 0.2;
        int step = static_cast<int>(delta * speedFactor);
        if (step == 0)
            step = (delta > 0) ? 1 : -1;
        sb->setValue(sb->value() + step);
    }
    else
    {
        m_inVelocityMode = false;
    }
}

void ELazyListView::checkPreload(int val)
{
    if (m_items.empty())
        return;
    if (!canPreload())
    {
        m_preloadTopArmed = true;
        m_preloadBottomArmed = true;
        return;
    }

    const int max = verticalScrollBar()->maximum();

    if (val >= preloadBuffer)
        m_preloadTopArmed = true;
    if (val <= max - preloadBuffer)
        m_preloadBottomArmed = true;

    if (m_suppressPreload)
        return;
    if (!m_userInteracted)
        return;

    if (m_hasMoreTop && val < preloadBuffer && m_preloadTopArmed)
    {
        m_preloadTopArmed = false;
        emit requestPrepend(m_items.front()->id);
    }

    if (m_hasMoreBottom && val > max - preloadBuffer && m_preloadBottomArmed)
    {
        m_preloadBottomArmed = false;
        emit requestAppend(m_items.back()->id);
    }
}

void ELazyListView::wheelEvent(QWheelEvent *e)
{
    handleWheelScroll(e);
}

void ELazyListView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter p(viewport());
    p.setRenderHint(QPainter::Antialiasing, true);
    p.fillRect(viewport()->rect(), palette().color(QPalette::Base));
    if (m_items.empty())
        return;

    int scrollY = verticalScrollBar()->value();
    int viewH = viewport()->height();
    int viewBottom = scrollY + viewH;
    int width = viewport()->width();

    auto it = std::lower_bound(m_items.begin(), m_items.end(), scrollY,
                               [](const std::shared_ptr<ELazyItem> &item, int val)
                               {
                                   return (item->y + item->height) < val;
                               });

    p.setClipRect(0, 0, width, viewH);
    for (; it != m_items.end(); ++it)
    {
        auto &item = *it;
        if (item->y > viewBottom)
            break;

        int drawY = item->y - scrollY;
        p.save();
        item->paint(&p, drawY, width);
        p.restore();
    }
}

void ELazyListView::resizeEvent(QResizeEvent *event)
{
    if (m_items.empty())
    {
        QAbstractScrollArea::resizeEvent(event);
        return;
    }
    resetHoverState();

    qint64 anchorId = -1;
    int anchorOffset = 0;
    int scrollY = verticalScrollBar()->value();

    auto it = std::lower_bound(m_items.begin(), m_items.end(), scrollY,
                               [](const std::shared_ptr<ELazyItem> &item, int val)
                               {
                                   return (item->y + item->height) <= val;
                               });

    if (it != m_items.end())
    {
        anchorId = (*it)->id;
        anchorOffset = (*it)->y - scrollY;
    }

    int w = getValidWidth();
    int currentY = 0;
    ELazyItem *anchorItem = nullptr;

    for (auto &item : m_items)
    {
        item->layout(w);
        item->y = currentY;
        currentY += item->height;
        if (item->id == anchorId)
            anchorItem = item.get();
    }

    m_totalHeight = currentY;
    updateScrollBars();

    if (anchorItem)
    {
        PreloadGuard g(this);
        verticalScrollBar()->setValue(anchorItem->y - anchorOffset);
    }

    QAbstractScrollArea::resizeEvent(event);
}

void ELazyListView::mouseMoveEvent(QMouseEvent *e)
{
    int scrollY = verticalScrollBar()->value();
    int mouseY = e->pos().y() + scrollY;
    int mouseX = e->pos().x();
    ELazyItem *newItem = nullptr;

    if (!m_items.empty())
    {
        auto it = std::lower_bound(m_items.begin(), m_items.end(), mouseY,
                                   [](const std::shared_ptr<ELazyItem> &item, int val)
                                   {
                                       return (item->y + item->height) <= val;
                                   });
        if (it != m_items.end())
        {
            auto &item = *it;
            if (mouseY >= item->y)
            {
                QPointF relativePos(mouseX, mouseY - item->y);
                if (item->hitRect.contains(relativePos))
                    newItem = item.get();
            }
        }
    }

    if (newItem != m_hoveredItem)
    {
        if (m_hoveredItem)
            m_hoveredItem->isHovered = false;
        if (newItem)
            newItem->isHovered = true;
        m_hoveredItem = newItem;
        viewport()->update();
    }
}

void ELazyListView::mousePressEvent(QMouseEvent *e)
{
    if (e->button() != Qt::LeftButton)
        return;
    if (m_hoveredItem)
    {
        int scrollY = verticalScrollBar()->value();
        QPointF localPos(e->pos().x(), e->pos().y() + scrollY - m_hoveredItem->y);
        m_hoveredItem->onClick(localPos.toPoint());
        emit itemClicked(m_hoveredItem->id);
    }
}

void ELazyListView::leaveEvent(QEvent *)
{
    resetHoverState();
    viewport()->update();
}

void ELazyListView::scrollContentsBy(int dx, int dy)
{
    QAbstractScrollArea::scrollContentsBy(dx, dy);
    viewport()->update();

    if (m_items.empty())
        return;
    if (!canPreload())
        return;

    if (!m_suppressPreload && dy != 0)
        m_userInteracted = true;

    checkPreload(verticalScrollBar()->value());
    Q_UNUSED(dx);
}

void ELazyListView::resetHoverState()
{
    if (m_hoveredItem)
    {
        m_hoveredItem->isHovered = false;
        m_hoveredItem = nullptr;
    }
}

void ELazyListView::updateScrollBars()
{
    const int max = std::max(0, m_totalHeight - viewport()->height());

    PreloadGuard g(this);
    verticalScrollBar()->setRange(0, max);
    verticalScrollBar()->setPageStep(viewport()->height());

    int v = verticalScrollBar()->value();
    if (v > max)
        verticalScrollBar()->setValue(max);
    else if (v < 0)
        verticalScrollBar()->setValue(0);

    if (max <= 0)
    {
        m_preloadTopArmed = true;
        m_preloadBottomArmed = true;
    }
}

void ELazyListView::relayoutItems()
{
    if (m_items.empty())
    {
        m_totalHeight = 0;
        updateScrollBars();
        viewport()->update();
        return;
    }

    resetHoverState();

    int w = getValidWidth();
    int currentY = 0;
    for (auto &item : m_items)
    {
        item->layout(w);
        item->y = currentY;
        currentY += item->height;
    }

    m_totalHeight = currentY;
    updateScrollBars();
    viewport()->update();
}

void ELazyListView::pruneTop(int count)
{
    if (count <= 0)
        return;
    resetHoverState();

    int oldScrollVal = verticalScrollBar()->value();

    int removedH = 0;
    for (int i = 0; i < count; ++i)
        removedH += m_items[i]->height;

    m_items.erase(m_items.begin(), m_items.begin() + count);
    for (auto &item : m_items)
        item->y -= removedH;

    m_totalHeight -= removedH;
    updateScrollBars();

    PreloadGuard g(this);
    verticalScrollBar()->setValue(oldScrollVal - removedH);
}

void ELazyListView::pruneBottom(int count)
{
    if (count <= 0)
        return;
    resetHoverState();

    int removedH = 0;
    for (int i = 0; i < count; ++i)
        removedH += m_items.back()->height;

    m_items.erase(m_items.end() - count, m_items.end());
    m_totalHeight -= removedH;

    updateScrollBars();
}
