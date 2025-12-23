#include "eim_style.h"

#include "../../eui/estyle.h"
#include <algorithm>
#include <cmath>

namespace EIMStyle
{
	namespace
	{
		double g_fontScale = 1.0;
	}

	int BubbleMaxWidth()
	{
		return EStyle::ConvertScale(420);
	}

	QMargins BubblePadding()
	{
		return QMargins(
			EStyle::ConvertScale(14),
			EStyle::ConvertScale(12),
			EStyle::ConvertScale(14),
			EStyle::ConvertScale(12));
	}

	int BubbleRadius()
	{
		return EStyle::ConvertScale(16);
	}

	int ImageMaxHeight()
	{
		return EStyle::ConvertScale(320);
	}

	double FontScale()
	{
		return g_fontScale;
	}

	void SetFontScale(double scale)
	{
		if (scale < 0.85)
		{
			scale = 0.85;
		}
		else if (scale > 1.3)
		{
			scale = 1.3;
		}
		g_fontScale = scale;
	}

	int UiFontSize(int base)
	{
		const auto scaled = static_cast<int>(std::lround(EStyle::ConvertScale(base) * g_fontScale));
		return std::max(1, scaled);
	}

	int AvatarSize()
	{
		return EStyle::ConvertScale(32);
	}

	int AvatarGap()
	{
		return EStyle::ConvertScale(12);
	}

	QFont MessageFont()
	{
		QFont font;
		font.setPixelSize(UiFontSize(13));
		return font;
	}

	QColor BubbleOut()
	{
		return QColor(0xDC, 0xF7, 0xE6);
	}

	QColor BubbleIn()
	{
		return QColor(0xFF, 0xFF, 0xFF);
	}

	QColor TextOut()
	{
		return QColor(0x1F, 0x23, 0x28);
	}

	QColor TextIn()
	{
		return QColor(0x1F, 0x23, 0x28);
	}

	QColor SelectionOut()
	{
		return QColor(0xB9, 0xE8, 0xD1);
	}

	QColor SelectionIn()
	{
		return QColor(0xE6, 0xEC, 0xF3);
	}

} // namespace EIMStyle
