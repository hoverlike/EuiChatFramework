#pragma once

#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>

class QPainter;

class EElement
{
public:
	enum class Alignment
	{
		Left,
		Right,
		Center,
	};

	virtual ~EElement() = default;

	void setLayoutAlignment(Alignment alignment);
	Alignment layoutAlignment() const;

	virtual QSize sizeHintForWidth(int width) const;
	virtual void draw(QPainter *painter, const QRect &rect, qreal dpr) const = 0;

	void setLayoutWidth(int width);
	int layoutWidth() const;

	virtual bool supportsSelection() const;
	virtual int hitTestSelectionPosition(const QPoint &localPos) const;
	virtual void setSelectionRange(int from, int to);
	virtual void clearSelection();
	virtual QString selectedText() const;

private:
	int m_layoutWidth = 0;
	Alignment m_layoutAlignment = Alignment::Left;
};
