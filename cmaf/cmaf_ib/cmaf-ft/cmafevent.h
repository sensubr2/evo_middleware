/**
 * The Class CmafEvent holds the json response it gets from cmaf in its arguments.
 */
#ifndef CMAFEVENT_H
#define CMAFEVENT_H

#include <QDebug>
#include <QString>

class CmafEvent
{
public:
    CmafEvent();
    CmafEvent(QString type, QString response, QString info);

    QString type() const
    {
        return m_type;
    }
    QString response() const
    {
        return m_response;
    }
    QString info() const
    {
        return m_info;
    }
    bool isValid() const
    {
        return m_valid;
    }

    void setValid(bool valid);
    QString what();

private :
    QString m_type;
    QString m_response;
    QString m_info;
    bool m_valid;
};

#endif // CMAFEVENT_H
