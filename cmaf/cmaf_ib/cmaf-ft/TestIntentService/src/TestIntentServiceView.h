#ifndef TESTINTENTSERVICEVIEW_H
#define TESTINTENTSERVICEVIEW_H

#include "KeyController.h"

#include "View.h"
#include <QString>
#include <QJsonObject>

namespace cmaf
{
/**
 *
 * @brief There is no actual view for this component. This is a
 * dummy implementation to take care of the cmaf dependancies.
 * only must impletemnt methods of the parent classes are implemented here.
 * we are using only the UI class.
 * @see TestIntentServiceUI
 */
class TestIntentServiceView : public QObject, public View
{
    Q_OBJECT

public:
    TestIntentServiceView(const QString& canonicalId);

    ~TestIntentServiceView();
    /**
     * @brief create this gets called from OnCreate in userinterface ;
     */
    void create();
    /**
     * @brief this is to do an object cleanup rather than/before deleting
     */
    void destroy();
    /**
     * @brief this gets called from cmaf via the proxy to bring this app in focus.
     */
    void show();
    /**
     * @brief this is called by cmaf while switching to another/previous application
     */
    void hide();
    /**
     * @brief the keycontroller object is used to raise the back key; invoked by parent methods
     */
    void setKeyController(cmaf::KeyController *controller);
    /**
     * @brief raises a back key, and this will cause the previous/intent_requestor to come in focus
     */
    void unhandledBackKeySlot();
private:
    /**
     * @brief keycontroller object, set by the parent, used to raise the backkey
     *
    */
    KeyController* m_keyController;

};

}

#endif // TESTINTENTSERVICEVIEW_H
