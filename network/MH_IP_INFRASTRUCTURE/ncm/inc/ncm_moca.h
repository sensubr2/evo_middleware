/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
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


#ifndef _NCM_MOCA_H_
#define _NCM_MOCA_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <ncm_types.h>

/*!
 * @addtogroup  NCM_MOCA
 * @{
 */


#define NCM_MOCA_MAX_PASSWORD_LENGTH  (18U) /*!< @brief  Maximum length of a password string, including 0 terminator. */


/*! @brief  Password string. Format must be 12 to 17 numeric characters longs.
 */
typedef char NCM_MOCA_Password_t[NCM_MOCA_MAX_PASSWORD_LENGTH];


/*! @brief Supported frequency bands. Bitmask of @ref NCM_MOCA_FREQUENCY_BAND_UNDEF "NCM_MOCA_FREQUENCY_BAND_*"
 *  @sa NCM_MOCA_SetOperatingBand
 */
typedef uint32_t NCM_MOCA_FrequencyBand_t;

#define NCM_MOCA_FREQUENCY_BAND_UNDEF   (0x00000000U)
#define NCM_MOCA_FREQUENCY_BAND_A       (0x00000001U)
#define NCM_MOCA_FREQUENCY_BAND_B       (0x00000002U)
#define NCM_MOCA_FREQUENCY_BAND_C1      (0x00000004U)
#define NCM_MOCA_FREQUENCY_BAND_C2      (0x00000008U)
#define NCM_MOCA_FREQUENCY_BAND_D       (0x00000010U)
#define NCM_MOCA_FREQUENCY_BAND_E       (0x00000020U)
#define NCM_MOCA_FREQUENCY_BAND_C3      (0x00000040U)
#define NCM_MOCA_FREQUENCY_BAND_C4      (0x00000080U)



typedef uint32_t NCM_MOCA_ChannelFrequency_t;

#define NCM_MOCA_CHANNEL_FREQUENCY_UNDEF    (0x00000000U)   /*!< @brief  Undefined MoCA channel frequency. */
#define NCM_MOCA_CHANNEL_FREQUENCY_AUTO     (0x00000001U)   /*!< @brief  MoCA channel frequency is automatically decided by the MoCA interface. */
#define NCM_MOCA_CHANNEL_FREQUENCY_875MHZ   (0x00000002U)   /*!< @brief  MoCA channel frequency is 875MHz, channel A1. */
#define NCM_MOCA_CHANNEL_FREQUENCY_900MHZ   (0x00000004U)   /*!< @brief  MoCA channel frequency is 900MHz, channel B1. */
#define NCM_MOCA_CHANNEL_FREQUENCY_925MHZ   (0x00000008U)   /*!< @brief  MoCA channel frequency is 925MHz, channel C1. */
#define NCM_MOCA_CHANNEL_FREQUENCY_950MHZ   (0x00000010U)   /*!< @brief  MoCA channel frequency is 950MHz, channel C2. */
#define NCM_MOCA_CHANNEL_FREQUENCY_975MHZ   (0x00000020U)   /*!< @brief  MoCA channel frequency is 975MHz, channel C3. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1000MHZ  (0x00000040U)   /*!< @brief  MoCA channel frequency is 1000MHz, channel C4. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1150MHZ  (0x00000080U)   /*!< @brief  MoCA channel frequency is 1150MHz, channel D1. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1200MHZ  (0x00000100U)   /*!< @brief  MoCA channel frequency is 1200MHz, channel D2. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1250MHZ  (0x00000200U)   /*!< @brief  MoCA channel frequency is 1250MHz, channel D3. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1300MHZ  (0x00000400U)   /*!< @brief  MoCA channel frequency is 1300MHz, channel D4. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1350MHZ  (0x00000800U)   /*!< @brief  MoCA channel frequency is 1350MHz, channel D5. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1400MHZ  (0x00001000U)   /*!< @brief  MoCA channel frequency is 1400MHz, channel D6. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1450MHZ  (0x00002000U)   /*!< @brief  MoCA channel frequency is 1450MHz, channel D7. */
#define NCM_MOCA_CHANNEL_FREQUENCY_1500MHZ  (0x00004000U)   /*!< @brief  MoCA channel frequency is 1500MHz, channel D8. */

