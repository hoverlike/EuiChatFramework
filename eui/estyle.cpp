#include "estyle.h"

#include <QPoint>
#include <QSize>

#include <atomic>
#include <cmath>

namespace EStyle
{
	namespace
	{

		std::atomic<int> GlobalDpr{1};
		std::atomic<int> GlobalScalePercent{100};

		template <typename T>
		T Clamp(T value, T lo, T hi)
		{
			return (value < lo) ? lo : (value > hi) ? hi
													: value;
		}

	} // namespace

	int DevicePixelRatio()
	{
		return GlobalDpr.load();
	}

	void SetDevicePixelRatio(int value)
	{
		value = Clamp(value, 1, 3);
		GlobalDpr.store(value);
	}

	int Scale()
	{
		return GlobalScalePercent.load();
	}

	void SetScale(int percent)
	{
		GlobalScalePercent.store(CheckScale(percent));
	}

	int CheckScale(int percent)
	{
		if (percent == kScaleAuto)
		{
			return percent;
		}
		return Clamp(percent, kScaleMin, kScaleMax);
	}

	int MaxScaleForRatio(int devicePixelRatio)
	{
		devicePixelRatio = Clamp(devicePixelRatio, 1, 3);
		switch (devicePixelRatio)
		{
		case 1:
			return 300;
		case 2:
			return 200;
		case 3:
			return 150;
		}
		return 200;
	}

	int ConvertScale(int value)
	{
		return ConvertScale(value, Scale());
	}

	int ConvertScale(int value, int scalePercent)
	{
		return int(std::lround(double(value) * double(scalePercent) / 100.0));
	}

	QSize ConvertScale(QSize value)
	{
		return QSize(ConvertScale(value.width()), ConvertScale(value.height()));
	}

	QPoint ConvertScale(QPoint value)
	{
		return QPoint(ConvertScale(value.x()), ConvertScale(value.y()));
	}

} // namespace Style
