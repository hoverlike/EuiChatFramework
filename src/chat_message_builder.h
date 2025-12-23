#pragma once

#include "eim/eim_lazy_list_view.h"
#include "eim/eim_history.h"
#include <memory>

struct ChatMessageData;

class ChatMessageBuilder
{
public:
	ChatMessageBuilder();
	~ChatMessageBuilder();

	EIMLazyListView::ItemPayload buildMessageItem(const ChatMessageData &msgData);

	EIMLazyListView::ItemPayload buildTextMessage(
		qint64 id,
		const QString &text,
		bool outgoing);

	EIMLazyListView::ItemPayload buildImageMessage(
		qint64 id,
		const QImage &image,
		bool outgoing);

private:
	EIMHistory m_history;
};