#define NCM_MOCA_CHANNEL_FREQUENCY_500MHZ   (0x00008000U)   /*!< @brief  MoCA channel frequency is 500MHz, channel E1. Only if MoCA 1.1 Band E extensions are supported. */
#define NCM_MOCA_CHANNEL_FREQUENCY_525MHZ   (0x00010000U)   /*!< @brief  MoCA channel frequency is 525MHz, channel E2. Only if MoCA 1.1 Band E extensions are supported. */
#define NCM_MOCA_CHANNEL_FREQUENCY_550MHZ   (0x00020000U)   /*!< @brief  MoCA channel frequency is 550MHz, channel E3. Only if MoCA 1.1 Band E extensions are supported. */
#define NCM_MOCA_CHANNEL_FREQUENCY_575MHZ   (0x00040000U)   /*!< @brief  MoCA channel frequency is 575MHz, channel E4. Only if MoCA 1.1 Band E extensions are supported. */
#define NCM_MOCA_CHANNEL_FREQUENCY_600MHZ   (0x00080000U)   /*!< @brief  MoCA channel frequency is 600MHz, channel E5. Only if MoCA 1.1 Band E extensions are supported. */


typedef enum
{
    NCM_MOCA_INTERFACE_STATE_UNDEF  = 0U,   /*!< @brief  Undefined */
    NCM_MOCA_INTERFACE_STATE_LINK_UP,       /*!< @brief  The MoCA network interface state is 'Up' and connected to a MoCA network.
                                                         IP data may be sent and received.
                                             */
    NCM_MOCA_INTERFACE_STATE_LINK_DOWN,     /*!< @brief  The MoCA network interface state is 'Down' and not connected to a MoCA network.
                                                         IP data can neither be sent nor received.
                                             */
    NCM_MOCA_INTERFACE_STATE_LINK_SEARCHING,/*!< @brief  The MoCA interface is searching for an existing MoCA network,
                                                         or searching for a node with which to create a network.
                                                         IP data can neither be sent nor received.
                                             */
    /*NCM_MOCA_INTERFACE_STATE_LINK_CLOSING,
    NCM_MOCA_INTERFACE_STATE_LINK_RESETTING,*/
    NCM_MOCA_INTERFACE_STATE_LASTVALUE      /*!< @brief  Last value */
} NCM_MOCA_InterfaceState_t;


