#ifndef ELAZYITEM_H
#define ELAZYITEM_H

#include <QPainter>
#include <QPoint>
#include <QRectF>
#include <QtGlobal>

class ELazyItem
{
public:
    virtual ~ELazyItem() = default;

    qint64 id = 0;
    int height = 0;
    int y = 0;

    bool isHovered = false;
    QRectF hitRect;

    int lastLayoutWidth = -1;
    int layoutRevision = 0;
    int lastLayoutRevision = -1;

    void invalidateLayout();
    bool layout(int width);

    virtual void doLayout(int width) = 0;
    virtual void paint(QPainter *p, int top, int width) = 0;
    virtual void onClick(QPoint pos);
};

#endif
