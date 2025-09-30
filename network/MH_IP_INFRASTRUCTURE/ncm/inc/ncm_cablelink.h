#ifndef _NCM_CABLELINK_H_
#define _NCM_CABLELINK_H_

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010-2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */


#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_CABLELINK
 * @{
 */



/**************************/
/*        Include         */
/**************************/

/* NCM headers */
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */


/***************************************************************************
 *          Defines
 ***************************************************************************/

/*!
 * @brief Type used to define a frequency on the cable, in Hertz.
 *
 * @see NCM_CableLink_SetScanList()
 *
 */
typedef uint32_t NCM_CableLink_Frequency_t;


/*!
 * @brief Type used to define a symbol rate in kilobauds (kBd).
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef uint32_t NCM_CableLink_SymbolRate_t;

/*!
 * @brief Power level in units of 0.1 dBmV (decibels referred to 1 millivolt assuming a 75 ohm impedance). For example, 10.5 dBmV is represented by a value of 105).
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef uint32_t NCM_CableLink_PowerLevel_t;

/*!
 * @brief Signal-to-noise power ratio in units of 0.1 dB. For example, 10.5 dB is represented by a value of 105.
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef uint32_t NCM_CableLink_SNR_t;

/*!
 * @brief Modulation type.
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef uint32_t NCM_CableLink_Modulation_t;

/*!< @brief The modulation is of Quadrature Phase Shift Keying type. */
#define NCM_CABLELINK_MODULATION_QPSK           (0x00000001U)
/*!< @brief The modulation is of 8 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_8QAM           (0x00000008U)
/*!< @brief The modulation is of 16 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_16QAM          (0x00000010U)
/*!< @brief The modulation is of 32 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_32QAM          (0x00000020U)
/*!< @brief The modulation is of 64 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_64QAM          (0x00000040U)
/*!< @brief The modulation is of 128 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_128QAM         (0x00000080U)
/*!< @brief The modulation is of 256 Quadrature amplitude modulation type. */
#define NCM_CABLELINK_MODULATION_256QAM         (0x00000100U)


/*!
 * @brief Annex type definitions for the annex used by the cable link (see ITU-R J.0083 - Transmission of Television, Sound Programme and other Multimedia Signals).
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef uint32_t NCM_CableLink_Annex_t;

/*!< @brief The cable link uses Annex A. */
#define NCM_CABLELINK_ANNEX_A           (0x00000001U)
/*!< @brief The cable link uses Annex B. */
#define NCM_CABLELINK_ANNEX_B           (0x00000002U)


/***************************************************************************
 *          Enums
 ***************************************************************************/


/*!
 * @enum NCM_CableLink_State_t
 * @brief Current state of the cable link.
 * @par Description
 *  Enumeration type for the status of the cable link.
 *
 * @see NCM_CableLink_GetState()
 *
 */
typedef enum
{
    NCM_CABLELINK_STATE_UNDEF                   = (0U), /*!< @brief Not used */
    NCM_CABLELINK_STATE_OTHER                   = (1U),
    NCM_CABLELINK_STATE_NOT_READY               = (2U), /*!< @brief This is the default value and indicates that other variables in the service table are not in a valid state. */
    NCM_CABLELINK_STATE_NOT_SYNCHRONIZED        = (3U),
    NCM_CABLELINK_STATE_PHY_SYNCHRONIZED        = (4U),
    NCM_CABLELINK_STATE_DS_TOPOLOGY_RESOLUTION_IN_PROGRESS  = (5U),
    NCM_CABLELINK_STATE_US_PARAMETERS_ACQUIRED  = (6U), /*!< @brief The upstream parameters have been received by the cable interface. */
    NCM_CABLELINK_STATE_RANCMNG_IN_PROGRESS     = (7U),
    NCM_CABLELINK_STATE_RANCMNG_COMPLETE        = (8U), /*!< @brief The cable interface has completed ranging and all automatic adjustments. */
    NCM_CABLELINK_STATE_EAE_IN_PROGRESS         = (9U),
    NCM_CABLELINK_STATE_DHCPV4_IN_PROGRESS      = (10U),
    NCM_CABLELINK_STATE_DHCPV6_IN_PROGRESS      = (11U),
    NCM_CABLELINK_STATE_DHCPV4_COMPLETE         = (12U),
    NCM_CABLELINK_STATE_DHCPV6_COMPLETE         = (13U),
    NCM_CABLELINK_STATE_TOD_ESTABLISHED         = (14U),   /*!< @brief The cable interface has received the IP address for the TOD server. */
    NCM_CABLELINK_STATE_SECURITY_ESTABLISHED    = (15U),
    NCM_CABLELINK_STATE_CONFIG_FILE_DOWNLOAD_COMPLETE   = (16U),
    NCM_CABLELINK_STATE_REGISTRATION_IN_PROGRESS        = (17U),
    NCM_CABLELINK_STATE_REGISTRATION_COMPLETE   = (18U),    /*!< @brief The cable interface has registered with the CMTS. */
    NCM_CABLELINK_STATE_ACCESS_DENIED           = (19U),    /*!< @brief The cable interface of the Network Gateway has been set in a deny state by the ISP. */
    NCM_CABLELINK_STATE_OPERATIONAL             = (20U),    /*!< @brief The cable interface is now operational.*/
    NCM_CABLELINK_STATE_BPI_INIT                = (21U),
    NCM_CABLELINK_STATE_FORWARDING_DISABLED     = (22U),
    NCM_CABLELINK_STATE_RF_MUTE_ALL             = (23U),
    NCM_CABLELINK_STATE_LASTVALUE               = (24U) /*!< @brief Not used */
} NCM_CableLink_State_t;



/*!
 * @enum NCM_CableLink_ScanStatus_t
 * @brief Current state of the frequencies scanning.
 * @par Description
 *  Enumeration type for the scanning status of frequencies.
 *
 * @see NCM_CableLink_GetScanStatus()
 *
 */
typedef enum
{
    NCM_CABLELINK_SCAN_STATUS_UNDEF             = (0U), /*!< @brief Not used */
    NCM_CABLELINK_SCAN_STATUS_RUNNING           = (1U), /*!< @brief The frequencies scan is running. */
    NCM_CABLELINK_SCAN_STATUS_COMPLETED_OK      = (2U), /*!< @brief The frequencies scan is completed and DOCSIS frequency has been found. */
    NCM_CABLELINK_SCAN_STATUS_COMPLETED_FAILED  = (3U), /*!< @brief The frequencies scan is completed but DOCSIS frequency has not been found. */
    NCM_CABLELINK_SCAN_STATUS_RUNNING_LIST      = (4U), /*!< @brief The frequencies scan is running on the custom list. */
    NCM_CABLELINK_SCAN_STATUS_COMPLETED_LIST_OK = (5U), /*!< @brief The frequencies scan of the custom list is completed and DOCSIS frequency has been found. */
    NCM_CABLELINK_SCAN_STATUS_LASTVALUE         = (6U)  /*!< @brief Not used */
} NCM_CableLink_ScanStatus_t;



/***************************************************************************
 *          Structures
 ***************************************************************************/


/*!
 * @brief Cable link info structure.
 *
 * @see NCM_CableLink_GetInfo()
 *
 */
typedef struct
{
    NCM_CableLink_Annex_t       annex;      /*!< @brief  This variable indicates the version of the annex of ITU-R J.0083 to be used by the modem. */
    NCM_CableLink_SNR_t         downstreamSNR;          /*!< @brief  This variable indicates the signal-to-noise ratio. */
    NCM_CableLink_Frequency_t   downstreamFrequency;    /*!< @brief  This variable specifies the center frequency for the downstream channel to be used by the modem. */
    NCM_CableLink_Modulation_t  downstreamModulation;   /*!< @brief  This variable indicates the modulation type associated with the downstream channel. */
    uint32_t                    downstreamChannelID;    /*!< @brief  This variable specifies channel ID for the upstream channel to be used by the modem. */
    NCM_CableLink_SymbolRate_t  downstreamSymbolRate;
    NCM_CableLink_PowerLevel_t  downstreamPowerLevel;   /*!< @brief  This variable indicates the downstream power level used by the modem. */
    NCM_CableLink_Frequency_t   upstreamFrequency;      /*!< @brief  This variable specifies the center frequency for the upstream channel to be used by the modem. */
    NCM_CableLink_Modulation_t  upstreamModulation;     /*!< @brief  This variable indicates the modulation type associated with the upstream channel. */
    uint32_t                    upstreamChannelID;      /*!< @brief  This variable specifies channel ID for the upstream channel to be used by the modem. */
    NCM_CableLink_SymbolRate_t  upstreamSymbolRate;
    NCM_CableLink_PowerLevel_t  upstreamPowerLevel;     /*!< @brief  This variable indicates the upstream power level used by the modem. */
} NCM_CableLink_Info_t;


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*!
 * @brief Retrieve the current state of this cable link interface.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] state         State of the cable link.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_CableLink_State_t l_state;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_CableLink_GetState(l_sess, l_interfaces[l_i].name, &l_state);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CableLink_GetState(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_State_t * state);