/*!
 * @brief  Set the link privacy password.
 * This function requires to open a configuration.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   password        Password string. Format must be 12 to 17 numeric characters longs.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              The operation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_MOCA_SetPassword(sess, interface.name, "012345678912");
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set MoCA password on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_SetPassword(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        const NCM_MOCA_Password_t   password);


/*!
 * @brief  Get the configured link privacy password.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   password        Password string. Format is 12 to 17 numeric characters longs.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              The operation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_MOCA_Password_t l_password = "";
 *
 *      l_status = NCM_MOCA_GetPassword(sess, interface.name, l_password);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to get MoCA password on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *      else {
 *          NCM_TESTS_LOG_INFO(("Currently configured MoCA password on iface %s is \"%s\"",
 *                                      interface.name, l_password));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_GetPassword(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_Password_t         password);


/*!
 * @brief  Set the MoCA band in which the device shall operate.
 * This function requires to open a configuration.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   operatingBand   The operating band. This shall be one of the @ref NCM_MOCA_FREQUENCY_BAND_UNDEF "NCM_MOCA_FREQUENCY_BAND_*" constants.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_MOCA_SetOperatingBand(sess, interface.name, NCM_MOCA_FREQUENCY_BAND_E);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set MoCA band on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_SetOperatingBand(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_FrequencyBand_t    operatingBand);



/*!
 * @brief  Get the configured MoCA band in which the device shall operate.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   operatingBand   The operating band. This shall be one of the @ref NCM_MOCA_FREQUENCY_BAND_UNDEF "NCM_MOCA_FREQUENCY_BAND_*" constants.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_MOCA_FrequencyBand_t  l_operatingBand = NCM_MOCA_FREQUENCY_BAND_UNDEF;
 *
 *      l_status = NCM_MOCA_GetOperatingBand(sess, interface.name, NCM_MOCA_FREQUENCY_BAND_E);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("failed to set MoCA band on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *      else {
 *          NCM_TESTS_LOG_INFO(("Currently configured MoCA band on iface %s is %#x",
 *                                      interface.name, l_operatingBand));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_GetOperatingBand(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_FrequencyBand_t  * operatingBand);



/*!
 * @brief  Set the MoCA channel frequency to use.
 * This function requires to open a configuration.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   frequency       The channel frequency. This shall be one of the @ref NCM_MOCA_CHANNEL_FREQUENCY_UNDEF "NCM_MOCA_CHANNEL_FREQUENCY_*" constants.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_MOCA_SetFrequency(sess, interface.name, NCM_MOCA_CHANNEL_FREQUENCY_AUTO);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to set MoCA frequency on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_SetFrequency(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        NCM_MOCA_ChannelFrequency_t frequency);



/*!
 * @brief  Get the MoCA channel frequency currently in use.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   currentFrequency The current frequency in use. This shall be one of the @ref NCM_MOCA_CHANNEL_FREQUENCY_UNDEF "NCM_MOCA_CHANNEL_FREQUENCY_*" constants.
 *                              This field is only valid if @ref NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED "NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED" has been sent.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_MOCA_ChannelFrequency_t l_currentFrequency = NCM_MOCA_CHANNEL_FREQUENCY_UNDEF;
 *
 *      l_status = NCM_MOCA_GetCurrentFrequency(sess, interface.name, &l_currentFrequency);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to get MoCA frequency on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *      else {
 *          NCM_TESTS_LOG_INFO(("Current MoCA frequency on iface %s is %#x",
 *                                      interface.name, l_currentFrequency));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_GetCurrentFrequency(
        NCM_SESSION_Handle_t            sessionHandle,
        const NCM_IF_Name_t             ifName,
        NCM_MOCA_ChannelFrequency_t   * currentFrequency);



/*!
 * @brief  Enable the Wake on Beacon mode of the MoCA interface.
 * This function requires to open a configuration.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   isWoBEnabled    True if Wake on Beacon is enabled.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG            The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_MOCA_SetWakeOnBeaconEnabled(sess, interface.name, true);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to enable Wake on MoCA on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_SetWakeOnBeaconEnabled(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_IF_Name_t         ifName,
        bool                        isWoBEnabled);



/*!
 * @brief  Get the MoCA interface state.
 *
 * @param[in]   sessionHandle   Session Handle.
 * @param[in]   ifName          Interface name.
 * @param[in]   interfaceState  The current interface state. This shall be one of the @ref NCM_MOCA_INTERFACE_STATE_UNDEF "NCM_MOCA_INTERFACE_STATE_*" constants.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              An internal failure occurred.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED        This action is not supported by this interface.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_Interface_t interface)
 *  {
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *      NCM_MOCA_InterfaceState_t l_interfaceState = NCM_MOCA_INTERFACE_STATE_UNDEF;
 *
 *      l_status = NCM_MOCA_GetState(sess, interface.name, &l_interfaceState);
 *      if(l_status != NCM_STATUS_OK)
 *      {
 *          NCM_TESTS_LOG_INFO(("Failed to get MoCA interface state on iface %s with %#x",
 *                                      interface.name, l_status));
 *      }
 *      else {
 *          NCM_TESTS_LOG_INFO(("Current MoCA interface state on iface %s is %#x",
 *                                      interface.name, l_interfaceState));
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_MOCA_GetState(
        NCM_SESSION_Handle_t            sessionHandle,
        const NCM_IF_Name_t             ifName,
        NCM_MOCA_InterfaceState_t     * interfaceState);


/*! @} */ /* NCM_MOCA */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_MOCA_ */
