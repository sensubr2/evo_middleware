/*
 * Copyright Synamedia, All rights reserved
 */

#ifndef EVOJVMUSERINTERFACE_H
#define EVOJVMUSERINTERFACE_H

#include <QString>
#include <QUrl>
#include <QStringList>

#include "UserInterface.h"
#include "DataRequest.h"
#include "Intent.h"
#include "IntentInfo.h"
#include "cmaf_interface.h"
#include "EvoJvmView.h"

namespace cmaf_evo_jvm
{
using namespace cmaf;

/**
 * @brief  This class is responsible for loading the view for Evolution Java Apps
 * Implement this class to inherit the features from UserInterface.
 */
class CMAF_EXPORT EvoJvmUserInterface : public UserInterface
{
    Q_OBJECT

public:
    /**
     * @brief default constructor
     */
    Q_INVOKABLE EvoJvmUserInterface();

    /**
     * @brief copy constructor
     */
    Q_INVOKABLE EvoJvmUserInterface(const EvoJvmUserInterface &proxy);

    /**
     * @brief destructor
     */
    virtual ~EvoJvmUserInterface();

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

protected:

    /**
     * @brief handleIntent; takes care of validating and passing the intent to the view
     * view will take care of passing the request to JVM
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
     * @brief buildView overridden from AppProxy. Internally constructs and returns a EvoJvmAppView.
     * @return VIew* - pointer to the proxy's view object.
     * @see EvoJvmAppView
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
    EvoJvmView *m_view;
};

} // namespace cmaf_evo_jvm

//Q_DECLARE_METATYPE(cmaf::EvoJvmUserInterface)

#endif // EVOJVMUSERINTERFACE_H
