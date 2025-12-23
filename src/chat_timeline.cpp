#include "chat_timeline.h"
#include "chat_section.h"
#include "chat_database.h"
#include "chat_message_builder.h"
#include "eim/eim_day_label_item.h"
#include "eim/eim_element.h"

ChatTimeline::ChatTimeline(QWidget *parent)
	: QObject(parent)
{
	m_listView = new EIMLazyListView(parent);
	m_listView->setObjectName("timelineHost");
	m_messageBuilder = std::make_unique<ChatMessageBuilder>();

	connect(m_listView, &EIMLazyListView::requestPrepend, this, &ChatTimeline::handlePrependRequest);
	connect(m_listView, &EIMLazyListView::requestAppend, this, &ChatTimeline::handleAppendRequest);
	connect(m_listView, &EIMLazyListView::selectionChanged, this, &ChatTimeline::selectionChanged);
}

ChatTimeline::~ChatTimeline()
{
}

void ChatTimeline::loadInitialMessages(qint64 totalMessageCount, int pageSize)
{
	if (!m_listView || !m_database)
	{
		return;
	}

	m_pageSize = pageSize;
	m_totalMessageCount = totalMessageCount;
	m_isLoadingTop = false;
	m_isLoadingBottom = false;

	m_listView->setUpdatesEnabled(false);
	m_listView->beginBatch();
	m_listView->clearItems();

	const auto endId = m_totalMessageCount;
	const auto startId = std::max<qint64>(1, endId - m_pageSize + 1);

	m_firstLoadedId = startId;
	m_lastLoadedId = endId;

	const auto rawData = m_database->queryMessagesSync(startId - 1, m_pageSize, true, m_chatIndex);

	auto items = std::vector<EIMLazyListView::ItemPayload>();
	items.reserve(rawData.size() + 1);

	EIMLazyListView::ItemPayload dayPayload;
	dayPayload.element = std::unique_ptr<EElement>(new EIMDayLabelItem(QStringLiteral("Today")));
	dayPayload.id = 0;
	items.push_back(std::move(dayPayload));

	for (const auto &msgData : rawData)
	{
		items.push_back(m_messageBuilder->buildMessageItem(msgData));
	}

	m_listView->appendItems(std::move(items), true);
	m_listView->endBatch(true);
	m_listView->setHasMoreTop(m_firstLoadedId > 1);
	m_listView->setHasMoreBottom(m_lastLoadedId < m_totalMessageCount);

	m_listView->setUpdatesEnabled(true);
	m_listView->update();
}

void ChatTimeline::clear()
{
	if (m_listView)
	{
		m_listView->clearItems();
	}
	m_totalMessageCount = 0;
	m_firstLoadedId = 0;
	m_lastLoadedId = 0;
}

void ChatTimeline::addMessage(const QString &text, bool outgoing, bool scrollToBottom)
{
	if (!m_listView)
	{
		return;
	}

	const auto newId = ++m_totalMessageCount;
	m_lastLoadedId = newId;

	auto payload = m_messageBuilder->buildTextMessage(newId, text, outgoing);
	m_listView->addItem(std::move(payload.element), payload.id);

	m_listView->setHasMoreBottom(m_lastLoadedId < m_totalMessageCount);

	if (scrollToBottom)
	{
		this->scrollToBottom();
	}
}

void ChatTimeline::addImageMessage(const QImage &image, bool outgoing, bool scrollToBottom)
{
	if (!m_listView)
	{
		return;
	}

	const auto newId = ++m_totalMessageCount;
	m_lastLoadedId = newId;

	auto payload = m_messageBuilder->buildImageMessage(newId, image, outgoing);
	m_listView->addItem(std::move(payload.element), payload.id);

	m_listView->setHasMoreBottom(m_lastLoadedId < m_totalMessageCount);

	if (scrollToBottom)
	{
		this->scrollToBottom();
	}
}

