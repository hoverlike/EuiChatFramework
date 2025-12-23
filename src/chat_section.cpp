#include "chat_section.h"

#include "chat_database.h"
#include "chat_timeline.h"
#include "eim/eim_lazy_list_view.h"
#include "../eui/estyle.h"
#include "eim/eim_message_element.h"
#include "eim/eim_style.h"
#include "eim/eim_day_label_item.h"

#include <memory>
#include <algorithm>
#include <utility>
#include <array>
#include <cmath>
#include <QFile>
#include <QApplication>
#include <QEvent>
#include <QImageReader>
#include <QFont>
#include <QPainter>
#include <QRadialGradient>
#include <QFrame>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QShortcut>
#include <QSizePolicy>
#include <QStyle>
#include <QSpacerItem>
#include <QTimer>
#include <QVBoxLayout>

namespace
{
	QPushButton *CreateActionPill(const QString &text, QWidget *parent)
	{
		auto *button = new QPushButton(text, parent);
		button->setProperty("pill", true);
		return button;
	}

	QPushButton *CreateSelectionPill(const QString &text, QWidget *parent)
	{
		auto *button = new QPushButton(text, parent);
		button->setProperty("selectionPill", true);
		return button;
	}

	QPushButton *CreateRoundButton(const QString &text, QWidget *parent)
	{
		auto *button = new QPushButton(text, parent);
		button->setProperty("roundIcon", true);
		button->setCursor(Qt::PointingHandCursor);
		return button;
	}
	QFrame *CreateChatItem(QWidget *parent,
						   const QString &name,
						   const QString &preview,
						   const QString &badgeText,
						   const QString &avatarText,
						   const QString &avatarStyle,
						   bool active)
	{
		auto *item = new QFrame(parent);
		item->setObjectName("chatItem");
		item->setProperty("active", active);
		item->setAttribute(Qt::WA_StyledBackground, true);

		auto *layout = new QHBoxLayout(item);
		layout->setContentsMargins(EStyle::ConvertScale(10), EStyle::ConvertScale(10),
								   EStyle::ConvertScale(10), EStyle::ConvertScale(10));
		layout->setSpacing(EStyle::ConvertScale(10));

		auto *avatar = new QLabel(item);
		avatar->setFixedSize(EStyle::ConvertScale(42), EStyle::ConvertScale(42));
		avatar->setAlignment(Qt::AlignCenter);
		avatar->setText(avatarText);
		avatar->setStyleSheet(avatarStyle);
		layout->addWidget(avatar);

		auto *textWrap = new QVBoxLayout();
		textWrap->setContentsMargins(0, 0, 0, 0);
		textWrap->setSpacing(EStyle::ConvertScale(2));
		auto *nameLabel = new QLabel(name, item);
		nameLabel->setObjectName("chatName");
		auto *previewLabel = new QLabel(preview, item);
		previewLabel->setObjectName("chatPreview");
		textWrap->addWidget(nameLabel);
		textWrap->addWidget(previewLabel);
		layout->addLayout(textWrap, 1);

		auto *badge = new QLabel(item);
		badge->setObjectName("chatBadge");
		badge->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
		badge->setAlignment(Qt::AlignCenter);
		badge->setText(badgeText.isEmpty() ? QStringLiteral("99") : badgeText);
		badge->setFixedSize(EStyle::ConvertScale(22), EStyle::ConvertScale(22));
		layout->addWidget(badge);

		return item;
	}
	constexpr int kChatListPageSize = 12;
	constexpr int kMessagePageSize = 30;
}

ChatSection::ChatEntry::ChatEntry(
	QString name,
	QString status,
	QString preview,
	QString badge,
	QString avatarText,
	QString avatarStyle,
	QString topbarAvatarStyle,
	int messageCount)
	: name(std::move(name)), status(std::move(status)), preview(std::move(preview)), badge(std::move(badge)), avatarText(std::move(avatarText)), avatarStyle(std::move(avatarStyle)), topbarAvatarStyle(std::move(topbarAvatarStyle)), messageCount(messageCount)
{
}

