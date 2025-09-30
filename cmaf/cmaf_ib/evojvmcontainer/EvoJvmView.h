/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef EVOJVMVIEW_H
#define EVOJVMVIEW_H

#include "KeyController.h"
#include "evojvmcontainer_interface.h"

#include "View.h"
#include "Intent.h"
#include "IntentInfo.h"
#include <QString>

namespace cmaf_evo_jvm
{
using namespace cmaf;

/**
 *
 * @brief This is the view for this component. The logic of this component to talk to
 * the remote JVM actually lies in this class. This uses the CiscoEvoJvmInterface,
 * which is the generated class from the Evojvmcontainer.xml
 * this contains all the interface messages and signals used for communicating with JVM
 * @see EvoJvmUserInterface
 */

class EvoJvmView : public QObject, public View
{
    Q_OBJECT

public:
    EvoJvmView(const QString& canonicalId);

    ~EvoJvmView();
    /**
     * @brief create-  this gets called from OnCreate in userinterface ;
     * while the view is actually being created here, it initializes the dbus interface
     * and registering slots to the signals here.
     */
    void create();
    /**
     * @brief destroy- it does the cleanup of the initalized items (done in Create) here
     * gets invoked from the cmaf proxy
     */
    void destroy();
    /**
     * @brief show - this gets called from cmaf via the proxy to bring this app in focus.
     */
    void show();
    /**
     * @brief hide - this is called by cmaf while switching to another/previous application
     */
    void hide();
    /**
     * @brief the keycontroller object is used to raise the back key; invoked by parent methods
     */
    void setKeyController(cmaf::KeyController *controller);
    /**
     * @brief the handleIntent is invoked by the userinterface, the intent handling implemented in
     * evojvmcontainer is to validte the uri and pass it to JVM via DBUS(loadURL)
     */
    bool handleIntent(cmaf::Intent intent);

public slots:
    /**
     * @brief this gets invoked on the unhandled key signal raised by JVM,
     * this raises a back key, and this will cause the previous/intent_requestor to come in focus
     */
    void unhandledBackKeySlot(const QString keycode);
    /**
     * @brief the actionStatusSlot gets invoked on getting an actionStatus signal from the JVM,
     * this gets invoked for all the actions we request JVM to do (SHOW, HIDE, LOAD,DESTROY)
     */
    void actionStatusSlot(const QString& action,const QString& status);

private slots:
    /**
     * @brief serviceOwnerChanged signal is raised by the dbus deamon when the
     * adaoptor comes up or goes down. this will set the status of the evoengineUP flag
     * based on which, we are forwarding the requsts from cmaf to the JVM
     */
    void serviceOwnerChangedSlot(const QString& serviceName, const QString& oldOwner, const QString& newOwner);
private:
    /**
     * @brief the loadUrl funtion is responsible for actually sending the url to JVM
     * error cases, will raise a failed intent response.
     *
     */
    void loadUrl(QString Url);
    /**
     * @brief raiseBackKey- will create a back key and raise it to cmaf.
     * cmaf, on recieving the back key will - ideally hide this and bring the
     * previous/calling application in focus.
     *
    */
    void raiseBackKey();
    /**
     * @brief postIntentFailure posts the intent failure with reason back to cmaf
     * @param error
     */
    void postIntentFailure(const QString &error);
    /**
     * @brief postIntentSuccess posts the intent result back top cmaf
     */
    void postIntentSuccess(const QString &msg);

    /**
     * @brief saves the url of the previous request, to ignore duplicate requests
     *
    */
    QString m_url;

    /**
     * @brief saves the canonical id, currently only used for debugging
     *
    */
    QString m_canonicalId;
    /**
     * @brief saves the requested intent details in the object
     *
    */
    Intent m_intent;
    /**
     * @brief the dbus interface to comminicate with remote JVM
     *
    */
    CiscoEvoJvmInterface * m_evojvmviewInterface;
    /**
     * @brief sets the status of the remote JVM engine.
     *
    */
    bool m_evoengineUp;
    /**
     * @brief generic dbus interface to recieve generic braodcast dbus signals
     * used by us to see if the remote JVM is going down or coming up
     *
    */
    QDBusConnectionInterface* m_dbusIface;
    /**
     * @brief keycontroller object, set by the parent, used to raise the backkey
     *
    */
    KeyController* m_keyController;
};

}
#endif // EVOJVMVIEW_H