void ChatTimeline::addManyMessages(int count)
{
	if (count <= 0 || !m_listView || !m_database)
	{
		return;
	}

	m_listView->setUpdatesEnabled(false);

	const auto startId = m_totalMessageCount;
	const auto rawData = m_database->queryMessagesSync(startId, count, true, m_chatIndex);

	for (const auto &msgData : rawData)
	{
		auto payload = m_messageBuilder->buildMessageItem(msgData);
		const auto newId = ++m_totalMessageCount;
		m_listView->addItem(std::move(payload.element), payload.id);
	}

	if (count > 0)
	{
		m_lastLoadedId = m_totalMessageCount;
		m_listView->setHasMoreBottom(m_lastLoadedId < m_totalMessageCount);
	}

	m_listView->setUpdatesEnabled(true);
	m_listView->update();
}

void ChatTimeline::scrollToBottom()
{
	if (m_listView)
	{
		m_listView->forceScrollToBottom();
	}
}

void ChatTimeline::setSelectionMode(bool enabled)
{
	if (m_listView)
	{
		m_listView->setSelectionMode(enabled);
	}
}

bool ChatTimeline::selectionMode() const
{
	return m_listView ? m_listView->selectionMode() : false;
}

int ChatTimeline::selectedCount() const
{
	return m_listView ? m_listView->selectedCount() : 0;
}

void ChatTimeline::clearSelection()
{
	if (m_listView)
	{
		m_listView->clearSelection();
	}
}

void ChatTimeline::removeSelectedItems()
{
	if (m_listView)
	{
		m_listView->removeSelectedItems();
	}
}

void ChatTimeline::handlePrependRequest(qint64 anchorId)
{
	if (m_isLoadingTop || !m_listView || !m_database)
	{
		return;
	}
	if (m_firstLoadedId <= 1)
	{
		m_listView->notifyLoadFinished(true, false);
		return;
	}
	m_isLoadingTop = true;

	m_database->queryMessagesAsync(
		m_firstLoadedId - 1,
		m_pageSize,
		false,
		m_chatIndex,
		[this](const std::vector<ChatMessageData> &messages)
		{
			buildAndAppendMessages(messages, true);

			const auto hasMore = (m_firstLoadedId > 1);
			m_listView->notifyLoadFinished(true, hasMore);
			m_isLoadingTop = false;
		});
}

void ChatTimeline::handleAppendRequest(qint64 anchorId)
{
	if (m_isLoadingBottom || !m_listView || !m_database)
	{
		return;
	}
	if (m_lastLoadedId >= m_totalMessageCount)
	{
		m_listView->notifyLoadFinished(false, false);
		return;
	}
	m_isLoadingBottom = true;

	m_database->queryMessagesAsync(
		m_lastLoadedId,
		m_pageSize,
		true,
		m_chatIndex,
		[this](const std::vector<ChatMessageData> &messages)
		{
			buildAndAppendMessages(messages, false);

			const auto hasMore = (m_lastLoadedId < m_totalMessageCount);
			m_listView->notifyLoadFinished(false, hasMore);
			m_isLoadingBottom = false;
		});
}

void ChatTimeline::buildAndAppendMessages(const std::vector<ChatMessageData> &messages, bool prepend)
{
	if (!m_listView)
	{
		return;
	}

	auto items = std::vector<EIMLazyListView::ItemPayload>();
	items.reserve(messages.size());

	for (const auto &msgData : messages)
	{
		if (prepend && msgData.id > m_totalMessageCount)
		{
			break;
		}
		if (!prepend && msgData.id > m_totalMessageCount)
		{
			break;
		}

		items.push_back(m_messageBuilder->buildMessageItem(msgData));

		if (prepend && msgData.id < m_firstLoadedId)
		{
			m_firstLoadedId = msgData.id;
		}
		if (!prepend && msgData.id > m_lastLoadedId)
		{
			m_lastLoadedId = msgData.id;
		}
	}

	if (!items.empty())
	{
		if (prepend)
		{
			m_listView->prependItems(std::move(items));
		}
		else
		{
			m_listView->appendItems(std::move(items), false);
		}
	}
}
