#pragma once

#include "../../eui/eelement.h"

#include <QtGlobal>

class EIMHistoryItem;

class EIMElement : public EElement
{
public:
	explicit EIMElement(EIMHistoryItem *data);

	EIMHistoryItem *data() const;
	quint64 id() const;

private:
	EIMHistoryItem *m_data = nullptr;
};