/*!
 * @brief Retrieve the current information about this cable link interface.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] info          The cable link information.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_CableLink_Info_t l_info;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_CableLink_GetInfo(l_sess, l_interfaces[l_i].name, &l_info);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CableLink_GetInfo(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_Info_t * info);

/*!
 * @brief Retrieve the current frequencies scan status.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] scanListStatus Status of the scan.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_CableLink_Info_t l_info;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_CableLink_GetInfo(l_sess, l_interfaces[l_i].name, &l_info);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CableLink_GetScanStatus(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_ScanStatus_t * scanStatus);


/*!
 * @brief Set a predefined list of frequencies to scan.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in]  frequencies   Predefined list of frequencies to scan.
 * @param[in]  nbFreq        Number of frequencies in the list.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 *     		NCM_CableLink_Frequency_t l_cl_freq[K_NCM_MAX_SCAN_FREQ_NB];
 * 			uint32_t l_i = 0U;
 * 			NCM_CableLink_Info_t l_info;
 *
 *			memset(l_cl_freq, 0, sizeof(l_cl_freq));
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_CableLink_SetScanList(l_sess, l_interfaces[l_i].name, l_cl_freq,K_NCM_MAX_SCAN_FREQ_NB);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CableLink_SetScanList(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq);


/*! @} */ /* NCM_CABLELINK */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_CABLELINK_H_ */

