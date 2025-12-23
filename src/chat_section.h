#pragma once

#include <QWidget>
#include <QFont>

#include <memory>
#include <vector>

#include "eim/eim_history.h"
#include "eim/eim_lazy_list_view.h"

struct ChatMessageData
{
	qint64 id;
	QString content;
	bool outgoing;
	bool isImage;
	QImage image;
};

class ChatDatabase;
class ChatTimeline;

class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QSpacerItem;
class QVBoxLayout;

class ChatSection final : public QWidget
{
	Q_OBJECT

public:
	explicit ChatSection(QWidget *parent = nullptr);

protected:
	void paintEvent(QPaintEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	struct ChatEntry
	{
		ChatEntry(
			QString name,
			QString status,
			QString preview,
			QString badge,
			QString avatarText,
			QString avatarStyle,
			QString topbarAvatarStyle,
			int messageCount);

		QString name;
		QString status;
		QString preview;
		QString badge;
		QString avatarText;
		QString avatarStyle;
		QString topbarAvatarStyle;
		int messageCount = 0;
	};

	void toggleSelectionMode();
	void applyTheme(const QString &name);
	QString loadThemeStyle(const QString &name) const;
	QString buildFontOverrides() const;
	void applyFontScale(double scale);
	void cycleFontScale();
	void switchChat(int index);
	void populateChatList();
	void populateChatMessages(const ChatEntry &entry);
	void handleChatListAppend();
	void refreshChatListItems();
	void updateChatListActive();
	void scrollTimelineToBottom();
	void sendCurrent();
	void sendImage();
	void addManyMessages(int count);
	void setSelectionUiVisible(bool visible);
	void updateSelectionCount(int count);
	void forwardSelectedMessages();
	void deleteSelectedMessages();

	ChatDatabase *m_database = nullptr;
	ChatTimeline *m_timeline = nullptr;

	EIMLazyListView *m_list = nullptr;
	QScrollArea *m_chatScroll = nullptr;
	QWidget *m_chatListHost = nullptr;
	QVBoxLayout *m_chatListLayout = nullptr;
	QSpacerItem *m_chatListSpacer = nullptr;
	QLineEdit *m_input = nullptr;
	QPushButton *m_send = nullptr;
	QPushButton *m_attach = nullptr;
	QLabel *m_topbarName = nullptr;
	QLabel *m_topbarStatus = nullptr;
	QLabel *m_topbarAvatar = nullptr;
	QPushButton *m_themeToggle = nullptr;
	QPushButton *m_fontToggle = nullptr;

	QFrame *m_selectionBar = nullptr;
	QLabel *m_selectionLabel = nullptr;
	QPushButton *m_forward = nullptr;
	QPushButton *m_remove = nullptr;
	QPushButton *m_cancel = nullptr;

	bool m_selectionMode = false;
	bool m_chatListLoading = false;
	int m_chatListLoadedLast = -1;
	std::vector<QFrame *> m_chatWidgets;
	std::vector<ChatEntry> m_chatEntries;
	int m_activeChatIndex = -1;
	QString m_themeName;
	double m_fontScale = 1.0;
	int m_fontScaleIndex = 1;
	QFont m_uiFont;
};
