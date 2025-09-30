#ifndef SSACTION_H
#define SSACTION_H

#include <QObject>
#include <QQmlEngine>
#include <QJSEngine>
#include <QDebug>

class SSAction : public QObject
{
    Q_OBJECT
public:
    explicit SSAction();
    static void registerPluginTypes();

    static QObject *qmlInstance(QQmlEngine *engine, QJSEngine *scriptEngine)
    {
        Q_UNUSED(engine);
        Q_UNUSED(scriptEngine);

        return new SSAction;
    }

    //This invokable method is used to only showcase that we can use updateSettings from qml 
    Q_INVOKABLE void updateSettings();

};

#endif // SSACTION_H

