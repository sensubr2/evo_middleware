/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */

/*
 *========================
 * DiagnosticsInterface.h
 *========================
 * This Class is responsible for providing Diagnostics Information of the Pre-Integrated
 * OTT Application to Middleware Process using the AppEngine RPC Client.
 */

#include <QDebug>
#include "cmaflogger.h"
#include "DiagnosticsInterface.h"


using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of Global Variables
 **************************************************************************
 */
DiagnosticsInterface* DiagnosticsInterface::m_pDiagInterfaceInstance = NULL;

namespace cmaf_appframeworkmgr
{

/**
 * @brief DiagnosticsInterface, this Class is responsible for providing Diagnostics Information
 *        of the Pre-Integrated OTT Application to Middleware Process using the AppEngine RPC Client.
 */


/**
 * @brief DiagnosticsInterface() - constructor for DiagnosticsInterface.
 */
DiagnosticsInterface::DiagnosticsInterface ()
{
    qDebug() << "Initializing with default Constructor";
    m_pAFMRPCClientInstance = NULL;
}


/**
 * @brief ~DiagnosticsInterface() - destructor for DiagnosticsInterface.
 */
DiagnosticsInterface::~DiagnosticsInterface ()
{
    qDebug() << "Destructor Triggered";
    m_pDiagInterfaceInstance = NULL;
}


/**
 * @brief  getInstance() - provides Singleton Instance of DiagnosticsInterface.
 * @param  None.
 * @return Returns DiagnosticsInterface Instance on Success and NULL on Failure.
 */
DiagnosticsInterface* DiagnosticsInterface::getInstance(void)
{
    /* Check if Singleton Instance of DiagnosticsInterface is already available.
     * If not, create a new Singleton Instance for the DiagnosticsInterface */
    if (m_pDiagInterfaceInstance == NULL)
    {
        qDebug() << "Creating new Singleton Instance";

        m_pDiagInterfaceInstance = new DiagnosticsInterface();

        if (NULL == m_pDiagInterfaceInstance)
        {
            qWarning() << "Failed to Create Singleton Instance";
        }
    }
    else
    {
        qDebug() << "Return Existing Singleton Instance";
    }

    return(m_pDiagInterfaceInstance);
}


/**
 * @brief init() - Initializes Diagnostics Interface.
 * @param  None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status DiagnosticsInterface::init()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    /* Get AFM RPC Client Instance */
    m_pAFMRPCClientInstance = AFMRPCClient::getInstance();

    if (NULL == m_pAFMRPCClientInstance)
    {
        qWarning() << "Failed to get AFM RPC Client Instance";
    }
    else
    {
        qDebug() << "Successfully got AFM RPC Client Instance";
        retStatus = AFM_STATUS_SUCCESS;
    }

    return retStatus;
}


/**
 * @brief term() - Terminates Diagnostics Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status DiagnosticsInterface::term()
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of this API

    /* Termination of AFM RPC Client will done by AFM View, so update its reference to NULL */
    m_pAFMRPCClientInstance = NULL;

    return retStatus;
}


/**
 * @brief setOttAppCount() - Sets OTT App Count required for App Diagnostics using RPC Client.
 * @param ottAppCount - OTT Application Count.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status DiagnosticsInterface::setOttAppCount(uint8_t ottAppCount)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    if ((AFM_APP_ID_MAX < ottAppCount) || (0 == ottAppCount))
    {
        qWarning() << "InValid OTT App Count. ottAppCount:" << ottAppCount;
    }
    else
    {
        /* Set OTT App Info Count */
        retStatus = m_pAFMRPCClientInstance->setOttAppCount(ottAppCount);

        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Set OTT App Count:" << ottAppCount;
            retStatus = AFM_STATUS_FAILED;
        }
        else
        {
            qInfo() << "Successfully Set OTT App Count:" << ottAppCount;
        }
    }

    return retStatus;
}


/**
 * @brief setOttAppInfo() - Sets OTT App Info required for App Diagnostics using RPC Client.
 * @param ottAppIndex - OTT Application Index
 * @param ottAppInfo - OTT Application Info containing Name, Version, Metadata.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status DiagnosticsInterface::setOttAppInfo(uint8_t ottAppIndex, PreIntOttApplnInfo ottAppInfo)

{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API

    /* Set App Information required for Diagnostics from each of the Apps */
    if (ottAppIndex < AFM_APP_ID_MAX)
    {
        retStatus = m_pAFMRPCClientInstance->setOttAppDiagInfo(ottAppIndex,
                                                               ottAppInfo.m_name,
                                                               ottAppInfo.m_version,
                                                               ottAppInfo.m_metaInfo);
        if (AFM_STATUS_SUCCESS == retStatus)
        {
            qInfo() << "Set OTT App Info for App @ Index:" << ottAppIndex;
        }
        else
        {
            qWarning() << "Failed to Set OTT App Info for App @ Index:" << ottAppIndex;
            retStatus = AFM_STATUS_FAILED;
        }
    }
    else
    {
        qWarning() << "Invalid OTT App Index:" << ottAppIndex;
    }

    return retStatus;
}


}

/* DiagnosticsInterface.cpp */
