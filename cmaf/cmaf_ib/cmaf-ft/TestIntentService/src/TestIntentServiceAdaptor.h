#ifndef TESTINTENTSERVICEADAPTOR_H
#define TESTINTENTSERVICEADAPTOR_H
#include <QtCore/QObject>
#include <QtDBus/QtDBus>
QT_BEGIN_NAMESPACE
class QByteArray;
template<class T> class QList;
template<class Key, class Value> class QMap;
class QString;
class QStringList;
class QVariant;
QT_END_NAMESPACE

/*
 * Adaptor class for interface com.cisco.test.intentservice
 */
class TestIntentServiceAdaptor: public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.cisco.test.intentservice")
    Q_CLASSINFO("D-Bus Introspection", ""
"  <interface name=\"com.cisco.test.intentservice\">\n"
"    <method name=\"StartWithIntent\">\n"
"      <arg direction=\"in\" type=\"s\" name=\"action\"/>\n"
"      <arg direction=\"in\" type=\"s\" name=\"type\"/>\n"
"      <arg direction=\"in\" type=\"s\" name=\"data\"/>\n"
"      <arg direction=\"out\" type=\"b\" name=\"result\"/>\n"
"    </method>\n"
"    <method name=\"GetIntentResult\">\n"
"      <arg direction=\"out\" type=\"s\" name=\"result\"/>\n"
"    </method>\n"
"  </interface>\n"
        "")
public:
    TestIntentServiceAdaptor(QObject *parent);
    virtual ~TestIntentServiceAdaptor();

public: // PROPERTIES
public Q_SLOTS: // METHODS
    bool StartWithIntent(const QString &action, const QString &type, const QString &data);
    QString GetIntentResult();
Q_SIGNALS: // SIGNALS
};

#endif // TESTINTENTSERVICEADAPTOR_H
