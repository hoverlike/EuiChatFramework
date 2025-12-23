#include "eim_lazy_list_view.h"

#include "../../eui/estyle.h"

#include <QApplication>
#include <QClipboard>
#include <QFrame>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <limits>

struct EIMLazyListView::ListItem final : public ELazyItem
{
	explicit ListItem(std::unique_ptr<EElement> element, quint64 itemId, EIMLazyListView *owner)
		: m_element(std::move(element)), m_owner(owner)
	{
		id = static_cast<qint64>(itemId);
	}

	EElement *element() const
	{
		return m_element.get();
	}

	QRect contentRect() const
	{
		return m_contentRect;
	}

	bool selected() const
	{
		return m_selected;
	}

	void setSelected(bool selected)
	{
		m_selected = selected;
	}

	void doLayout(int width) override
	{
		if (!m_element)
		{
			height = 0;
			m_contentRect = QRect();
			hitRect = QRectF();
			return;
		}

		const auto gutter = m_owner ? m_owner->selectionGutterWidth() : 0;
		const auto paddingX = EStyle::ConvertScale(24);
		const auto gapY = EStyle::ConvertScale(14);
		const auto topPad = gapY / 2;
		const auto bottomPad = gapY - topPad;
		const auto ratio = m_owner ? m_owner->maxItemWidthRatio() : 0.72;

		const auto availableWidth = std::max(1, width - gutter);
		const auto maxItemWidth = std::max(1, int(availableWidth * ratio) - paddingX * 2);
		m_element->setLayoutWidth(maxItemWidth);
		const auto itemSize = m_element->sizeHintForWidth(maxItemWidth);
		const auto contentWidth = std::max(1, std::min(itemSize.width(), maxItemWidth));
		const auto contentHeight = std::max(1, itemSize.height());

		auto x = paddingX + gutter;
		switch (m_element->layoutAlignment())
		{
		case EElement::Alignment::Right:
			x = std::max(paddingX + gutter, width - paddingX - contentWidth);
			break;
		case EElement::Alignment::Center:
			x = std::max(paddingX + gutter, (width - contentWidth) / 2);
			break;
		case EElement::Alignment::Left:
			break;
		}

		m_contentRect = QRect(x, topPad, contentWidth, contentHeight);
		height = topPad + contentHeight + bottomPad;
		hitRect = QRectF(0, 0, width, height);
	}

	void paint(QPainter *p, int top, int width) override
	{
		Q_UNUSED(width);
		if (!p || !m_element)
		{
			return;
		}
		const auto dpr = p->device() ? p->device()->devicePixelRatioF() : 1.0;
		m_element->draw(p, m_contentRect.translated(0, top), dpr);

		if (!m_owner || !m_owner->selectionMode())
		{
			return;
		}

		const auto checkSize = EStyle::ConvertScale(16);
		const auto checkPad = EStyle::ConvertScale(6);
		const auto checkX = EStyle::ConvertScale(12);
		const auto checkY = top + checkPad;
		const auto checkRect = QRect(checkX, checkY, checkSize, checkSize);

		p->save();
		p->setRenderHint(QPainter::Antialiasing, true);
		p->setPen(QPen(QColor(0xC9, 0xD3, 0xDF), EStyle::ConvertScale(2)));
		p->setBrush(QColor(0xFF, 0xFF, 0xFF));
		p->drawEllipse(checkRect);

		if (m_selected)
		{
			p->setPen(Qt::NoPen);
			p->setBrush(QColor(0xFF, 0x7A, 0x59));
			p->drawEllipse(checkRect);
			p->setPen(QPen(Qt::white, EStyle::ConvertScale(2)));
			const auto left = checkRect.left() + EStyle::ConvertScale(4);
			const auto midY = checkRect.center().y() + EStyle::ConvertScale(1);
			p->drawLine(left, midY, checkRect.center().x(), checkRect.bottom() - EStyle::ConvertScale(3));
			p->drawLine(checkRect.center().x(), checkRect.bottom() - EStyle::ConvertScale(3),
						checkRect.right() - EStyle::ConvertScale(3), checkRect.top() + EStyle::ConvertScale(3));
		}
		p->restore();
	}

private:
	std::unique_ptr<EElement> m_element;
	EIMLazyListView *m_owner = nullptr;
	QRect m_contentRect;
	bool m_selected = false;
};

