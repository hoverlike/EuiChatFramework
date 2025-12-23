#pragma once

#include <QPoint>
#include <QString>
#include <QFont>
#include <QTextLayout>
#include <QTextOption>

#include <memory>

class QPainter;
class QColor;

class ETextLayout final
{
public:
	ETextLayout();

	void setText(const QString &text);
	void setFont(const QFont &font);
	void setOption(const QTextOption &option);
	void setWidth(int width);

	int width() const;
	int height() const;
	int lineCount() const;
	int maxLineWidth() const;
	int naturalWidth() const;

	int hitTest(const QPoint &pos) const;
	void draw(
		QPainter *painter,
		const QPoint &origin,
		const QColor &textColor,
		const QVector<QTextLayout::FormatRange> &formats) const;

private:
	void markDirty();
	void ensureLayout() const;

	QString m_text;
	QFont m_font;
	QTextOption m_option;
	int m_width = 1;

	mutable std::unique_ptr<QTextLayout> m_layout;
	mutable int m_height = 0;
	mutable int m_lineCount = 0;
	mutable int m_maxLineWidth = 0;
	mutable bool m_dirty = true;
};
