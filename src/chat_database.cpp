#include "chat_database.h"
#include "chat_section.h"

#include <QTimer>
#include <algorithm>

ChatDatabase::ChatDatabase()
{
}

ChatDatabase::~ChatDatabase()
{
}

void ChatDatabase::queryMessagesAsync(
	qint64 anchorId,
	int count,
	bool forward,
	int chatIndex,
	MessageQueryCallback callback,
	int delayMs)
{
	QTimer::singleShot(delayMs, [=]()
					   {
		auto results = generateMessages(anchorId, count, forward, chatIndex);
		if (callback)
		{
			callback(results);
		} });
}

std::vector<ChatMessageData> ChatDatabase::queryMessagesSync(
	qint64 anchorId,
	int count,
	bool forward,
	int chatIndex)
{
	return generateMessages(anchorId, count, forward, chatIndex);
}

std::vector<ChatMessageData> ChatDatabase::generateMessages(
	qint64 anchorId,
	int count,
	bool forward,
	int chatIndex)
{
	std::vector<ChatMessageData> results;
	results.reserve(count);

	for (int i = 1; i <= count; ++i)
	{
		qint64 id = forward ? (anchorId + i) : (anchorId - i);
		if (id <= 0)
			continue;

		ChatMessageData msg;
		msg.id = id;
		msg.outgoing = ((id + chatIndex) % 2 == 1);
		msg.isImage = false;

		if (id % 5 == 0)
		{
			msg.content = QStringLiteral("Message %1").arg(id);
		}
		else if (id % 3 == 0)
		{
			msg.content = QStringLiteral("Msg #%1\nMulti-line message\nOptimized code.").arg(id);
		}
		else
		{
			msg.content = QStringLiteral(
							  "Message %1: Long text mix - 中文测试 ABCdef 1234 !@#$%^&*() []{} <>?/\\ |,.:;\"' +-= _~ 包含全角：ａｂｃＡＢＣ１２３ 和 test :)")
							  .arg(id);
		}

		results.push_back(msg);
	}

	if (!forward)
	{
		std::reverse(results.begin(), results.end());
	}

	return results;
}