EIMLazyListView::EIMLazyListView(QWidget *parent)
	: ELazyListView(parent)
{
	setFrameShape(QFrame::NoFrame);
	setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	maxItemCount = std::numeric_limits<int>::max();
}

void EIMLazyListView::addItem(std::unique_ptr<EElement> item, quint64 id)
{
	ItemPayload payload;
	payload.element = std::move(item);
	payload.id = id;
	auto items = std::vector<ItemPayload>();
	items.push_back(std::move(payload));
	appendItems(std::move(items), false);
}

void EIMLazyListView::appendItems(std::vector<ItemPayload> items, bool scrollToBottom)
{
	if (items.empty())
	{
		return;
	}

	auto listItems = std::vector<std::shared_ptr<ListItem>>();
	listItems.reserve(items.size());
	for (auto &payload : items)
	{
		if (!payload.element)
		{
			continue;
		}
		listItems.push_back(std::make_shared<ListItem>(std::move(payload.element), payload.id, this));
	}
	if (listItems.empty())
	{
		return;
	}

	if (m_batchDepth > 0)
	{
		m_pendingItems.insert(m_pendingItems.end(), listItems.begin(), listItems.end());
		return;
	}

	m_items.insert(m_items.end(), listItems.begin(), listItems.end());
	appendItemsInternal(listItems, scrollToBottom);
}

void EIMLazyListView::prependItems(std::vector<ItemPayload> items)
{
	if (items.empty())
	{
		return;
	}

	auto listItems = std::vector<std::shared_ptr<ListItem>>();
	listItems.reserve(items.size());
	for (auto &payload : items)
	{
		if (!payload.element)
		{
			continue;
		}
		listItems.push_back(std::make_shared<ListItem>(std::move(payload.element), payload.id, this));
	}
	if (listItems.empty())
	{
		return;
	}

	m_items.insert(m_items.begin(), listItems.begin(), listItems.end());

	auto baseItems = std::vector<std::shared_ptr<ELazyItem>>();
	baseItems.reserve(listItems.size());
	for (const auto &item : listItems)
	{
		baseItems.push_back(item);
	}
	ELazyListView::prependItems(baseItems);
}

void EIMLazyListView::clearItems()
{
	m_pendingItems.clear();
	m_items.clear();
	clearTextSelection();
	ELazyListView::clear();
	notifySelectionChanged();
}

void EIMLazyListView::beginBatch()
{
	++m_batchDepth;
}

void EIMLazyListView::endBatch(bool scrollToBottom)
{
	if (m_batchDepth <= 0)
	{
		return;
	}
	--m_batchDepth;
	if (m_batchDepth > 0)
	{
		return;
	}
	if (m_pendingItems.empty())
	{
		if (scrollToBottom)
		{
			forceScrollToBottom();
		}
		return;
	}
	m_items.insert(m_items.end(), m_pendingItems.begin(), m_pendingItems.end());
	appendItemsInternal(m_pendingItems, scrollToBottom);
	m_pendingItems.clear();
}

void EIMLazyListView::refreshLayout()
{
	for (const auto &item : m_items)
	{
		if (item)
		{
			item->invalidateLayout();
		}
	}
	relayoutItems();
}

void EIMLazyListView::setSelectionMode(bool enabled)
{
	if (m_selectionMode == enabled)
	{
		return;
	}
	m_selectionMode = enabled;
	clearSelection();
	clearTextSelection();
	refreshLayout();
}

bool EIMLazyListView::selectionMode() const
{
	return m_selectionMode;
}

int EIMLazyListView::selectedCount() const
{
	auto count = 0;
	for (const auto &item : m_items)
	{
		if (item && item->selected())
		{
			++count;
		}
	}
	return count;
}

