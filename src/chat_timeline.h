#pragma once

#include "eim/eim_lazy_list_view.h"
#include "eim/eim_history.h"
#include <QObject>
#include <memory>

struct ChatMessageData;
class ChatDatabase;
class ChatMessageBuilder;

class ChatTimeline : public QObject
{
	Q_OBJECT

public:
	explicit ChatTimeline(QWidget *parent = nullptr);
	~ChatTimeline();

	EIMLazyListView *listView() const { return m_listView; }

	void setChatIndex(int index) { m_chatIndex = index; }
	int chatIndex() const { return m_chatIndex; }

	void setDatabase(ChatDatabase *db) { m_database = db; }

	void loadInitialMessages(qint64 totalMessageCount, int pageSize = 30);

	void clear();

	void addMessage(const QString &text, bool outgoing, bool scrollToBottom = true);

	void addImageMessage(const QImage &image, bool outgoing, bool scrollToBottom = true);

	void addManyMessages(int count);

	void scrollToBottom();

	void setSelectionMode(bool enabled);
	bool selectionMode() const;
	int selectedCount() const;
	void clearSelection();
	void removeSelectedItems();

	qint64 totalMessageCount() const { return m_totalMessageCount; }

signals:
	void selectionChanged(int count);

private slots:
	void handlePrependRequest(qint64 anchorId);
	void handleAppendRequest(qint64 anchorId);

private:
	void buildAndAppendMessages(const std::vector<ChatMessageData> &messages, bool prepend);

	EIMLazyListView *m_listView = nullptr;
	ChatDatabase *m_database = nullptr;
	std::unique_ptr<ChatMessageBuilder> m_messageBuilder;

	int m_chatIndex = 0;
	qint64 m_totalMessageCount = 0;
	qint64 m_firstLoadedId = 0;
	qint64 m_lastLoadedId = 0;
	bool m_isLoadingTop = false;
	bool m_isLoadingBottom = false;
	int m_pageSize = 30;
};
