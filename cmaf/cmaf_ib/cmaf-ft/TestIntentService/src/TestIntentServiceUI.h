#ifndef TESTINTENTSERVICEUI_H
#define TESTINTENTSERVICEUI_H

#include "UserInterface.h"

#include "DataRequest.h"
#include "Intent.h"
#include "IntentInfo.h"
#include "cmaf_interface.h"
#include "TestIntentServiceView.h"
#include <QString>
#include <QUrl>
#include <QStringList>
#include <QDBusConnection>

namespace cmaf
{

class View;

/**
 * @brief  This class is responsible for receiving the intent request as JSON
 * and issue intent request to CMAF.
 */
class CMAF_EXPORT TestIntentServiceUI : public UserInterface
{
    Q_OBJECT

public:
    /**
     * @brief default constructor : takes care of initializing and
     * registering to dbus adapter to recieve request from test code
     * to request for intent to CMAF
     */
    Q_INVOKABLE TestIntentServiceUI();

    /**
     * @brief copy constructor
     */
    Q_INVOKABLE TestIntentServiceUI(const TestIntentServiceUI &proxy);

    /**
     * @brief destructor
     */
    virtual ~TestIntentServiceUI();

    //take the default description from UserInterface
    /**
     * @brief onCreate: takes care of the construction of the view also internally.
     * gets called from cmaf over proxy
     */
    virtual void onCreate();

    /**
     * @brief onStart Overridden from UserInterface
     * gets called from cmaf over proxy
     */
    virtual void onStart();

    /**
     * @brief onStop Overridden from UserInterface
     * gets called from cmaf over proxy
     */
    virtual void onStop();

    /**
     * @brief onDestroy Overridden from UserInterface
     * gets called from cmaf over proxy
     */
    virtual void onDestroy();

public Q_SLOTS: // METHODS
    /**
     * @brief StartWithIntent call from the test application with the intent data
     */
    bool StartWithIntent(const QString &action, const QString &type, const QString &data);
    /**
     * @brief onIntentResult Callback from the intent provider via cmaf
     */
    Q_INVOKABLE virtual void onIntentResult(Intent intent, bool success, const QString& data);
    /**
     * @brief GetIntentResult : call from the test application to fetch the response from intent provider
     */
    QString GetIntentResult();
protected:

    QUrl onStartImpl(const QUrl& packageInfoUrl, bool receivedIntent = false, const QString& href = QString());

    /**
     * @brief buildView overridden from AppProxy. Internall returns a TestIntentServiceView.
     * @return the proxy's view.
     * @see TestIntentServiceView
     */
    virtual View* buildView();
    /**
     * @brief getView
     * @return object of the view
     */
    View* getView();
private:
    /**
     * @brief intentResult : saves the string from the onIntentResult callback from provider in this string.
     */
    QString intentResult;
    /**
     * @brief testIntent ; object of the intent created locally from the data recieved from StartWithIntent call
     */
    Intent testIntent;

    /**
     * @brief m_view object of the view attached to the useruinterface
     */
    TestIntentServiceView *m_view;
};

} // namespace cmaf

#endif // TESTINTENTSERVICEUI_H