std::vector<EElement *> EIMLazyListView::selectedItems() const
{
	auto result = std::vector<EElement *>();
	for (const auto &item : m_items)
	{
		if (item && item->selected() && item->element())
		{
			result.push_back(item->element());
		}
	}
	return result;
}

void EIMLazyListView::clearSelection()
{
	for (const auto &item : m_items)
	{
		if (item)
		{
			item->setSelected(false);
		}
	}
	notifySelectionChanged();
	viewport()->update();
}

void EIMLazyListView::removeSelectedItems()
{
	if (m_items.empty())
	{
		return;
	}
	auto remaining = std::vector<std::shared_ptr<ListItem>>();
	remaining.reserve(m_items.size());
	for (const auto &item : m_items)
	{
		if (item && !item->selected())
		{
			remaining.push_back(item);
		}
	}
	if (remaining.size() == m_items.size())
	{
		return;
	}
	m_items.swap(remaining);
	clearTextSelection();
	ELazyListView::clear();
	if (!m_items.empty())
	{
		appendItemsInternal(m_items, false);
	}
	notifySelectionChanged();
}

void EIMLazyListView::setMaxItemWidthRatio(double ratio)
{
	if (ratio < 0.2)
	{
		ratio = 0.2;
	}
	else if (ratio > 1.0)
	{
		ratio = 1.0;
	}
	if (std::abs(m_maxItemWidthRatio - ratio) < 0.0001)
	{
		return;
	}
	m_maxItemWidthRatio = ratio;
	refreshLayout();
}

void EIMLazyListView::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton)
	{
		ELazyListView::mousePressEvent(event);
		return;
	}

	const auto scrollY = verticalScrollBar()->value();
	const auto contentY = event->pos().y() + scrollY;
	const auto idx = indexAtContentY(contentY);

	if (m_selectionMode)
	{
		if (event->pos().x() <= selectionGutterWidth() && idx >= 0 && idx < int(m_items.size()))
		{
			auto &item = m_items[idx];
			if (item)
			{
				item->setSelected(!item->selected());
				notifySelectionChanged();
				viewport()->update();
			}
		}
		return;
	}

	if (idx < 0 || idx >= int(m_items.size()))
	{
		clearTextSelection();
		return;
	}
	const auto &item = m_items[idx];
	if (!item || !item->element())
	{
		clearTextSelection();
		return;
	}
	const auto rect = item->contentRect();
	auto local = event->pos();
	local.ry() += scrollY - item->y;
	local -= rect.topLeft();
	const auto hit = item->element()->hitTestSelectionPosition(local);
	if (hit < 0)
	{
		clearTextSelection();
		return;
	}
	m_textSelecting = true;
	m_textAnchorIndex = idx;
	m_textAnchorPos = hit;
	m_textCurrentIndex = idx;
	m_textCurrentPos = hit;
	updateTextSelection();
	setFocus(Qt::MouseFocusReason);
}

void EIMLazyListView::mouseMoveEvent(QMouseEvent *event)
{
	if (m_selectionMode)
	{
		ELazyListView::mouseMoveEvent(event);
		return;
	}
	if (!m_textSelecting)
	{
		ELazyListView::mouseMoveEvent(event);
		return;
	}
	const auto scrollY = verticalScrollBar()->value();
	const auto contentY = event->pos().y() + scrollY;
	const auto idx = indexAtContentY(contentY);
	if (idx < 0 || idx >= int(m_items.size()))
	{
		return;
	}
	const auto &item = m_items[idx];
	if (!item || !item->element())
	{
		return;
	}
	const auto rect = item->contentRect();
	auto local = event->pos();
	local.ry() += scrollY - item->y;
	local -= rect.topLeft();
	const auto pos = item->element()->hitTestSelectionPosition(local);
	if (pos < 0)
	{
		return;
	}
	m_textCurrentIndex = idx;
	m_textCurrentPos = pos;
	updateTextSelection();
}

void EIMLazyListView::mouseReleaseEvent(QMouseEvent *event)
{
	if (event->button() == Qt::LeftButton)
	{
		m_textSelecting = false;
	}
	ELazyListView::mouseReleaseEvent(event);
}

