#pragma once

#include "../../eui/elazylistview.h"
#include "../../eui/eelement.h"

#include <memory>
#include <vector>

class QMouseEvent;
class QKeyEvent;

class EIMLazyListView final : public ELazyListView
{
	Q_OBJECT

public:
	struct ItemPayload
	{
		std::unique_ptr<EElement> element;
		quint64 id = 0;
	};

	explicit EIMLazyListView(QWidget *parent = nullptr);

	void addItem(std::unique_ptr<EElement> item, quint64 id = 0);
	void appendItems(std::vector<ItemPayload> items, bool scrollToBottom = true);
	void prependItems(std::vector<ItemPayload> items);
	void clearItems();
	void beginBatch();
	void endBatch(bool scrollToBottom = true);
	void refreshLayout();

	void setSelectionMode(bool enabled);
	bool selectionMode() const;
	int selectedCount() const;
	std::vector<EElement *> selectedItems() const;
	void clearSelection();
	void removeSelectedItems();

	void setMaxItemWidthRatio(double ratio);

signals:
	void selectionChanged(int count);

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void keyPressEvent(QKeyEvent *event) override;

private:
	friend struct ListItem;
	struct ListItem;

	void appendItemsInternal(const std::vector<std::shared_ptr<ListItem>> &items, bool scrollToBottom);
	void notifySelectionChanged();
	void updateTextSelection();
	void clearTextSelection();
	QString selectedText() const;
	int indexAtContentY(int y) const;
	int selectionGutterWidth() const;
	double maxItemWidthRatio() const;

	std::vector<std::shared_ptr<ListItem>> m_items;
	std::vector<std::shared_ptr<ListItem>> m_pendingItems;
	int m_batchDepth = 0;
	bool m_selectionMode = false;
	bool m_textSelecting = false;
	bool m_hasTextSelection = false;
	int m_textAnchorIndex = -1;
	int m_textAnchorPos = 0;
	int m_textCurrentIndex = -1;
	int m_textCurrentPos = 0;
	double m_maxItemWidthRatio = 0.72;
};
