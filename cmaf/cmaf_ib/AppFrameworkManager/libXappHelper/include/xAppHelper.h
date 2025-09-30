/*
 * Copyright (c) Synamedia Limited 2021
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
 * ============================
 * xAppHelperApi.h
 * ============================
 * @brief  This class is a singleton class responsible for providing the APIs of XAppHelper.
 */

#ifndef __XAPPHELPER_H_
#define __XAPPHELPER_H_

#include <string>
#include <vector>
#include <map>
#include "xAppHelperDef.h"

/*
 ******************************************************************************
 * List of Namespaces Used
 ******************************************************************************
 */
 using namespace std;
/*
 **************************************************************************
 * Class and Function Prototype
 **************************************************************************
 */

  /**
    * @brief XAppHelperApi, provides Helper library APIs.
    */
class xAppHelper {
private:

    bool                                m_isInitialized;        //Variable holding xAppHelper Initialization status
    XAppInterfaceV0                     *m_pAppInterface;       //Contians Feature version and no of Apps CB func
    Xapp_info                           *m_pAppInfo;            //Contians Request callback function
    static xAppHelper                   *m_pxAppHelperInstance; //Singleton Instance of the XAPP Helper API
    map <string, txAppResponseCBList>   m_pAppResponseCBList;   //Contians Response callback function

  /**
    * @brief  xAppHelper is the constructor for xAppHelper
    */
    xAppHelper(void);

public:

  /**
    * @brief  ~xAppHelper is the destructor for xAppHelper
    */
    ~xAppHelper();

  /**
    * @brief  getInstance gets Singleton instance of XAppHelperInterface
    * @param  None.
    * @return Returns xAppHelper object.
    *         Returns Instance if already exists or creates new instance.
    */
    static xAppHelper* getInstance(void);

  /**
    * @brief isxAppHelperInitialised    returns Init Status of XappHelper.
    * @param None.
    * @return true - If Initialized and false - if not Initialized.
    */
    inline bool isxAppHelperInitialised(void)
    {
        return m_isInitialized;
    }

  /**
    * @brief  setxAppHelperInitialised   API to set the xAppHelper Init status
    * @param  xAppInitialize             Set to true - xAppHelper Initialized false - DeInitialized
    * @return None
    */
    inline void setxAppHelperInitialised(bool xAppInitialize)
    {
        m_isInitialized = xAppInitialize;
    }

  /**
    * @brief  setInterfaceReqCB     xAppHelper Sets the calbacks for AFM to get no of Apps and App info.
    * @param  ptrInterface[out]     Structure of XappInterfaceV0 which hold the Callbacks
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t setInterfaceReqCB(XAppInterfaceV0 *ptrInterface);

  /**
    * @brief  setAppInfoReqCB       xAppHelper Sets the request calbacks for AFM to
    *                               launch, exit, reset and settings change.
    * @param  ptrAppInfo[out]       Xapp_info which filled with callback function of Launch, Exit , reset, etc .
    * @param  nrApps                Number of supported Apps
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t setAppInfoReqCB(Xapp_info *ptrAppInfo, uint8_t nrApps);

  /**
    * @brief  setOrClearAppsResponseCB      Sets the response calbacks which to notify AFM
    *                                       of confirm launch, confirm exit, confirm reset and confirm settings change.
    * @param  pappName                      name of the App.
    * @param  xAppResponseCB                Response callback function - for Launch, Exit , Notify, etc
    * @param  xAppRespType                  Response type to indentify the callbacks
    * @param  xAppResCBReset                true Set the callback with NULL.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t setOrClearAppsResponseCB(const unsigned char *pappName,
                                                txAppResponseCBList xAppResponseCB,
                                                exAppResponseCBType xAppRespType,
                                                bool xAppResCBReset);
  /**
    * @brief  getAppsResponseCB     Gets the response calbacks for xapphelper to report back to AFM
    * @param  pappName              name of the App.
    * @param  xAppResponseCB[out]   Contians Response callback function of Launch, Exit , Reset, etc
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t getAppsResponseCB(const unsigned char    *pappName,
                                        txAppResponseCBList  &xAppResposeCB);

};
#endif // __XAPPHELPER_H_
