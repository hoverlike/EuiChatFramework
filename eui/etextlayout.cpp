#include "etextlayout.h"

#include <QPainter>
#include <QTextLine>
#include <QFontMetrics>

#include <algorithm>
#include <cmath>

ETextLayout::ETextLayout() = default;

void ETextLayout::setText(const QString &text)
{
	if (m_text == text)
	{
		return;
	}
	m_text = text;
	markDirty();
}

void ETextLayout::setFont(const QFont &font)
{
	if (m_font == font)
	{
		return;
	}
	m_font = font;
	markDirty();
}

void ETextLayout::setOption(const QTextOption &option)
{
	m_option = option;
	markDirty();
}

void ETextLayout::setWidth(int width)
{
	width = std::max(1, width);
	if (m_width == width)
	{
		return;
	}
	m_width = width;
	markDirty();
}

int ETextLayout::width() const
{
	return m_width;
}

int ETextLayout::height() const
{
	ensureLayout();
	return m_height;
}

int ETextLayout::lineCount() const
{
	ensureLayout();
	return m_lineCount;
}

int ETextLayout::maxLineWidth() const
{
	ensureLayout();
	return m_maxLineWidth;
}

int ETextLayout::naturalWidth() const
{
	if (m_text.isEmpty())
	{
		return 0;
	}
	const auto metrics = QFontMetrics(m_font);
	auto result = 0;
	const auto lines = m_text.split('\n');
	for (const auto &line : lines)
	{
		result = std::max(result, metrics.horizontalAdvance(line));
	}
	if (result <= 0)
	{
		result = metrics.horizontalAdvance(QStringLiteral(" "));
	}
	return result;
}

int ETextLayout::hitTest(const QPoint &pos) const
{
	ensureLayout();
	if (!m_layout || m_lineCount <= 0)
	{
		return -1;
	}
	if (pos.y() < 0)
	{
		return 0;
	}
	for (auto i = 0; i < m_lineCount; ++i)
	{
		const auto line = m_layout->lineAt(i);
		const auto top = int(std::floor(line.y()));
		const auto bottom = top + int(std::ceil(line.height()));
		if (pos.y() >= top && pos.y() < bottom)
		{
			const auto cursor = line.xToCursor(pos.x());


            int textSize = static_cast<int>(m_text.size());
            return std::min(std::max(cursor, 0), textSize);

		}
	}
	if (pos.y() > m_height)
	{
		return m_text.size();
	}
	return -1;
}

void ETextLayout::draw(
	QPainter *painter,
	const QPoint &origin,
	const QColor &textColor,
	const QVector<QTextLayout::FormatRange> &formats) const
{
	ensureLayout();
	if (!m_layout || !painter)
	{
		return;
	}
	painter->save();
	painter->translate(origin);
	painter->setPen(textColor);
	m_layout->draw(painter, QPointF(0, 0), formats, QRectF());
	painter->restore();
}

void ETextLayout::markDirty()
{
	m_dirty = true;
}

void ETextLayout::ensureLayout() const
{
	if (!m_dirty)
	{
		return;
	}
	m_layout = std::unique_ptr<QTextLayout>(new QTextLayout(m_text, m_font));
	m_layout->setTextOption(m_option);

	m_layout->beginLayout();
	m_height = 0;
	m_lineCount = 0;
	m_maxLineWidth = 0;
	while (true)
	{
		auto line = m_layout->createLine();
		if (!line.isValid())
		{
			break;
		}
		line.setLineWidth(m_width);
		line.setPosition(QPointF(0, m_height));
		m_height += int(std::ceil(line.height()));
		m_maxLineWidth = std::max(m_maxLineWidth, int(std::ceil(line.naturalTextWidth())));
		++m_lineCount;
	}
	m_layout->endLayout();

	if (m_lineCount == 0)
	{
		m_lineCount = 1;
	}
	if (m_height <= 0)
	{
		m_height = QFontMetrics(m_font).height();
	}
	m_dirty = false;
}
