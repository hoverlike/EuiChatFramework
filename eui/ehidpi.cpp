#include "ehidpi.h"

#include <QByteArray>
#include <QProcessEnvironment>
#include <QtGlobal>
#include <QApplication>

namespace EHiDpi
{

	void InitQtHighDpi(bool fractionalScalingEnabled)
	{
#if QT_VERSION < QT_VERSION_CHECK(6, 2, 0)
		qputenv("QT_DPI_ADJUSTMENT_POLICY", "AdjustDpi");
#endif

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
		QApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
		QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);
#endif

#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
		if (fractionalScalingEnabled)
		{
			QApplication::setHighDpiScaleFactorRoundingPolicy(
				Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
		}
		else
		{
			QApplication::setHighDpiScaleFactorRoundingPolicy(
				Qt::HighDpiScaleFactorRoundingPolicy::RoundPreferFloor);
		}
#else
		(void)fractionalScalingEnabled;
#endif
	}

} // namespace EHiDpi
