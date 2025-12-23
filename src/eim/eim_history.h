#pragma once

#include <QString>
#include <QImage>

#include <memory>
#include <vector>

class EIMHistoryItem
{
public:
	enum class Type
	{
		Message,
	};

	explicit EIMHistoryItem(quint64 id);
	virtual ~EIMHistoryItem() = default;

	quint64 id() const;
	virtual Type type() const = 0;

private:
	quint64 m_id = 0;
};

class EIMMessageData final : public EIMHistoryItem
{
public:
	enum class ContentType
	{
		Text,
		Image,
	};

	EIMMessageData(
		quint64 id,
		QString text,
		QImage image,
		bool outgoing);

	Type type() const override;
	ContentType contentType() const;
	bool isImage() const;

	const QString &text() const;
	const QImage &image() const;
	bool outgoing() const;

private:
	QString m_text;
	QImage m_image;
	bool m_outgoing = false;
};

class EIMHistory final
{
public:
	EIMHistory() = default;

	EIMMessageData *addText(QString text, bool outgoing);
	EIMMessageData *addImage(QImage image, bool outgoing);

	const std::vector<std::unique_ptr<EIMHistoryItem>> &items() const;

private:
	quint64 nextId();

	std::vector<std::unique_ptr<EIMHistoryItem>> m_items;
	quint64 m_nextId = 0;
};
