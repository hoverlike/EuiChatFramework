#include "eelement.h"

void EElement::setLayoutAlignment(Alignment alignment)
{
	if (m_layoutAlignment == alignment)
	{
		return;
	}
	m_layoutAlignment = alignment;
}

EElement::Alignment EElement::layoutAlignment() const
{
	return m_layoutAlignment;
}

QSize EElement::sizeHintForWidth(int width) const
{
	Q_UNUSED(width);
	return QSize();
}

void EElement::setLayoutWidth(int width)
{
	if (m_layoutWidth == width)
	{
		return;
	}
	m_layoutWidth = width;
}

int EElement::layoutWidth() const
{
	return m_layoutWidth;
}

bool EElement::supportsSelection() const
{
	return false;
}

int EElement::hitTestSelectionPosition(const QPoint &localPos) const
{
	Q_UNUSED(localPos);
	return -1;
}

void EElement::setSelectionRange(int from, int to)
{
	Q_UNUSED(from);
	Q_UNUSED(to);
}

void EElement::clearSelection()
{
}

QString EElement::selectedText() const
{
	return QString();
}
