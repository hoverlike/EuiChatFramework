#pragma once

#include <QImage>
#include <QString>
#include <vector>
#include <functional>

struct ChatMessageData;

using MessageQueryCallback = std::function<void(const std::vector<ChatMessageData> &)>;

class ChatDatabase
{
public:
	ChatDatabase();
	~ChatDatabase();

	void queryMessagesAsync(
		qint64 anchorId,
		int count,
		bool forward,
		int chatIndex,
		MessageQueryCallback callback,
		int delayMs = 20);

	std::vector<ChatMessageData> queryMessagesSync(
		qint64 anchorId,
		int count,
		bool forward,
		int chatIndex);

private:
	std::vector<ChatMessageData> generateMessages(
		qint64 anchorId,
		int count,
		bool forward,
		int chatIndex);
};
