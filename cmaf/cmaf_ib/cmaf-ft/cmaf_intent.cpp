#include "cmaf_intent.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QDebug>
#include <QTest>

static QString TESTINTENT_SERVICENAME = "com.cisco.test.intentservice";
static QString TESTINTENT_SERVICEPATH = "/com/cisco/test/intentservice";
static QString TESTINTENT_INTERFACE = "com.cisco.test.intentservice";

// Used to Switch between required services to be tested.
CMAFIntent::CMAFIntent()
{
    m_dest = TESTINTENT_SERVICENAME;
    m_path = TESTINTENT_SERVICEPATH;
    m_interface = TESTINTENT_INTERFACE;
}

CMAFIntent::~CMAFIntent()
{

}


bool CMAFIntent::startWithIntent(QString action, QString type, QString data)
{
    QList<QVariant> cmaf_args;
    cmaf_args.append(action);
    cmaf_args.append(type);
    cmaf_args.append(data);
    qDebug() << "CMAFIntent::startWithIntent called with :" <<  action << " : " <<  type << " : "<< data;
    return Util::dbus_send(m_dest, m_path, m_interface, "StartWithIntent", cmaf_args);
}

QString CMAFIntent::getIntentResult()
{
    QString result = Util::dbus_call_sync(m_dest, m_path, m_interface, "GetIntentResult");
    qDebug() << "CMAFIntent::getIntentResult : " << result;
    return result;
}
