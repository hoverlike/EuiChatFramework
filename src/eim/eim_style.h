#pragma once

#include <QMargins>
#include <QColor>
#include <QFont>

namespace EIMStyle
{

    int BubbleMaxWidth();
    QMargins BubblePadding();
    int BubbleRadius();
    int ImageMaxHeight();
    int AvatarSize();
    int AvatarGap();
    double FontScale();
    void SetFontScale(double scale);
    int UiFontSize(int base);

    QFont MessageFont();
    QColor BubbleOut();
    QColor BubbleIn();
    QColor TextOut();
    QColor TextIn();
    QColor SelectionOut();
    QColor SelectionIn();

} // namespace EIMStyle
