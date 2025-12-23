#include "eim_message_element.h"

#include "eim_history.h"
#include "eim_style.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QTextOption>

#include <algorithm>

namespace
{

	int ClampInt(int v, int lo, int hi)
	{
		return (v < lo) ? lo : (v > hi) ? hi
										: v;
	}

} // namespace

EIMMessageElement::EIMMessageElement(EIMMessageData *data)
	: EIMElement(data)
{
}

bool EIMMessageElement::supportsSelection() const
{
	const auto data = messageData();
	return data ? !data->isImage() : false;
}

int EIMMessageElement::hitTestSelectionPosition(const QPoint &localPos) const
{
	const auto data = messageData();
	if (!data || data->isImage())
	{
		return -1;
	}
	const auto maxWidth = layoutWidth() > 0 ? layoutWidth() : std::max(1, m_cachedMaxWidth);
	ensureLayout(maxWidth);
	if (!m_textRect.contains(localPos))
	{
		if (localPos.y() < m_textRect.top())
		{
			return 0;
		}
		if (localPos.y() > m_textRect.bottom())
		{
			return data->text().size();
		}
		return -1;
	}
	const auto pos = m_textLayout.hitTest(localPos - m_textRect.topLeft());
	return ClampInt(pos, 0, data->text().size());
}

void EIMMessageElement::setSelectionRange(int from, int to)
{
	const auto data = messageData();
	if (!data || data->isImage())
	{
		return;
	}
	if (to < from)
	{
		std::swap(from, to);
	}
	m_selStart = ClampInt(from, 0, data->text().size());
	m_selEnd = ClampInt(to, 0, data->text().size());
	m_hasSelection = (m_selEnd > m_selStart);
}

void EIMMessageElement::clearSelection()
{
	m_hasSelection = false;
	m_selStart = 0;
	m_selEnd = 0;
}

QString EIMMessageElement::selectedText() const
{
	const auto data = messageData();
	if (!m_hasSelection || !data || data->isImage())
	{
		return QString();
	}
	auto from = ClampInt(m_selStart, 0, data->text().size());
	auto to = ClampInt(m_selEnd, 0, data->text().size());
	if (to < from)
	{
		std::swap(from, to);
	}
	if (to <= from)
	{
		return QString();
	}
	return data->text().mid(from, to - from);
}

QSize EIMMessageElement::sizeHintForWidth(int width) const
{
	const auto safeWidth = std::max(1, width);
	ensureLayout(safeWidth);
	const auto totalW = std::max(m_bubble.right(), m_avatarRect.right()) + 1;
	const auto totalH = std::max(m_bubble.height(), m_avatarRect.height());
	return QSize(totalW, totalH);
}

void EIMMessageElement::draw(QPainter *painter, const QRect &rect, qreal dpr) const
{
	if (!painter)
	{
		return;
	}
	const auto maxWidth = layoutWidth() > 0 ? layoutWidth() : rect.width();
	ensureLayout(maxWidth);

	painter->save();
	painter->translate(rect.topLeft());
	painter->setRenderHint(QPainter::Antialiasing, true);
	painter->setRenderHint(QPainter::TextAntialiasing, true);

	if (m_avatarRect.isValid())
	{
		const auto outgoing = (layoutAlignment() == Alignment::Right);
		QLinearGradient avatarGrad(m_avatarRect.topLeft(), m_avatarRect.bottomRight());
		if (outgoing)
		{
			avatarGrad.setColorAt(0.0, QColor(0x7D, 0xD3, 0xFC));
			avatarGrad.setColorAt(1.0, QColor(0x3C, 0x91, 0xE6));
		}
		else
		{
			avatarGrad.setColorAt(0.0, QColor(0xFF, 0xB0, 0x8F));
			avatarGrad.setColorAt(1.0, QColor(0xFF, 0x7A, 0x59));
		}
		painter->setPen(Qt::NoPen);
		painter->setBrush(avatarGrad);
		painter->drawEllipse(m_avatarRect);
	}

	const auto radius = EIMStyle::BubbleRadius();
	const auto base = QRectF(m_bubble);

	auto path = QPainterPath();
	path.addRoundedRect(base, radius, radius);

	painter->setPen(Qt::NoPen);
	painter->setBrush(QColor(0, 0, 0, 20));
	painter->translate(0, 1);
	painter->drawPath(path);
	painter->translate(0, 1);
	painter->setBrush(QColor(0, 0, 0, 10));
	painter->drawPath(path);
	painter->translate(0, -2);

	const auto data = messageData();
	const auto outgoing = data && data->outgoing();
	const auto bg = outgoing ? EIMStyle::BubbleOut() : EIMStyle::BubbleIn();
	auto grad = QLinearGradient(base.topLeft(), base.bottomLeft());
	grad.setColorAt(0.0, bg.lighter(108));
	grad.setColorAt(1.0, bg.darker(106));
	painter->setBrush(grad);
	painter->drawPath(path);
	if (outgoing)
	{
		painter->setBrush(Qt::NoBrush);
		painter->setPen(QPen(QColor(0xCC, 0xEB, 0xD9)));
		painter->drawPath(path);
	}

	if (data && data->isImage())
	{
		ensureImageCache(dpr);
		if (!m_imageCache.isNull())
		{
			auto clip = QPainterPath();
			clip.addRoundedRect(QRectF(m_imageRect), radius * 0.8, radius * 0.8);
			painter->save();
			painter->setClipPath(clip);
			painter->drawPixmap(m_imageRect, m_imageCache);
			painter->restore();
		}
		painter->restore();
		return;
	}

	auto formats = QVector<QTextLayout::FormatRange>();
	if (m_hasSelection && data)
	{
		auto range = QTextLayout::FormatRange();
		range.start = m_selStart;
		range.length = std::max(0, m_selEnd - m_selStart);
		range.format.setBackground(data->outgoing()
									   ? EIMStyle::SelectionOut()
									   : EIMStyle::SelectionIn());
		formats.push_back(range);
	}
	const auto textColor = (data && data->outgoing()) ? EIMStyle::TextOut() : EIMStyle::TextIn();
	m_textLayout.draw(painter, m_textRect.topLeft(), textColor, formats);
	painter->restore();
}