void EIMLazyListView::keyPressEvent(QKeyEvent *event)
{
	if (event->matches(QKeySequence::Copy))
	{
		const auto text = selectedText();
		if (!text.isEmpty())
		{
			QApplication::clipboard()->setText(text);
		}
		return;
	}
	if (event->key() == Qt::Key_Escape)
	{
		clearTextSelection();
		viewport()->update();
		return;
	}
	ELazyListView::keyPressEvent(event);
}

void EIMLazyListView::appendItemsInternal(const std::vector<std::shared_ptr<ListItem>> &items, bool scrollToBottom)
{
	if (items.empty())
	{
		return;
	}
	auto baseItems = std::vector<std::shared_ptr<ELazyItem>>();
	baseItems.reserve(items.size());
	for (const auto &item : items)
	{
		baseItems.push_back(item);
	}
	ELazyListView::appendItems(baseItems);
	if (scrollToBottom)
	{
		forceScrollToBottom();
	}
}

void EIMLazyListView::notifySelectionChanged()
{
	emit selectionChanged(selectedCount());
}

void EIMLazyListView::updateTextSelection()
{
	if (m_textAnchorIndex < 0 || m_textCurrentIndex < 0)
	{
		clearTextSelection();
		return;
	}
	auto startIndex = m_textAnchorIndex;
	auto startPos = m_textAnchorPos;
	auto endIndex = m_textCurrentIndex;
	auto endPos = m_textCurrentPos;
	if (startIndex > endIndex || (startIndex == endIndex && startPos > endPos))
	{
		std::swap(startIndex, endIndex);
		std::swap(startPos, endPos);
	}
	for (auto i = 0, count = int(m_items.size()); i != count; ++i)
	{
		const auto &item = m_items[i];
		if (!item || !item->element() || !item->element()->supportsSelection())
		{
			continue;
		}
		auto *element = item->element();
		if (i < startIndex || i > endIndex)
		{
			element->clearSelection();
			continue;
		}
		if (startIndex == endIndex)
		{
			element->setSelectionRange(startPos, endPos);
		}
		else if (i == startIndex)
		{
			element->setSelectionRange(startPos, std::numeric_limits<int>::max());
		}
		else if (i == endIndex)
		{
			element->setSelectionRange(0, endPos);
		}
		else
		{
			element->setSelectionRange(0, std::numeric_limits<int>::max());
		}
	}
	m_hasTextSelection = true;
	viewport()->update();
}

void EIMLazyListView::clearTextSelection()
{
	for (const auto &item : m_items)
	{
		if (item && item->element())
		{
			item->element()->clearSelection();
		}
	}
	m_textSelecting = false;
	m_hasTextSelection = false;
	m_textAnchorIndex = -1;
	m_textCurrentIndex = -1;
	m_textAnchorPos = 0;
	m_textCurrentPos = 0;
	viewport()->update();
}

QString EIMLazyListView::selectedText() const
{
	if (!m_hasTextSelection)
	{
		return QString();
	}
	auto parts = QStringList();
	for (const auto &item : m_items)
	{
		if (!item || !item->element())
		{
			continue;
		}
		const auto text = item->element()->selectedText();
		if (!text.isEmpty())
		{
			parts.push_back(text);
		}
	}
	return parts.join(QStringLiteral("\n"));
}

int EIMLazyListView::indexAtContentY(int y) const
{
	auto low = 0;
	auto high = int(m_items.size()) - 1;
	while (low <= high)
	{
		const auto mid = (low + high) / 2;
		const auto &item = m_items[mid];
		if (!item)
		{
			return -1;
		}
		if (y < item->y)
		{
			high = mid - 1;
		}
		else if (y >= item->y + item->height)
		{
			low = mid + 1;
		}
		else
		{
			return mid;
		}
	}
	return -1;
}

int EIMLazyListView::selectionGutterWidth() const
{
	return m_selectionMode ? EStyle::ConvertScale(34) : 0;
}

double EIMLazyListView::maxItemWidthRatio() const
{
	return m_maxItemWidthRatio;
}
