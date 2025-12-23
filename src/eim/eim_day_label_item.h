#pragma once

#include "../../eui/eelement.h"

#include <QString>
#include <QSize>

class EIMDayLabelItem final : public EElement
{
public:
	explicit EIMDayLabelItem(QString text);

	QSize sizeHintForWidth(int width) const override;
	void draw(QPainter *painter, const QRect &rect, qreal dpr) const override;

private:
	QString m_text;
	mutable QSize m_cachedSize;
	mutable int m_cachedWidth = 0;
	mutable double m_cachedFontScale = 1.0;
};
