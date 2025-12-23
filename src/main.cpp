#include "../eui/ehidpi.h"
#include "../eui/estyle.h"
#include "chat_section.h"

#include <QScreen>
#include <QApplication>
#include <QMainWindow>

#include <cmath>

namespace
{

	int ClampInt(int v, int lo, int hi)
	{
		return (v < lo) ? lo : (v > hi) ? hi
										: v;
	}

	int ComputeDprCeil()
	{
		const auto raw = qApp ? qApp->devicePixelRatio() : 1.0;
		return ClampInt(int(std::ceil(raw)), 1, 3);
	}

	int ComputeScreenScalePercent(QScreen *screen)
	{
		if (!screen)
		{
			return 100;
		}
		const auto dpi = screen->logicalDotsPerInch();
		const auto base = 96.0;
		const auto exact = dpi / base;
		const auto roundedTo5 = int(std::lround(exact * 20.0)) * 5;
		return ClampInt(roundedTo5, EStyle::kScaleMin, EStyle::kScaleMax);
	}

} // namespace

int main(int argc, char **argv)
{
	EHiDpi::InitQtHighDpi(false);

	QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("EUI Chat Framework"));

	EStyle::SetDevicePixelRatio(ComputeDprCeil());
	EStyle::SetScale(ComputeScreenScalePercent(app.primaryScreen()));

	QMainWindow window;
    window.setWindowTitle(QStringLiteral("EUI Chat Framework"));

	auto section = new ChatSection(&window);
	window.setCentralWidget(section);
    window.setMinimumWidth(760);
	window.resize(1200, 760);
	window.show();

	return app.exec();
}
