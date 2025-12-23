#include "eim_day_label_item.h"

#include "../../eui/estyle.h"
#include "eim_style.h"

#include <QPainter>
#include <QFontMetrics>
#include <utility>

EIMDayLabelItem::EIMDayLabelItem(QString text)
	: m_text(std::move(text))
{
	setLayoutAlignment(Alignment::Center);
}

QSize EIMDayLabelItem::sizeHintForWidth(int width) const
{
	if (m_cachedWidth == width && m_cachedSize.isValid()
		&& m_cachedFontScale == EIMStyle::FontScale()) {
		return m_cachedSize;
	}
	QFont font;
	font.setPixelSize(EIMStyle::UiFontSize(11));
	const QFontMetrics metrics(font);
	const auto paddingH = EStyle::ConvertScale(14);
	const auto paddingV = EStyle::ConvertScale(6);
	const auto textWidth = metrics.horizontalAdvance(m_text);
	const auto textHeight = metrics.height();
	m_cachedWidth = width;
	m_cachedFontScale = EIMStyle::FontScale();
	m_cachedSize = QSize(textWidth + paddingH * 2, textHeight + paddingV * 2);
	return m_cachedSize;
}

void EIMDayLabelItem::draw(QPainter *painter, const QRect &rect, qreal dpr) const
{
	Q_UNUSED(dpr);
	if (!painter) {
		return;
	}
	painter->save();
	painter->setRenderHint(QPainter::Antialiasing, true);
	QFont font;
	font.setPixelSize(EIMStyle::UiFontSize(11));
	painter->setFont(font);

	painter->setPen(QPen(QColor(0xE2, 0xE6, 0xEC)));
	painter->setBrush(QColor(0xFF, 0xFF, 0xFF));
	const auto radius = rect.height() / 2.0;
	painter->drawRoundedRect(rect, radius, radius);

	painter->setPen(QColor(0x6B, 0x74, 0x80));
	painter->drawText(rect, Qt::AlignCenter, m_text);
	painter->restore();
}
