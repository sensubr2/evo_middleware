#include "cmafevent.h"

//constructor
CmafEvent::CmafEvent()
{
    m_type = "";
    m_response = "";
    m_info = "";
}

//meathod that holds the response from CMAF through receive meathod.
CmafEvent::CmafEvent(QString type, QString response, QString info)
{
    m_type = type;
    m_response = response;
    m_info = info;
}

//tests if its a valid event or not
void CmafEvent::setValid(bool valid)
{
    m_valid = valid;
}
