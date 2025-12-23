#include "eim_element.h"

#include "eim_history.h"

EIMElement::EIMElement(EIMHistoryItem *data)
	: m_data(data)
{
}

EIMHistoryItem *EIMElement::data() const
{
	return m_data;
}

quint64 EIMElement::id() const
{
	return m_data ? m_data->id() : 0;
}
