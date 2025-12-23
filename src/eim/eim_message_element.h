#pragma once

#include "eim_element.h"
#include "../../eui/etextlayout.h"

#include <QImage>
#include <QPixmap>

class EIMMessageData;

class EIMMessageElement final : public EIMElement
{
public:
	explicit EIMMessageElement(EIMMessageData *data);

	bool supportsSelection() const override;
	int hitTestSelectionPosition(const QPoint &localPos) const override;
	void setSelectionRange(int from, int to) override;
	void clearSelection() override;
	QString selectedText() const override;

	QSize sizeHintForWidth(int width) const override;
	void draw(QPainter *painter, const QRect &rect, qreal dpr) const override;

	EIMMessageData *messageData() const;

private:
	void ensureLayout(int maxWidth) const;
	void ensureImageCache(qreal dpr) const;

	mutable int m_cachedMaxWidth = 0;
	mutable int m_cachedHeight = 0;
	mutable QRect m_bubble;
	mutable QRect m_textRect;
	mutable QRect m_imageRect;
	mutable QRect m_avatarRect;
	mutable QPixmap m_imageCache;
	mutable QSize m_imageCacheLogicalSize;
	mutable qreal m_imageCacheDpr = 0.0;
	mutable ETextLayout m_textLayout;
	mutable double m_cachedFontScale = 1.0;

	bool m_hasSelection = false;
	int m_selStart = 0;
	int m_selEnd = 0;
};