EIMMessageData *EIMMessageElement::messageData() const
{
	return static_cast<EIMMessageData *>(data());
}

void EIMMessageElement::ensureLayout(int maxWidth) const
{
	const auto avatarSize = EIMStyle::AvatarSize();
	const auto avatarGap = EIMStyle::AvatarGap();
	const auto availableWidth = std::max(1, maxWidth - avatarSize - avatarGap);
	const auto baseMax = EIMStyle::BubbleMaxWidth();
	const auto ratio = 0.68;
	const auto dynamicLimit = std::max(
		baseMax,
		static_cast<int>(availableWidth * ratio));
	const auto maxBubbleWidth = std::max(1, std::min(availableWidth, dynamicLimit));
	const auto fontScale = EIMStyle::FontScale();
	if (m_cachedHeight > 0 && m_cachedMaxWidth == maxBubbleWidth && m_cachedFontScale == fontScale)
	{
		return;
	}
	m_cachedMaxWidth = maxBubbleWidth;
	m_cachedFontScale = fontScale;

	const auto padding = EIMStyle::BubblePadding();

	const auto data = messageData();
	if (!data)
	{
		return;
	}

	if (data->isImage())
	{
		const auto maxInnerW = std::max(1, maxBubbleWidth - padding.left() - padding.right());
		const auto maxInnerH = EIMStyle::ImageMaxHeight();
		const auto source = data->image().size();

		auto inner = QSize(maxInnerW, maxInnerH);
		auto scaled = source;
		scaled.scale(inner, Qt::KeepAspectRatio);
		if (scaled.width() <= 0)
			scaled.setWidth(1);
		if (scaled.height() <= 0)
			scaled.setHeight(1);

		const auto bubbleW = std::min(maxBubbleWidth, scaled.width() + padding.left() + padding.right());
		const auto bubbleH = scaled.height() + padding.top() + padding.bottom();
		const auto totalW = bubbleW + avatarSize + avatarGap;
		const auto totalH = std::max(bubbleH, avatarSize);
		const auto rightAligned = (layoutAlignment() == Alignment::Right);
		const auto bubbleX = rightAligned ? 0 : (avatarSize + avatarGap);
		const auto avatarX = rightAligned ? (bubbleW + avatarGap) : 0;
		m_bubble = QRect(bubbleX, 0, bubbleW, bubbleH);
		m_imageRect = m_bubble.adjusted(padding.left(), padding.top(), -padding.right(), -padding.bottom());
		m_avatarRect = QRect(avatarX, 0, avatarSize, avatarSize);
		m_textRect = QRect();
		m_cachedHeight = totalH;
		return;
	}

	auto option = QTextOption();
	option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);

	const auto font = EIMStyle::MessageFont();
	m_textLayout.setText(data->text());
	m_textLayout.setFont(font);
	m_textLayout.setOption(option);

	const auto maxTextWidth = std::max(1, maxBubbleWidth - padding.left() - padding.right());
	const auto naturalWidth = m_textLayout.naturalWidth();
	const auto contentWidth = std::max(1, std::min(naturalWidth, maxTextWidth));
	m_textLayout.setWidth(contentWidth);

	const auto textHeight = m_textLayout.height();
	const auto bubbleW = std::min(maxBubbleWidth, contentWidth + padding.left() + padding.right());
	const auto bubbleH = textHeight + padding.top() + padding.bottom();

	const auto totalW = bubbleW + avatarSize + avatarGap;
	const auto totalH = std::max(bubbleH, avatarSize);
	const auto rightAligned = (layoutAlignment() == Alignment::Right);
	const auto bubbleX = rightAligned ? 0 : (avatarSize + avatarGap);
	const auto avatarX = rightAligned ? (bubbleW + avatarGap) : 0;

	m_bubble = QRect(bubbleX, 0, bubbleW, bubbleH);
	m_textRect = QRect(
		bubbleX + padding.left(),
		padding.top(),
		contentWidth,
		textHeight);
	m_imageRect = QRect();
	m_avatarRect = QRect(avatarX, 0, avatarSize, avatarSize);
	m_cachedHeight = totalH;
}

void EIMMessageElement::ensureImageCache(qreal dpr) const
{
	const auto data = messageData();
	if (!data || !data->isImage())
	{
		return;
	}
	const auto logical = m_imageRect.size();
	if (!logical.isValid())
	{
		return;
	}
	if (dpr <= 0.0)
	{
		dpr = 1.0;
	}
	if (!m_imageCache.isNull() && m_imageCacheLogicalSize == logical && m_imageCacheDpr == dpr)
	{
		return;
	}
	m_imageCacheLogicalSize = logical;
	m_imageCacheDpr = dpr;

	const auto px = QSize(logical.width() * dpr, logical.height() * dpr);
	auto scaled = data->image().scaled(px, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
	if (scaled.size() != px)
	{
		const auto x = (scaled.width() - px.width()) / 2;
		const auto y = (scaled.height() - px.height()) / 2;
		scaled = scaled.copy(QRect(x, y, px.width(), px.height()));
	}
	scaled.setDevicePixelRatio(dpr);
	m_imageCache = QPixmap::fromImage(scaled);
}
