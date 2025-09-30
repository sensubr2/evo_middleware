#ifndef CMAF_INTENT_H
#define CMAF_INTENT_H

#include <QObject>
#include <QVariant>
#include <QString>
#include <QEventLoop>
#include "util.h"
/**
 * @brief The CMAFIntent class
 * this class is used to talk to TestIntentService (an UI component)
 * which takes intent request over dbus and submits it to CMAF
 */
class CMAFIntent : public QObject
{
    Q_OBJECT
public:
    /**
     * @brief CMAFIntent constructor
     */
    CMAFIntent();
    /**
     * @brief CMAFIntent destructor
     */
    ~CMAFIntent();
    /**
     * @brief startWithIntent this is the function that takes the intent data
     * and sends it over dbus to TestIntentprovider
     * @param action - intent action as a string
     * @param type - intent type as a string
     * @param data - intent data as a string
     * @return boolean to say if the post to the Testintentrequestor succceeded or not
     */
    bool startWithIntent(QString action, QString type, QString data);
    /**
     * @brief getIntentResult fetches the intent result from the testIntentService
     * @return returns the value fetched from the testIntentService.
     */
    QString getIntentResult();

private:
    QString m_dest;
    QString m_path;
    QString m_interface;
};

#endif // CMAF_INTENT_H
