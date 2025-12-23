#include "chat_message_builder.h"
#include "chat_section.h"
#include "eim/eim_message_element.h"
#include "eim/eim_element.h"

ChatMessageBuilder::ChatMessageBuilder()
{
}

ChatMessageBuilder::~ChatMessageBuilder()
{
}

EIMLazyListView::ItemPayload ChatMessageBuilder::buildMessageItem(const ChatMessageData &msgData)
{
	EIMLazyListView::ItemPayload payload;
	if (msgData.id <= 0)
	{
		return payload;
	}

	if (msgData.isImage)
	{
		return buildImageMessage(msgData.id, msgData.image, msgData.outgoing);
	}
	else
	{
		return buildTextMessage(msgData.id, msgData.content, msgData.outgoing);
	}
}

EIMLazyListView::ItemPayload ChatMessageBuilder::buildTextMessage(
	qint64 id,
	const QString &text,
	bool outgoing)
{
	EIMLazyListView::ItemPayload payload;

	auto data = m_history.addText(text, outgoing);
	auto view = std::unique_ptr<EIMMessageElement>(new EIMMessageElement(data));
	view->setLayoutAlignment(outgoing ? EElement::Alignment::Right : EElement::Alignment::Left);
	payload.element = std::move(view);
	payload.id = static_cast<quint64>(id);
	return payload;
}

EIMLazyListView::ItemPayload ChatMessageBuilder::buildImageMessage(
	qint64 id,
	const QImage &image,
	bool outgoing)
{
	EIMLazyListView::ItemPayload payload;

	auto data = m_history.addImage(image, outgoing);
	auto view = std::unique_ptr<EIMMessageElement>(new EIMMessageElement(data));
	view->setLayoutAlignment(outgoing ? EElement::Alignment::Right : EElement::Alignment::Left);
	payload.element = std::move(view);
	payload.id = static_cast<quint64>(id);
	return payload;
}
