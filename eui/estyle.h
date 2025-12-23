#pragma once

#include <QPoint>
#include <QSize>

namespace EStyle
{

    constexpr int kScaleAuto = -1;
    constexpr int kScaleMin = 50;
    constexpr int kScaleMax = 300;

    int DevicePixelRatio();
    void SetDevicePixelRatio(int value);

    int Scale();
    void SetScale(int percent);

    int CheckScale(int percent);
    int MaxScaleForRatio(int devicePixelRatio);

    int ConvertScale(int value);
    int ConvertScale(int value, int scalePercent);
    QSize ConvertScale(QSize value);
    QPoint ConvertScale(QPoint value);

} // namespace Style
