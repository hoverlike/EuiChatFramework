#include "elazyitem.h"

void ELazyItem::invalidateLayout()
{
    ++layoutRevision;
}

bool ELazyItem::layout(int width)
{
    if (width <= 0)
        return false;
    if (width == lastLayoutWidth && layoutRevision == lastLayoutRevision)
        return false;

    lastLayoutWidth = width;
    lastLayoutRevision = layoutRevision;

    int oldH = height;
    doLayout(width);
    return (height != oldH);
}

void ELazyItem::onClick(QPoint pos)
{
    Q_UNUSED(pos);
}
