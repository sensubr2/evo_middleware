/**
* Copyright (c) Synamedia Limited 2019
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
* =============================
* AFMUserInterface header
* =============================
* AFMUserInterface headerfiles contains protoype and public and private variables.
* This class interacts with AppFrameworkManager Task to create, start, stop and destroy the Pre-Integrated OTT App
* Using AFM View
*/


#ifndef AFMUSERINTERFACE_H
#define AFMUSERINTERFACE_H

#include <QString>
#include <QUrl>
#include <QStringList>

#include "UserInterface.h"
#include "DataRequest.h"
#include "Intent.h"
#include "IntentInfo.h"
#include "cmaf_interface.h"
#include "AFMView.h"
#ifdef MERGE_CMAF_SERVICES
#include "sdlm_service/src/SDLM_Service.h"
#include "logging_service/src/Logging_Service.h"
#endif

namespace cmaf_appframeworkmgr
{
using namespace cmaf;

class CMAF_EXPORT AFMUserInterface : public UserInterface
{
    Q_OBJECT

public:
    /**
     * @brief default constructor
     */
    Q_INVOKABLE AFMUserInterface();

    /**
     * @brief copy constructor
     */
    Q_INVOKABLE AFMUserInterface(const AFMUserInterface &proxy);

    /**
     * @brief destructor
     */
    virtual ~AFMUserInterface();

    /**
     * @brief onCreate: takes care of the construction of the view also internally.
     * gets called from cmaf over proxy
     * take the default description from UserInterface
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

#ifdef MERGE_CMAF_SERVICES
    virtual void receive(const QString& type, const QString& senderName, const QString& string1, const QString& string2);
#endif
protected:

    /**
     * @brief handleIntent; takes care of validating and passing the intent to the view
     * view will take care of passing the request to AFM (AppFrameworkManager)
     * @return
     */
    bool handleIntent();

    /**
     * @brief getIntentInfo returns the IntentInfo of the received intent
     * @param receivedIntent input paramter with the intent data
     * @return IntentInfo with the info of the intent
     */
    IntentInfo getIntentInfo(Intent &receivedIntent);

    /**
     * @brief buildView overridden from AppProxy. Internally constructs and returns a AFMView.
     * @return VIew* - pointer to the proxy's view object.
     * @see AFMView
     */
    virtual View* buildView();

    /**
     * @brief getView returns the view associated with the UI if exists
     * @return View* object of the view
     */
    View* getView();
private:
    /**
     * @brief m_view object of the view attached to the useruinterface
     */
    AFMView *afm_view;
#ifdef MERGE_CMAF_SERVICES
    SDLM_Service    *sdlm;
    Logging_Service *logger;
#endif
};

} // namespace cmaf_appframeworkmgr

//Q_DECLARE_METATYPE(cmaf::AFMUserInterface)

#endif // AFMUSERINTERFACE_H
