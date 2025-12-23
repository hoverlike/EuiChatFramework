#include "eim_history.h"

EIMHistoryItem::EIMHistoryItem(quint64 id)
	: m_id(id)
{
}

quint64 EIMHistoryItem::id() const
{
	return m_id;
}

EIMMessageData::EIMMessageData(
	quint64 id,
	QString text,
	QImage image,
	bool outgoing)
	: EIMHistoryItem(id), m_text(std::move(text)), m_image(std::move(image)), m_outgoing(outgoing)
{
}

EIMHistoryItem::Type EIMMessageData::type() const
{
	return Type::Message;
}

EIMMessageData::ContentType EIMMessageData::contentType() const
{
	return m_image.isNull() ? ContentType::Text : ContentType::Image;
}

bool EIMMessageData::isImage() const
{
	return m_image.isNull() ? false : true;
}

const QString &EIMMessageData::text() const
{
	return m_text;
}

const QImage &EIMMessageData::image() const
{
	return m_image;
}

bool EIMMessageData::outgoing() const
{
	return m_outgoing;
}

EIMMessageData *EIMHistory::addText(QString text, bool outgoing)
{
	auto item = std::unique_ptr<EIMMessageData>(new EIMMessageData(
		nextId(),
		std::move(text),
		QImage(),
		outgoing));
	auto *result = item.get();
	m_items.push_back(std::move(item));
	return result;
}

EIMMessageData *EIMHistory::addImage(QImage image, bool outgoing)
{
	auto item = std::unique_ptr<EIMMessageData>(new EIMMessageData(
		nextId(),
		QString(),
		std::move(image),
		outgoing));
	auto *result = item.get();
	m_items.push_back(std::move(item));
	return result;
}

const std::vector<std::unique_ptr<EIMHistoryItem>> &EIMHistory::items() const
{
	return m_items;
}

quint64 EIMHistory::nextId()
{
	return ++m_nextId;
}