ChatSection::ChatSection(QWidget *parent)
	: QWidget(parent)
{
	setAttribute(Qt::WA_StyledBackground, true);
	m_uiFont = QFont(QStringLiteral("Trebuchet MS"));
	setFont(m_uiFont);
	if (qApp)
	{
		qApp->setFont(m_uiFont);
	}

	m_database = new ChatDatabase();
	m_timeline = new ChatTimeline(this);

	auto *appFrame = new QFrame(this);
	appFrame->setObjectName("appFrame");
	appFrame->setAttribute(Qt::WA_StyledBackground, true);
	appFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

	auto root = new QVBoxLayout(this);
	root->setContentsMargins(0, 0, 0, 0);
	root->setSpacing(0);
	root->addWidget(appFrame);
	auto *appLayout = new QHBoxLayout(appFrame);
	appLayout->setContentsMargins(0, 0, 0, 0);
	appLayout->setSpacing(0);

	auto *sidebar = new QFrame(appFrame);
	sidebar->setObjectName("sidebar");
	sidebar->setAttribute(Qt::WA_StyledBackground, true);
	sidebar->setFixedWidth(EStyle::ConvertScale(300));
	appLayout->addWidget(sidebar);

	auto *sidebarLayout = new QVBoxLayout(sidebar);
	sidebarLayout->setContentsMargins(EStyle::ConvertScale(18), EStyle::ConvertScale(18),
									  EStyle::ConvertScale(16), EStyle::ConvertScale(18));
	sidebarLayout->setSpacing(EStyle::ConvertScale(16));

	auto *sidebarHeader = new QHBoxLayout();
	auto *chatsLabel = new QLabel(QStringLiteral("EUIChat"), sidebar);
	chatsLabel->setObjectName("sidebarHeaderLabel");
	auto *addButton = new QPushButton(QStringLiteral("+"), sidebar);
	addButton->setObjectName("sidebarHeaderButton");
	addButton->setFixedSize(EStyle::ConvertScale(22), EStyle::ConvertScale(22));
	sidebarHeader->addWidget(chatsLabel);
	sidebarHeader->addStretch(1);
	sidebarHeader->addWidget(addButton);
	sidebarLayout->addLayout(sidebarHeader);

	auto *search = new QLineEdit(sidebar);
	search->setObjectName("sidebarSearch");
	search->setPlaceholderText(QStringLiteral("Search dialogs..."));
	search->setReadOnly(false);
	sidebarLayout->addWidget(search);

	m_chatEntries = {
		{
			QStringLiteral("Design Crew"),
			QStringLiteral("12 members - online now"),
			QStringLiteral("Next sprint checklist"),
			QStringLiteral("99"),
			QStringLiteral("1"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #ffb08f, stop:1 #ff7a59); border-radius: 21px; color: #ffffff; font-weight: 700; font-size: 14px;"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #ffb08f, stop:1 #ff7a59); border-radius: 14px;"),
			10000,
		},
		{
			QStringLiteral("Marketing"),
			QStringLiteral("6 members - away"),
			QStringLiteral("Launch assets ready"),
			QStringLiteral("99"),
			QStringLiteral("2"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #7dd3fc, stop:1 #3c91e6); border-radius: 21px; color: #ffffff; font-weight: 700; font-size: 14px;"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #7dd3fc, stop:1 #3c91e6); border-radius: 14px;"),
			10000,
		},
		{
			QStringLiteral("Product QA"),
			QStringLiteral("18 members - active"),
			QStringLiteral("Bug triage notes"),
			QStringLiteral("99"),
			QStringLiteral("3"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #c4b5fd, stop:1 #8b5cf6); border-radius: 21px; color: #ffffff; font-weight: 700; font-size: 14px;"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #c4b5fd, stop:1 #8b5cf6); border-radius: 14px;"),
			10000,
		},
		{
			QStringLiteral("Support"),
			QStringLiteral("24 members - online"),
			QStringLiteral("New escalations"),
			QStringLiteral("99"),
			QStringLiteral("4"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #fca5a5, stop:1 #ef4444); border-radius: 21px; color: #ffffff; font-weight: 700; font-size: 14px;"),
			QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #fca5a5, stop:1 #ef4444); border-radius: 14px;"),
			10000,
		},
	};

	m_chatScroll = new QScrollArea(sidebar);
	m_chatScroll->setObjectName("chatList");
	m_chatScroll->setWidgetResizable(true);
	m_chatScroll->setFrameShape(QFrame::NoFrame);
	m_chatScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_chatScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_chatScroll->setAutoFillBackground(false);
	m_chatScroll->viewport()->setAutoFillBackground(false);

	m_chatListHost = new QWidget(m_chatScroll);
	m_chatListHost->setAttribute(Qt::WA_StyledBackground, false);
	m_chatListLayout = new QVBoxLayout(m_chatListHost);
	m_chatListLayout->setContentsMargins(0, 0, 0, 0);
	m_chatListLayout->setSpacing(EStyle::ConvertScale(10));
	m_chatListSpacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
	m_chatListLayout->addItem(m_chatListSpacer);
	m_chatScroll->setWidget(m_chatListHost);

	sidebarLayout->addWidget(m_chatScroll, 1);
	if (m_chatScroll && m_chatScroll->verticalScrollBar())
	{
		connect(m_chatScroll->verticalScrollBar(), &QScrollBar::valueChanged, this, [this](int)
				{ handleChatListAppend(); });
		connect(m_chatScroll->verticalScrollBar(), &QScrollBar::rangeChanged, this, [this](int, int)
				{ handleChatListAppend(); });
	}
	populateChatList();

	auto *sidebarTools = new QHBoxLayout();
	sidebarTools->setSpacing(EStyle::ConvertScale(10));
	m_themeToggle = CreateRoundButton(QStringLiteral("T"), sidebar);
	m_fontToggle = CreateRoundButton(QStringLiteral("A"), sidebar);
	m_themeToggle->setToolTip(QStringLiteral("Toggle theme"));
	m_fontToggle->setToolTip(QStringLiteral("Font size"));
	sidebarTools->addWidget(m_themeToggle);
	sidebarTools->addWidget(m_fontToggle);
	sidebarTools->addStretch(1);
	sidebarLayout->addLayout(sidebarTools);

	auto *mainPanel = new QFrame(appFrame);
	mainPanel->setObjectName("mainPanel");
	mainPanel->setAttribute(Qt::WA_StyledBackground, true);
	appLayout->addWidget(mainPanel, 1);

	auto *mainLayout = new QVBoxLayout(mainPanel);
	mainLayout->setContentsMargins(0, 0, 0, 0);
	mainLayout->setSpacing(0);

	m_selectionBar = new QFrame(mainPanel);
	m_selectionBar->setObjectName("selectionBar");
	m_selectionBar->setAttribute(Qt::WA_StyledBackground, true);
	m_selectionBar->setFixedHeight(EStyle::ConvertScale(36));
	auto *selectionLayout = new QHBoxLayout(m_selectionBar);
	selectionLayout->setContentsMargins(EStyle::ConvertScale(18), 0, EStyle::ConvertScale(18), 0);
	selectionLayout->setSpacing(EStyle::ConvertScale(8));
	m_selectionLabel = new QLabel(QStringLiteral("0 selected"), m_selectionBar);
	m_selectionLabel->setObjectName("selectionLabel");
	selectionLayout->addWidget(m_selectionLabel);
	selectionLayout->addStretch(1);
	m_forward = CreateSelectionPill(QStringLiteral("Forward"), m_selectionBar);
	selectionLayout->addWidget(m_forward);
	m_remove = CreateSelectionPill(QStringLiteral("Delete"), m_selectionBar);
	selectionLayout->addWidget(m_remove);
	m_cancel = CreateSelectionPill(QStringLiteral("Cancel"), m_selectionBar);
	selectionLayout->addWidget(m_cancel);
	mainLayout->addWidget(m_selectionBar);

	auto *topbar = new QFrame(mainPanel);
	topbar->setObjectName("topbar");
	topbar->setAttribute(Qt::WA_StyledBackground, true);
	topbar->setFixedHeight(EStyle::ConvertScale(70));
	auto *topbarLayout = new QHBoxLayout(topbar);
	topbarLayout->setContentsMargins(EStyle::ConvertScale(24), 0, EStyle::ConvertScale(24), 0);
	topbarLayout->setSpacing(EStyle::ConvertScale(12));

	m_topbarAvatar = new QLabel(topbar);
	m_topbarAvatar->setFixedSize(EStyle::ConvertScale(46), EStyle::ConvertScale(46));
	m_topbarAvatar->setStyleSheet(QStringLiteral("background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #ffb08f, stop:1 #ff7a59); border-radius: 14px;"));
	topbarLayout->addWidget(m_topbarAvatar);

	auto *topbarText = new QVBoxLayout();
	topbarText->setContentsMargins(0, 0, 0, 0);
	topbarText->setSpacing(0);
	m_topbarName = new QLabel(QStringLiteral("Design Crew"), topbar);
	m_topbarName->setObjectName("topbarName");
	m_topbarStatus = new QLabel(QStringLiteral("12 members - online now"), topbar);
	m_topbarStatus->setObjectName("topbarStatus");
	topbarText->addWidget(m_topbarName);
	topbarText->addWidget(m_topbarStatus);
	topbarLayout->addLayout(topbarText);
	topbarLayout->addStretch(1);

	topbarLayout->addStretch(1);
	mainLayout->addWidget(topbar);

	m_timeline->setDatabase(m_database);
	m_list = m_timeline->listView();
	mainLayout->addWidget(m_list, 1);

	auto *composer = new QFrame(mainPanel);
	composer->setObjectName("composer");
	composer->setAttribute(Qt::WA_StyledBackground, true);
	composer->setFixedHeight(EStyle::ConvertScale(110));
	auto *composerLayout = new QHBoxLayout(composer);
	composerLayout->setContentsMargins(EStyle::ConvertScale(22), EStyle::ConvertScale(16),
									   EStyle::ConvertScale(22), EStyle::ConvertScale(16));
	composerLayout->setSpacing(EStyle::ConvertScale(12));

	m_attach = new QPushButton(QStringLiteral("+"), composer);
	m_attach->setObjectName("composerTool");
	m_attach->setFixedSize(EStyle::ConvertScale(40), EStyle::ConvertScale(40));
	composerLayout->addWidget(m_attach);

	m_input = new QLineEdit(composer);
	m_input->setObjectName("composerInput");
	m_input->setPlaceholderText(QStringLiteral("Type a message..."));
	composerLayout->addWidget(m_input, 1);

	m_send = new QPushButton(QStringLiteral("Send"), composer);
	m_send->setObjectName("composerSend");
	composerLayout->addWidget(m_send);

	mainLayout->addWidget(composer);

	connect(m_send, &QPushButton::clicked, this, [=](bool)
			{ sendCurrent(); });
	connect(m_input, &QLineEdit::returnPressed, this, [=]
			{ sendCurrent(); });
	connect(m_attach, &QPushButton::clicked, this, [=](bool)
			{ sendImage(); });
	connect(m_timeline, &ChatTimeline::selectionChanged, this, [=](int count)
			{ updateSelectionCount(count); });
	if (m_themeToggle)
	{
		connect(m_themeToggle, &QPushButton::clicked, this, [=](bool)
				{ applyTheme(m_themeName == QStringLiteral("light")
								 ? QStringLiteral("dark")
								 : QStringLiteral("light")); });
	}
	if (m_fontToggle)
	{
		connect(m_fontToggle, &QPushButton::clicked, this, [=](bool)
				{ cycleFontScale(); });
	}
	connect(m_forward, &QPushButton::clicked, this, [=](bool)
			{ forwardSelectedMessages(); });
	connect(m_remove, &QPushButton::clicked, this, [=](bool)
			{ deleteSelectedMessages(); });
	connect(m_cancel, &QPushButton::clicked, this, [=](bool)
			{
		m_selectionMode = false;
		m_timeline->setSelectionMode(false);
		setSelectionUiVisible(false);
		m_timeline->clearSelection(); });

	auto *selectShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+S")), this);
	connect(selectShortcut, &QShortcut::activated, this, [=]
			{ toggleSelectionMode(); });
	auto *bulkShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+A")), this);
	connect(bulkShortcut, &QShortcut::activated, this, [=]
			{ addManyMessages(200); });

	setSelectionUiVisible(false);
	updateSelectionCount(0);
	m_themeName = QStringLiteral("light");
	applyFontScale(1.0);
	switchChat(0);
}

void ChatSection::paintEvent(QPaintEvent *event)
{
	Q_UNUSED(event);
	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);

	painter.fillRect(rect(), QColor(0xF7, 0xF2, 0xEA));

	const auto w = static_cast<qreal>(width());
	const auto h = static_cast<qreal>(height());

	QRadialGradient warm(QPointF(-0.1 * w, -0.1 * h), 1.2 * w);
	warm.setColorAt(0.0, QColor(0xFF, 0xE3, 0xD8));
	warm.setColorAt(0.55, QColor(0xFF, 0xE3, 0xD8, 0));
	painter.fillRect(rect(), warm);

	QRadialGradient cool(QPointF(1.1 * w, 0.1 * h), 0.9 * w);
	cool.setColorAt(0.0, QColor(0xD7, 0xE9, 0xFF));
	cool.setColorAt(0.6, QColor(0xD7, 0xE9, 0xFF, 0));
	painter.fillRect(rect(), cool);
}

QString ChatSection::loadThemeStyle(const QString &name) const
{
	const auto resourcePath = QStringLiteral(":/themes/theme_%1.qss").arg(name);
	QFile file(resourcePath);
	if (file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return QString::fromUtf8(file.readAll());
	}
	const auto legacyPath = QStringLiteral(":/themes/themes/theme_%1.qss").arg(name);
	QFile legacyFile(legacyPath);
	if (legacyFile.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return QString::fromUtf8(legacyFile.readAll());
	}
	const auto diskPath = QStringLiteral("src/themes/theme_%1.qss").arg(name);
	QFile diskFile(diskPath);
	if (diskFile.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return QString::fromUtf8(diskFile.readAll());
	}
	return QString();
}

QString ChatSection::buildFontOverrides() const
{
	auto px = [this](int base)
	{
		return std::max(1, int(std::lround(base * m_fontScale)));
	};

	QString overrides;
	overrides += QStringLiteral("#sidebarHeaderLabel { font-size: %1px; }\n").arg(px(14));
	overrides += QStringLiteral("#sidebarSearch { font-size: %1px; }\n").arg(px(13));
	overrides += QStringLiteral("#chatName { font-size: %1px; }\n").arg(px(14));
	overrides += QStringLiteral("#chatPreview { font-size: %1px; }\n").arg(px(12));
	overrides += QStringLiteral("#topbarName { font-size: %1px; }\n").arg(px(18));
	overrides += QStringLiteral("#topbarStatus { font-size: %1px; }\n").arg(px(12));
	overrides += QStringLiteral("QPushButton[pill=\"true\"] { font-size: %1px; }\n").arg(px(12));
	overrides += QStringLiteral("#composerTool { font-size: %1px; }\n").arg(px(14));
	overrides += QStringLiteral("#composerInput { font-size: %1px; }\n").arg(px(14));
	overrides += QStringLiteral("#composerSend { font-size: %1px; }\n").arg(px(12));
	overrides += QStringLiteral("#selectionLabel { font-size: %1px; }\n").arg(px(12));
	overrides += QStringLiteral("QPushButton[selectionPill=\"true\"] { font-size: %1px; }\n").arg(px(12));
	return overrides;
}

void ChatSection::applyTheme(const QString &name)
{
	const auto next = name.isEmpty() ? m_themeName : name;
	m_themeName = next;
	const auto sheet = loadThemeStyle(next);
	const auto merged = sheet + QStringLiteral("\n") + buildFontOverrides();
	if (qApp)
	{
		qApp->setStyleSheet(merged);
		qApp->setFont(m_uiFont);
	}
	else
	{
		setStyleSheet(merged);
		setFont(m_uiFont);
	}
	if (m_themeToggle)
	{
		const auto label = (m_themeName == QStringLiteral("dark"))
							   ? QStringLiteral("D")
							   : QStringLiteral("L");
		m_themeToggle->setText(label);
	}
	refreshChatListItems();
}

void ChatSection::applyFontScale(double scale)
{
	m_fontScale = scale;
	EIMStyle::SetFontScale(scale);
	applyTheme(m_themeName.isEmpty() ? QStringLiteral("light") : m_themeName);
	if (m_list)
	{
		m_list->refreshLayout();
	}
	refreshChatListItems();
	if (m_fontToggle)
	{
		const auto label = (m_fontScaleIndex == 0)
							   ? QStringLiteral("S")
						   : (m_fontScaleIndex == 2)
							   ? QStringLiteral("L")
							   : QStringLiteral("M");
		m_fontToggle->setText(label);
	}
}

void ChatSection::cycleFontScale()
{
	static const std::array<double, 3> kScales = {0.9, 1.0, 1.15};
	m_fontScaleIndex = (m_fontScaleIndex + 1) % int(kScales.size());
	applyFontScale(kScales[m_fontScaleIndex]);
}

bool ChatSection::eventFilter(QObject *watched, QEvent *event)
{
	if (event->type() == QEvent::MouseButtonPress)
	{
		auto *frame = qobject_cast<QFrame *>(watched);
		if (frame)
		{
			const auto indexVar = frame->property("chatIndex");
			if (indexVar.isValid())
			{
				switchChat(indexVar.toInt());
				return true;
			}
		}
	}
	return QWidget::eventFilter(watched, event);
}

void ChatSection::toggleSelectionMode()
{
	m_selectionMode = !m_selectionMode;
	m_timeline->setSelectionMode(m_selectionMode);
	setSelectionUiVisible(m_selectionMode);
	if (!m_selectionMode)
	{
		m_timeline->clearSelection();
	}
}

void ChatSection::switchChat(int index)
{
	if (index < 0 || index >= int(m_chatEntries.size()))
	{
		return;
	}
	if (m_activeChatIndex == index)
	{
		return;
	}
	m_activeChatIndex = index;

	const auto &entry = m_chatEntries[index];
	if (m_topbarName)
	{
		m_topbarName->setText(entry.name);
	}
	if (m_topbarStatus)
	{
		m_topbarStatus->setText(entry.status);
	}
	if (m_topbarAvatar)
	{
		m_topbarAvatar->setText(QString());
		m_topbarAvatar->setStyleSheet(entry.topbarAvatarStyle);
	}

	updateChatListActive();
	populateChatMessages(entry);
}

void ChatSection::populateChatList()
{
	if (!m_chatScroll || !m_chatListLayout)
	{
		return;
	}
	m_chatListLoading = false;
	m_chatListLoadedLast = -1;
	m_chatWidgets.clear();
	while (m_chatListLayout->count() > 0)
	{
		auto *item = m_chatListLayout->takeAt(0);
		if (item)
		{
			if (auto *widget = item->widget())
			{
				widget->deleteLater();
			}
			delete item;
		}
	}
	m_chatListSpacer = new QSpacerItem(0, 0, QSizePolicy::Minimum, QSizePolicy::Expanding);
	m_chatListLayout->addItem(m_chatListSpacer);

	const auto total = int(m_chatEntries.size());
	if (total <= 0)
	{
		return;
	}

	const auto count = std::min(total, kChatListPageSize);
	for (auto i = 0; i < count; ++i)
	{
		const auto &entry = m_chatEntries[i];
		auto *item = CreateChatItem(
			m_chatListHost,
			entry.name,
			entry.preview,
			entry.badge,
			entry.avatarText,
			entry.avatarStyle,
			i == m_activeChatIndex);
		item->setProperty("chatIndex", i);
		item->setCursor(Qt::PointingHandCursor);
		item->installEventFilter(this);
		m_chatWidgets.push_back(item);
		m_chatListLayout->insertWidget(m_chatListLayout->count() - 1, item);
	}

	m_chatListLoadedLast = count - 1;
	if (m_chatScroll && m_chatScroll->verticalScrollBar())
	{
		while (m_chatScroll->verticalScrollBar()->maximum() == 0 && m_chatListLoadedLast < total - 1)
		{
			handleChatListAppend();
		}
	}
}

void ChatSection::handleChatListAppend()
{
	if (m_chatListLoading || !m_chatScroll || !m_chatListLayout)
	{
		return;
	}
	auto *bar = m_chatScroll->verticalScrollBar();
	if (!bar)
	{
		return;
	}
	const auto total = int(m_chatEntries.size());
	if (total <= 0 || m_chatListLoadedLast >= total - 1)
	{
		return;
	}
	const auto threshold = EStyle::ConvertScale(60);
	if (bar->maximum() > 0 && bar->value() < bar->maximum() - threshold)
	{
		return;
	}
	m_chatListLoading = true;

	const auto start = m_chatListLoadedLast + 1;
	const auto end = std::min(total - 1, start + kChatListPageSize - 1);
	for (auto i = start; i <= end; ++i)
	{
		const auto &entry = m_chatEntries[i];
		auto *item = CreateChatItem(
			m_chatListHost,
			entry.name,
			entry.preview,
			entry.badge,
			entry.avatarText,
			entry.avatarStyle,
			i == m_activeChatIndex);
		item->setProperty("chatIndex", i);
		item->setCursor(Qt::PointingHandCursor);
		item->installEventFilter(this);
		m_chatWidgets.push_back(item);
		m_chatListLayout->insertWidget(m_chatListLayout->count() - 1, item);
	}

	m_chatListLoadedLast = end;
	m_chatListLoading = false;
}

void ChatSection::refreshChatListItems()
{
	if (m_chatWidgets.empty())
	{
		return;
	}
	for (auto *widget : m_chatWidgets)
	{
		if (!widget)
		{
			continue;
		}
		widget->style()->unpolish(widget);
		widget->style()->polish(widget);
		widget->update();
	}
	if (m_chatListHost)
	{
		m_chatListHost->updateGeometry();
		m_chatListHost->update();
	}
}

void ChatSection::updateChatListActive()
{
	if (m_chatWidgets.empty())
	{
		return;
	}
	for (auto i = 0, count = int(m_chatWidgets.size()); i != count; ++i)
	{
		auto *widget = m_chatWidgets[i];
		if (!widget)
		{
			continue;
		}
		widget->setProperty("active", i == m_activeChatIndex);
		widget->style()->unpolish(widget);
		widget->style()->polish(widget);
		widget->update();
	}
}

void ChatSection::populateChatMessages(const ChatEntry &entry)
{
	if (!m_timeline)
	{
		return;
	}

	m_timeline->setChatIndex(m_activeChatIndex);

	m_timeline->loadInitialMessages(entry.messageCount);
}

void ChatSection::scrollTimelineToBottom()
{
	if (m_timeline)
	{
		m_timeline->scrollToBottom();
	}
}

void ChatSection::sendCurrent()
{
	const auto text = m_input->text().trimmed();
	if (text.isEmpty() || !m_timeline)
	{
		return;
	}
	m_input->clear();

	m_timeline->addMessage(text, true, true);

	if (m_activeChatIndex >= 0 && m_activeChatIndex < int(m_chatEntries.size()))
	{
		m_chatEntries[m_activeChatIndex].messageCount = static_cast<int>(m_timeline->totalMessageCount());
	}
}

void ChatSection::sendImage()
{
	const auto path = QFileDialog::getOpenFileName(
		this,
		QStringLiteral("Choose an image"),
		QString(),
		QStringLiteral("Images (*.png *.jpg *.jpeg *.bmp *.gif *.webp);;All files (*.*)"));
	if (path.isEmpty())
	{
		return;
	}
	QImageReader reader(path);
	reader.setAutoTransform(true);
	const auto image = reader.read();
	if (image.isNull())
	{
		m_timeline->addMessage(
			QStringLiteral("Failed to load image: %1").arg(path),
			false, true);
		if (m_activeChatIndex >= 0 && m_activeChatIndex < int(m_chatEntries.size()))
		{
			m_chatEntries[m_activeChatIndex].messageCount = static_cast<int>(m_timeline->totalMessageCount());
		}
		return;
	}

	m_timeline->addImageMessage(image, true, true);

	if (m_activeChatIndex >= 0 && m_activeChatIndex < int(m_chatEntries.size()))
	{
		m_chatEntries[m_activeChatIndex].messageCount = static_cast<int>(m_timeline->totalMessageCount());
	}
}

void ChatSection::addManyMessages(int count)
{
	if (!m_timeline)
	{
		return;
	}

	m_timeline->addManyMessages(count);

	if (m_activeChatIndex >= 0 && m_activeChatIndex < int(m_chatEntries.size()))
	{
		m_chatEntries[m_activeChatIndex].messageCount = static_cast<int>(m_timeline->totalMessageCount());
	}
}

void ChatSection::setSelectionUiVisible(bool visible)
{
	if (m_selectionBar)
	{
		m_selectionBar->setVisible(visible);
	}
}

void ChatSection::updateSelectionCount(int count)
{
	m_selectionLabel->setText(QStringLiteral("%1 selected").arg(count));
	const auto enableActions = (count > 0);
	m_forward->setEnabled(enableActions);
	m_remove->setEnabled(enableActions);
}

void ChatSection::forwardSelectedMessages()
{
	if (!m_timeline || !m_list)
	{
		return;
	}

	const auto items = m_list->selectedItems();
	if (items.empty())
	{
		return;
	}

	for (auto *element : items)
	{
		const auto message = dynamic_cast<EIMMessageElement *>(element);
		if (!message)
		{
			continue;
		}
		const auto data = message->messageData();
		if (!data)
		{
			continue;
		}

		if (data->isImage())
		{
			m_timeline->addImageMessage(data->image(), true, false);
		}
		else
		{
			m_timeline->addMessage(
				QStringLiteral("Forwarded: %1").arg(data->text()),
				true, false);
		}
	}

	if (m_activeChatIndex >= 0 && m_activeChatIndex < int(m_chatEntries.size()))
	{
		m_chatEntries[m_activeChatIndex].messageCount = static_cast<int>(m_timeline->totalMessageCount());
	}
	m_timeline->clearSelection();
}

void ChatSection::deleteSelectedMessages()
{
	if (m_timeline)
	{
		m_timeline->removeSelectedItems();
	}
}
