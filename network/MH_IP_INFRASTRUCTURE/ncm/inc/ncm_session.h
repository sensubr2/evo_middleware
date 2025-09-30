#ifndef NCM_SESSION_H
#define NCM_SESSION_H

#ifdef __cplusplus
extern "C" {
#endif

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

#include <systemutil_handle.h>             /* SYSTEMUTIL_HDL_Handle_t */
#include <systemtime.h>             /* SYSTEMTIME_TIMEDATE */
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */

/*!
 *  @addtogroup NCM_SESSION
 *  @{
 */

/*!
 * @brief
 *  Creates a session between a client and the Network Configuration Management.
 *
 * @param[out] sessionHandle  A pointer to the session handle.
 * @param[in]  sListener      A listener to be called as a result of certain events @ref NCM_SESSION_Listener_t.
 * @param[in]  sUserContext   Pointer to an user context. The pointer will be forwarded during a call to @p sListener().
 *
 * @retval #NCM_STATUS_OK                   The session has been created successfully.
 * @retval #NCM_STATUS_FAILURE              The session can not be created.
 * @retval #NCM_STATUS_INVALID_PARAMETER    The listener is invalid.
 *
 * @par Description:
 *  First of all, the client shall open the session using the function
 *  @ref NCM_SESSION_CreateSession() with a listener function.
 *  The implementation shall fail if no listener is given.
 *  Secondly, the client shall subscribe to the event NCM shall monitor for it.
 *  The listener function @p sListener may be called by NCM right after the
 *  subscription if the event is true at the end of the
 *  NCM_SESSION_CreateSession() and every other time the event become true.
 *
 * @pre  NCM API shall be initialized.
 * @post A NCM session shall be created and given back.
 *
 * @see NCM_SESSION_DestroySession()
 *
 * @code
 *  extern void my_Listener(NCM_SESSION_Handle_t    sHandle,
 *                          NCM_SESSION_Event_t   * sEvents,
 *                          void                  * sUserContext);
 *  void main (void)
 *  {
 *      NCM_SESSION_Handle_t my_Handle;
 *
 *      memset(&my_Handle, 0, sizeof(my_Handle));
 *      if (NCM_SESSION_CreateSession(&my_Handle, &my_Listener, NULL) == NCM_STATUS_OK)
 *      {
 *         [...]
 *      }
 *      else
 *         printf("NCM_SESSION_CreateSession fails: Can't create the NCM session.\n");
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_SESSION_CreateSession(
        NCM_SESSION_Handle_t    * sessionHandle,
        NCM_SESSION_Listener_t    sListener,
        void                    * sUserContext);


/*!
 * @brief Destroys a previous created session.
 *  Destroys a previously created NCM session.
 *
 * @param[in] sessionHandle  The handle of the session.
 *
 * @retval #NCM_STATUS_OK                   The configuration has been opened.
 * @retval #NCM_STATUS_SESSION_BUSY         The session is still in use.
 * @retval #NCM_STATUS_CONFIG_BUSY          A NCM configuration is still opened and in use.
 * @retval #NCM_STATUS_FAILURE              The session can not be destroyed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    The handle is invalid.
 *
 * @pre  A NCM session shall have been created.
 * @pre  All NCM configurations such as #NCM_CONFIG_NEW or
 *         #NCM_CONFIG_CURRENT opened in the session @p sHandle
 *         shall have been closed before destroying the session.
 * @pre  All events subscribed in the session @p sHandle
 *         shall have been unsubscribed before destroying the session.
 * @post The given NCM session shall be destroyed.
 *
 * @see NCM_SESSION_CreateSession()
 *
 * @code
 *  extern void my_Listener(NCM_SESSION_Handle_t    sHandle,
 *                          NCM_SESSION_Event_t   * sEvents,
 *                          void                  * sUserContext);
 *  void main (void)
 *  {
 *      NCM_SESSION_Handle_t my_Handle;
 *
 *      memset(&my_Handle, 0, sizeof(my_Handle));
 *      if (NCM_SESSION_CreateSession(&my_Handle, &my_Listener, NULL) == NCM_STATUS_OK)
 *      {
 *          [...]
 *          switch (NCM_SESSION_DestroySession(&my_Handle))
 *          {
 *              case NCM_STATUS_OK:
 *              {
 *                  break;
 *              }
 *              case NCM_STATUS_SESSION_BUSY:
 *              {
 *                  printf("NCM_SESSION_DestroySession() fails because the session is still busy!\n");
 *                  break;
 *              }
 *              case NCM_STATUS_FAILURE:
 *              default:
 *              {
 *                  printf("NCM_SESSION_DestroySession() fails!\n");
 *                  break;
 *              }
 *          }
 *      }
 *      else
 *          printf("NCM_SESSION_CreateSession fails: Can't create the NCM session.\n");
 *      NCM_SESSION_Handle_t my_Handle;
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_SESSION_DestroySession(NCM_SESSION_Handle_t  sessionHandle);

/*!
 *  @addtogroup NCM_UPTIME
 *  @{
 */

/*!
 * @brief Get uptime of network connection of the STB
 *  Get the time since the network connection is up and functional.
 *
 * @param[in] sessionHandle  	The handle of the session.
 * @param[out] upTime  			Pointer to where the uptime value will be put.
 * @param[in] filterType  		NCM_UptimeFilter_t Filter for selecting layer 2 (ethernet/cable) or layer 3 (ip/global network) uptime.
 * @param[in] ifName			Interface name for layer 2 uptime (NULL for layer 3).
 *
 * @retval #NCM_STATUS_OK                   The uptime has been well retrieved.
 * @retval #NCM_STATUS_FAILURE              An error occurs.
 * @retval #NCM_STATUS_NO_INTERFACE         Bad interface name given in field @p ifName.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or several parameters are invalid.
 *
 *
 * @pre  A NCM session shall have been created.
 *
 * @code
 *
 *  void main (char *my_ifname)
 *  {
 *      SYSINIT_STATUS           l_status = NCM_STATUS_FAILURE;
 *      NCM_SESSION_Handle_t     l_sess;
 *      uint32_t                 l_uptime = 0U;
 *
 *      [...]
 *
 *      l_status = NCM_SESSION_GetUptime(l_sess, &l_uptime, NCM_SESSION_UPTIME_GLOBAL_NETWORK, NULL);
 *      if ( !SYSTEM_STATUS_IS_OK(l_status) )
 *      {
 *          printf("NCM_SESSION_GetUptime() fails: %#x.\n", l_status);
 *      }
 *      else
 *      {
 *          printf("The Uptime is %lu second%s.\n", l_uptime, l_uptime>1U?"s":"");
 *      }
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_SESSION_GetUptime(NCM_SESSION_Handle_t sessionHandle, uint32_t* upTime, NCM_UptimeFilter_t filterType, const NCM_IF_Name_t ifName);

/*! @} */ /* NCM_UPTIME */

/*! @} */ /* NCM_SESSION */

/*!
 *  @addtogroup NCM_EVENT
 *  @{
 */

/*!
 * @brief Subscribe to events.
 *  Indicates to NCM a list of events which will have to be monitored.
 *
 * @param[in] sessionHandle The handle of the session.
 * @param[in] sEvents       Array of NCM_SESSION_Event_t to monitor.
 * @param[in] sNumEvents    Number of NCM_SESSION_Event_t structures in the array @p sEvents.
 *
 * @par Description:
 *   Subscribe to the list of events. If one of the listed event occurs, NCM will call the NCM_SESSION_Listener_t()
 *   (previously registered by NCM_SESSION_CreateSession()) and fill the parameters the handle @p sHandle,
 *   the user context @p sUserContext and the events @p sEvents which have occurred.
 *   The NCM_SESSION_Listener_t() is called by NCM right after the subscription if the event is true at
 *   the end of the NCM_SESSION_CreateSession and every other time the event become true.\n\n
 *   In case of failure, all events given in the call are unsubscribed.
 *   Events subscribed by previous successfull call of NCM_SESSION_MonitorEvents() are not unsubscribed.\n\n
 *   To unsubscribe all events, call NCM_SESSION_MonitorEvents() with only the event #NCM_SESSION_EVENT_TYPE_NONE.
 *
 * @retval #NCM_STATUS_OK                    The event list has been subscribed.
 * @retval #NCM_STATUS_FAILURE               The event subscribing failed.
 * @retval #NCM_STATUS_EXIST                 At least one event is already subscribed.
 * @retval #NCM_STATUS_NO_INTERFACE          Bad interface name given in field @p sEvents.ncm_event_u.interface.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 *
 * @pre  A NCM session shall have been created.
 * @post The events shall be unsubscribed before destroying the session @p sHandle.
 *
 * @see NCM_SESSION_UnmonitorEvents(), NCM_SESSION_GetMonitoredEvents(), NCM_SESSION_DestroySession()
 *
 * @code
 *  extern void my_Listener(NCM_SESSION_Handle_t    sHandle,
 *                          NCM_SESSION_Event_t   * sEvents,
 *                          void                  * sUserContext);
 *
 *  void main (char *my_ifname)
 *  {
 *      NCM_SESSION_Handle_t my_Handle;
 *      NCM_SESSION_Event_t  my_Events[3];
 *
 *      memset(&my_Handle, 0, sizeof(my_Handle));
 *      if (NCM_SESSION_CreateSession(&my_Handle, &my_Listener, NULL) == NCM_STATUS_OK)
 *      {
 *          memset(&my_Events[0], 0, sizeof(my_Events));
 *
 *          my_Events[0].events = NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED;
 *          strncpy(my_Events[0].ncm_event_u.interface,
 *                  my_ifname,
 *                  sizeof(my_Events[0].ncm_event_u.interface));
 *
 *          my_Events[1].events = NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED;
 *          strncpy(my_Events[1].ncm_event_u.interface,
 *                  my_ifname,
 *                  sizeof(my_Events[1].ncm_event_u.interface));
 *
 *          my_Events[2] = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET;
 *          my_Events[3] = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET;
 *
 *          if (NCM_SESSION_MonitorEvents(&my_Handle, &my_Events, 3) == NCM_STATUS_OK)
 *          {
 *              [...]
 *          }
 *          else
 *          {
 *              printf("NCM_SESSION_MonitorEvents() fails: Can't subscribe event.\n");
 *          }
 *          switch (NCM_SESSION_DestroySession(&my_Handle))
 *          {
 *              case NCM_STATUS_OK:
 *              {
 *                  break;
 *              }
 *              case NCM_STATUS_SESSION_BUSY:
 *              {
 *                  printf("NCM_SESSION_DestroySession() fails because the session is still busy!\n");
 *                  break;
 *              }
 *              case NCM_STATUS_FAILURE:
 *              default:
 *              {
 *                  printf("NCM_SESSION_DestroySession() fails!\n");
 *                  break;
 *              }
 *          }
 *      }
 *      else
 *      {
 *          printf("NCM_SESSION_CreateSession fails: Can't create the NCM session.\n");
 *      }
 *      [...]
 *      / * Unsubscribe all events. * /
 *      memset(&my_Events[0], 0, sizeof(my_Events));
 *
 *      my_Events[0].events = NCM_SESSION_EVENT_TYPE_NONE;
 *      memset(&(my_Events[0].ncm_event_u), 0, sizeof(my_Events[0].ncm_event_u));
 *      if (NCM_SESSION_MonitorEvents(&my_Handle, &my_Events, 1) == NCM_STATUS_OK)
 *      {
 *          [...]
 *      }
 *      else
 *      {
 *          printf("NCM_SESSION_MonitorEvents() fails: Can't unsubscribe events.\n");
 *      }
 *  }
 * @endcode
 *
 * @image html NCM_PPP_ERROR_Seq_Diagram.png "Sequence diagram to monitor PPP error"
 * @image rtf NCM_PPP_ERROR_Seq_Diagram.png "Sequence diagram to monitor PPP error"
 *
 *
 */
SYSTEM_STATUS NCM_SESSION_MonitorEvents(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_SESSION_Event_t * sEvents,
        uint32_t                    sNumEvents);


 /*!
  * @brief Unsubscribe from some events.
  *  Indicates to NCM a list of events which will no more be monitored.
  *
  * @param[in] sessionHandle The handle of the session.
  * @param[in] sEvents       Array of NCM_SESSION_Event_t to unmonitor.
  * @param[in] sNumEvents    Number of NCM_SESSION_Event_t structures in the array @p sEvents.
  *
  * @par Description:
  *   Unsubscribe from the list of events.
  *   In case of failure, some events may stay subscribed.
  *
  * @retval #NCM_STATUS_OK                    The event list has been subscribed.
  * @retval #NCM_STATUS_FAILURE               The event subscribing failed.
  * @retval #NCM_STATUS_NO_EXIST              At least one event was not subscribed.
  * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
  *
  * @pre  A NCM session shall have been created.
  * @post The events shall be unsubscribed before destroying the session @p sHandle.
  *
  * @see NCM_SESSION_MonitorEvents(), NCM_SESSION_GetMonitoredEvents(), NCM_SESSION_DestroySession()
  *
  * @code
  *  extern void my_Listener(NCM_SESSION_Handle_t    sHandle,
  *                          NCM_SESSION_Event_t   * sEvents,
  *                          void                  * sUserContext);
  *
  *  void main (char *my_ifname)
  *  {
  *      NCM_SESSION_Handle_t my_Handle;
  *      NCM_SESSION_Event_t  my_Events[3];
  *
  *      memset(&my_Handle, 0, sizeof(my_Handle));
  *      if (NCM_SESSION_CreateSession(&my_Handle, &my_Listener, NULL) == NCM_STATUS_OK)
  *      {
  *          memset(&my_Events[0], 0, sizeof(my_Events));
  *
  *          my_Events[0].events = NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED;
  *          strncpy(my_Events[0].ncm_event_u.interface,
  *                  my_ifname,
  *                  sizeof(my_Events[0].ncm_event_u.interface));
  *
  *          my_Events[1].events = NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED;
  *          strncpy(my_Events[1].ncm_event_u.interface,
  *                  my_ifname,
  *                  sizeof(my_Events[1].ncm_event_u.interface));
  *
  *          my_Events[2] = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET;
  *          my_Events[3] = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET;
  *
  *          if (NCM_SESSION_MonitorEvents(&my_Handle, &my_Events, 3) == NCM_STATUS_OK)
  *          {
  *              [...]
  *          }
  *          else
  *          {
  *              printf("NCM_SESSION_MonitorEvents() fails: Can't subscribe event.\n");
  *          }
  *      }
  *      else
  *      {
  *          printf("NCM_SESSION_CreateSession fails: Can't create the NCM session.\n");
  *      }
  *      [...]
  *
  *      / * Unsubscribe an event. * /
  *      if (NCM_SESSION_UnmonitorEvents(&my_Handle, &my_Events, 1) == NCM_STATUS_OK)
  *      {
  *          [...]
  *      }
  *      else
  *      {
  *          printf("NCM_SESSION_UnmonitorEvents() fails: Can't unsubscribe events.\n");
  *      }
  *  }
  * @endcode
  *
  */
SYSTEM_STATUS NCM_SESSION_UnmonitorEvents(
        NCM_SESSION_Handle_t        sessionHandle,
        const NCM_SESSION_Event_t * sEvents,
        uint32_t                    sNumEvents);


/*!
 * @brief Gets back the monitored events for the NCM client.
 *
 * @param[in]  sessionHandle      The handle of the session.
 * @param[out] sEvents            Array of monitored NCM_SESSION_Event_t which NCM_SESSION_Event_t::events field of the last entry must be @e NULL.
 * @param[in]  sNumEvents         The number of NCM_SESSION_Event_t allocated to store the array @p sEvents.
 * @param[out] sNumEventsReturned Pointer to the number of members in the @p sEvents array that have been filled in,
 *                                 or the number of members that exist if this is greater than @p sNumEvents.
 *
 * @par Description:
 *  The implementation shall complete the @p sEvents array as far as space
 *  allows, and set the @p sNumEventsReturned field to the number of entries
 *  completed.\n
 *  If the session events list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p sEvents array
 *  and shall set the @p sNumEventsReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p sNumEvents). The client may call this function again having allocated
 *  a larger array for @p sEvents.
 *
 *
 * @retval #NCM_STATUS_OK                    The configuration has been opened.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p sEvents events has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will be typically due to the array being too small
 *                                              to fit all the information into.
 *
 * @pre  A NCM session shall have been created.
 *
 * @see NCM_SESSION_MonitorEvents()
 *
 * @code
 *  void function (NCM_SESSION_Handle_t *my_Handle)
 *  {
 *      NCM_SESSION_Event_t   * my_Events = NULL;
 *      uint32_t                l_nb_event_allocated = 0U, l_nb_event = 0U;
 *      SYSTEM_STATUS           l_ret = NCM_STATUS_OK;
 *
 *      [...]
 *
 *      while ((l_ret = NCM_SESSION_GetMonitoredEvents(my_Handle, my_Events, l_nb_event_allocated, &l_nb_event)) == NCM_STATUS_OVERFLOW)
 *      {
 *          my_Events = (NCM_SESSION_Event_t *)realloc(my_Events, l_nb_event*sizeof(NCM_SESSION_Event_t));
 *          if (my_Event == NULL)
 *          {
 *              l_ret = NCM_STATUS_FAILURE;
 *              break;
 *          }
 *          memset(my_Events, 0, l_nb_event*sizeof(NCM_SESSION_Event_t));
 *          l_nb_event_allocated = l_nb_event;
 *      }
 *      if (l_ret == NCM_STATUS_OK)
 *      {
 *          / * NCM_SESSION_GetMonitoredEvents() returns NCM_STATUS_OK * /
 *          [...]
 *      }
 *      else
 *      {
 *          / * NCM_SESSION_GetMonitoredEvents() returns NCM_STATUS_FAILURE * /
 *          [...]
 *      }
 *
 *      [...]
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_SESSION_GetMonitoredEvents(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_SESSION_Event_t       * sEvents,
        uint32_t                    sNumEvents,
        uint32_t                  * sNumEventsReturned);


/*!
 * @brief  Return the type of content corresponding to a received event.
 *
 * @par Description:
 *  This function allows to know the type of content corresponding to a received event.
 *  If needed, it can be called in the NCM session listener callback @ref NCM_SESSION_Listener_t.
 *
 * @param[in] eventType     Received event type.
 * @param[in] contentType   Type of content in an event of the type given by eventType.
 *
 * @retval #NCM_STATUS_OK                   The content type is returned.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The eventType is not valid, or contentType is NULL.
 */
SYSTEM_STATUS NCM_SESSION_GetEventContentType(
        NCM_SESSION_EventType_t         eventType,
        NCM_SESSION_EventContentType_t *contentType);


/*! @} */ /* NCM_EVENT */

/*!
 *  @addtogroup NCM_CONFIG
 *  @{
 */

/*!
 * @brief Open a network configuration.
 *
 * @param[in] sessionHandle Session handle.
 * @param[in] configuration Configuration to open.
 *
 * @retval #NCM_STATUS_OK                    The configuration has been opened.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration is already opened in another session.
 * @retval #NCM_STATUS_NO_FILE               The configuration does not yet exist.
 *                                              For instance, the @ref NCM_CONFIG_BOOT has not yet been created.
 * @retval #NCM_STATUS_FAILURE               The opening failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The handle @p sessionHandle and/or the configuration @p configuration is invalid.
 * @pre  No configuration shall still be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_CONFIG_GetConfiguration(), NCM_CONFIG_CloseConfiguration()
 * @see NCM_CONFIG_ApplyConfiguration()
 *
 * @code
 *     [...]
 *     switch (NCM_CONFIG_OpenConfiguration(my_Handle, NCM_CONFIG_CURRENT))
 *     {
 *         case NCM_STATUS_OK:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE;
 *             my_Event.mcn_event_u.config = NCM_CONFIG_CURRENT;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_CONFIG_OpenConfiguration() fails: Can't open the current configuration.\n");
 *             return;
 *         }
 *     }
 *     [...]
 * @endcode
 */
SYSTEM_STATUS NCM_CONFIG_OpenConfiguration(
        NCM_SESSION_Handle_t  sessionHandle,
        NCM_Configuration_t   configuration);


/*!
 * @brief Get the name of the opened network configuration.
 *
 * @param[in]  sessionHandle Session handle.
 * @param[out] configuration Configuration to open.
 *
 * @retval #NCM_STATUS_OK                    The configuration has been opened.
 * @retval #NCM_STATUS_FAILURE               The opening failed.
 * @retval #NCM_STATUS_NO_CONFIG             No configuration is opened.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The handle @p session_handle and/or the configuration @p configuration is invalid.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_CONFIG_OpenConfiguration(), NCM_CONFIG_CloseConfiguration()
 * @see NCM_CONFIG_ApplyConfiguration()
 *
 * @code
 *  void function (NCM_SESSION_Handle_t *my_Handle)
 *  {
 *      NCM_Configuration_t  my_conf;
 *
 *      [...]
 *      switch (NCM_CONFIG_GetConfiguration(&my_Handle, &my_conf))
 *      {
 *          case NCM_STATUS_OK:
 *          {
 *              break;
 *          }
 *          case NCM_STATUS_NO_CONFIG:
 *          {
 *              printf("No configuration file opens.\n");
 *              break;
 *          }
 *          default:
 *          case NCM_STATUS_FAILURE:
 *          {
 *              printf("NCM_CONFIG_OpenConfiguration() fails: Can't open the current configuration.\n");
 *              break;
 *          }
 *      }
 *      [...]
 *  }
 * @endcode
 */
SYSTEM_STATUS NCM_CONFIG_GetConfiguration(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_Configuration_t   * configuration);


/*!
 * @brief Start applying the change into the TCP/IP stack.
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 *
 * @par Description:
 * The function will start the application of the network configuration handle in the
 * previously opened configuration. If no configuration is opened, the function fails
 * and returns @ref NCM_STATUS_NO_CONFIG.
 * If the function successes, the network configuration is started to be applied.
 *
 * @note
 *  The implementation will inform the caller when the configuration has been applied
 *  by calling the listener with the event @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED if and
 *  only if the caller has previously called NCM_SESSION_MonitorEvents() to subcribe to this event.
 *
 * @attention
 *  Until the apply is not finished, nothing can be done on this
 *  configuration such as modify (add, delete and retrieve) and close.
 *  The client shall wait until its NCM callback has return the status of the apply.
 *
 * @retval #NCM_STATUS_OK                    The configuration has been applied with success.
 * @retval #NCM_STATUS_FAILURE               NCM failed to starting applying the configuration.
 * @retval #NCM_STATUS_NO_CONFIG             No configuration is opened.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration @ref NCM_CONFIG_CURRENT is already opened in another session.
 *                                           Consequently, the configuration @ref NCM_CONFIG_CURRENT can not be modified.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The handle @p session_handle is invalid.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @post If a failure occurs during the apply, all changes in the TCP/IP stack are undone.
 * @post If the caller was subscribed to event @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED, it will be sent with the error status that produced the fail.
 *
 * @see NCM_CONFIG_GetConfiguration(), NCM_CONFIG_CloseConfiguration()
 * @see NCM_CONFIG_OpenConfiguration()
 *
 * @code
 *     [...]
 *     switch (NCM_CONFIG_ApplyConfiguration(my_Handle))
 *     {
 *         case NCM_STATUS_OK:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * Open the configuration * /
 *             my_OpenConfiguration(&my_Handle, NCM_CONFIG_CURRENT);
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE;
 *             my_Event.mcn_event_u.config = NCM_CONFIG_CURRENT;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_CONFIG_ApplyConfiguration() fails: Can't apply the current configuration.\n");
 *             return;
 *         }
 *     }
 *     [...]
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CONFIG_ApplyConfiguration(NCM_SESSION_Handle_t  sessionHandle);

/*!
 * @brief Abort a pending change to the IP stack configuration.
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 *
 * @par Description:
 *  The function will abort the application of the network configuration handle in the
 *  previously opened configuration. If no configuration is currently being applied, the function fails
 *  and returns @ref NCM_STATUS_NO_CONFIG.
 *  If the function successes, the network configuration is not applied.
 *
 * @note
 *  The implementation will inform the called when the configuration has been aborted
 *  by calling the listener with the event @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED with the adequate result (@ref NCM_STATUS_CONFIG_ABORTED) if and
 *  only if the called has previously called NCM_SESSION_MonitorEvents() to subcribe to this event.
 *  If a fallback action was ongoing when NCM_CONFIG_AbortConfiguration is called, nothing will be done as the result will be the same.
 *
 * @attention
 *  Until the abort is not completed, nothing can be done on this
 *  configuration such as modify (add, delete and retrieve) and close.
 *  The client shall wait until its NCM callback has returned the status of the abort.
 *
 * @retval #NCM_STATUS_OK                    The config beeing applied will be aborted.
 * @retval #NCM_STATUS_FAILURE               NCM failed to abort the configuration.
 * @retval #NCM_STATUS_NO_CONFIG             No configuration is being applied at the moment of the call.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_CONFIG_GetConfiguration(), NCM_CONFIG_CloseConfiguration()
 * @see NCM_CONFIG_OpenConfiguration()
 *
 * @code
 *     [...]
 *     switch (NCM_CONFIG_AbortConfiguration(my_Handle))
 *     {
 *         case NCM_STATUS_OK:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * No config beeing applied * /
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_CONFIG_AbortConfiguration() fails: Can't abort the current configuration.\n");
 *             return;
 *         }
 *     }
 *     [...]
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CONFIG_AbortConfiguration(
        NCM_SESSION_Handle_t  sessionHandle);


/*!
 * @brief Close the configuration.
 *
 * @note If no apply has been done (using NCM_CONFIG_ApplyConfiguration()), the modifications will be lost.
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 *
 * @retval #NCM_STATUS_OK                    The configuration has been closed with success.
 * @retval #NCM_STATUS_FAILURE               The closing of the configuration failed.
 * @retval #NCM_STATUS_NO_CONFIG             No configuration is opened.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The handle @p session_handle is invalid.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration is applying.
 *                                              Consequently, the configuration can not be closed
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  The configuration to close shall not be applying.
 *
 * @see NCM_CONFIG_GetConfiguration()
 * @see NCM_CONFIG_OpenConfiguration(), NCM_CONFIG_ApplyConfiguration()
 *
 * @code
 *     [...]
 *     switch (NCM_CONFIG_CloseConfiguration(&my_Handle))
 *     {
 *         case NCM_STATUS_OK:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * Open the configuration * /
 *             my_OpenConfiguration(&my_Handle, NCM_CONFIG_NEW);
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_CONFIG_CloseConfiguration() fails: Can't close the configuration.\n");
 *             return;
 *         }
 *     }
 *     [...]
 * @endcode
 *
 */
SYSTEM_STATUS NCM_CONFIG_CloseConfiguration(NCM_SESSION_Handle_t  sessionHandle);


/*!
 * @addtogroup  NCM_ROUTES
 * @{
 */
/*!
 * @brief Get all network addresses of a given interface.
 *
 * @param[in]  sessionHandle       Session Handle.
 * @param[out] rtRoutes            Array of @e NCM_Route_t structures in which a route is stored.
 * @param[in]  rtNumRoutes         Number of elements allocated in the array @p rtRoutes.
 * @param[out] rtNumRoutesReturned Pointer to the number of members in the @p rtRoutes array that have been filled in,
 *                                  or the number of members that exist if this is greater than @p rtNumRoutes.
 * @param[in]  rtFilter            Optional parsing filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @par Description:
 *  The implementation shall complete the @p rtRoutes array as far as space
 *  allows, and set the @p rtNumRoutesReturned field to the number of entries
 *  completed.\n
 *  If the network route list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p rtRoutes array
 *  and shall set the @p rtNumRoutes to the number of entries
 *  available from the implementation (this number being greater than
 *  @p rtRoutesReturned). The client may call this function again having allocated
 *  a larger array for @p rtRoutes.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRoutes array has successfully been filled.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p rtRoutes array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                              This will typically be due to the array being too small
 *                                              to fit all the information into.
 *
 * @see NCM_ROUTES_AddRoute(), NCM_ROUTES_DelRoute()
 *
 * @code
 *  void function (const NCM_SESSION_Handle_t *my_Handle)
 *  {
 *      NCM_Route_t         * my_routes = NULL;
 *      uint32_t              l_nb_route_allocated = 0U, l_nb_route = 0U;
 *      SYSTEM_STATUS         l_ret = NCM_STATUS_OK;
 *
 *      [...]
 *
 *      while ((l_ret = NCM_ROUTES_GetEntries(my_Handle, my_routes, l_nb_route_allocated, &l_nb_route, NCM_FILTER_IPV4_ENTRIES)) == NCM_STATUS_OVERFLOW)
 *      {
 *          my_routes = (NCM_Route_t *)realloc(my_routes, l_nb_route*sizeof(NCM_Route_t));
 *          if (my_routes == NULL)
 *          {
 *              l_ret = NCM_STATUS_FAILURE;
 *              break;
 *          }
 *          memset(my_routes, 0, l_nb_route*sizeof(NCM_Route_t));
 *          l_nb_route_allocated = l_nb_route;
 *      }
 *      if (l_ret == NCM_STATUS_OK)
 *      {
 *          / * NCM_ROUTES_GetEntries() returns NCM_STATUS_OK * /
 *          [...]
 *      }
 *      else
 *      {
 *          / * NCM_ROUTES_GetEntries() returns NCM_STATUS_FAILURE * /
 *          [...]
 *      }
 *
 *      [...]
 *
 *  }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_ROUTES_GetEntries(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_Route_t           * rtRoutes,
        uint32_t                rtNumRoutes,
        uint32_t              * rtNumRoutesReturned,
        uint32_t                rtFilter);

/*!
 * @brief Add a route to the routing table.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] rtRoute           Pointer to the route to add.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRoute route has been adding with success.
 * @retval #NCM_STATUS_FAILURE               The adding of the @p rtRoute route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_EXIST                 The @p rtRoute route already exists.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The DHCP client or PPPD already manages the default route (default gateway).
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the route is adding is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_GetEntries(), NCM_ROUTES_DelRoute()
 *
 * @code
 * void function (const NCM_SESSION_Handle_t *my_Handle)
 * {
 *     NCM_Route_t my_route;
 *
 *     memset(&my_route, 0, sizeof(my_route));
 *     my_route.flags = (NCM_IF_Flags_t)(NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_GATEWAY|NCM_ROUTE_FLAG_INTERFACE);
 *     my_route.destination.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.destination);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.10",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     my_route.netmask.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.netmask);
 *         (void)inet_pton((int)AF_INET,
 *                 "255.255.255.0",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     my_route.gateway.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.gateway);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.254",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     (void)strcpy((char *)&(my_route.interface[0]),s_eth_name);
 *
 *     switch (NCM_ROUTES_AddRoute(&my_Handle, &my_route))
 *     {
 *         case NCM_STATUS_OK:
 *         case NCM_STATUS_EXIST:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * Open the configuration * /
 *             my_OpenConfiguration(&my_Handle, NCM_CONFIG_NEW);
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_ROUTES_AddRoute() fails: Can't add the route.\n");
 *             return;
 *         }
 *     }
 *     [...]
 * }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_ROUTES_AddRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_Route_t     * rtRoute);

/*!
 * @brief Delete a route to the routing table.
 *
 * @param[in] sessionHandle     Session Handle.
 * @param[in] rtRoute           Pointer to the route to delete.
 *
 * @retval #NCM_STATUS_OK                    The @p rtRoute route has been deleting with success.
 * @retval #NCM_STATUS_FAILURE               The deleting of the @p rtRoute route has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_EXIST              The @p rtRoute route doens't exist.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the route is deleting is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_ROUTES_AddRoute(), NCM_ROUTES_GetEntries()
 *
 * @code
 * void function (const NCM_SESSION_Handle_t *my_Handle)
 * {
 *     NCM_Route_t my_route;
 *
 *     memset(&my_route, 0, sizeof(my_route));
 *     my_route.flags = (NCM_IF_Flags_t)(NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_GATEWAY|NCM_ROUTE_FLAG_INTERFACE);
 *     my_route.destination.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.destination);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.10",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     my_route.netmask.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.netmask);
 *         (void)inet_pton((int)AF_INET,
 *                 "255.255.255.0",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     my_route.gateway.ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_route.gateway);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.254",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *     (void)strcpy((char *)&(my_route.interface[0]),s_eth_name);
 *

 *     switch (NCM_ROUTES_DelRoute(&my_Handle, &my_route))
 *     {
 *         case NCM_STATUS_OK:
 *         case NCM_STATUS_EXIST:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * Open the configuration * /
 *             my_OpenConfiguration(&my_Handle, NCM_CONFIG_NEW);
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_ROUTES_DelRoute() fails: Can't delete the route.\n");
 *             return;
 *         }
 *     }
 *     [...]
 * }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_ROUTES_DelRoute(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_Route_t     * rtRoute);

/*! @} */ /* NCM_ROUTES */


/*!
 * @addtogroup  NCM_DNS
 * @{
 */

#if 0
/*!
 * @brief Get the host and domain names.
 *
 * @param[in]  sessionHandle Session handle.
 * @param[out] dnsName       Pointer to the domain name to get.
 *
 * @retval #NCM_STATUS_OK                    The @p dnsName domain name has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrive of the @p dnsName domain name has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_DNS_SetDomainName()
 *
 */
SYSTEM_STATUS NCM_DNS_GetDomainName(
        NCM_SESSION_Handle_t   dnsHandle,
        NCM_DnsHostName_t    * dnsName);

/*!
 * @brief Change the host and domain names.
 *
 * @param[in] sessionHandle Session handle.
 * @param[in] dnsName       Pointer to the domain name to set.
 *
 * @retval #NCM_STATUS_OK                    The @p dnsName domain name has been set with success.
 * @retval #NCM_STATUS_FAILURE               The set of the @p dnsName domain name has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The DHCP client already manages the DNS server addresses.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_DNS_GetDomainName()
 *
 */
SYSTEM_STATUS NCM_DNS_SetDomainName(
        NCM_SESSION_Handle_t   dnsHandle,
        NCM_DnsHostName_t    * dnsName);
#endif

/*!
 * @brief Get the DNS server list.
 *
 * @param[in]  sessionHandle           Session handle.
 * @param[out] dnsAddresses            Pointer to the array containing the server addresses retrieved.
 * @param[in]  dnsNumAddresses         Number of entries in the @p dnsAddresses array provided by the client. This shall be at most 3.
 * @param[out] dnsNumAddressesReturned Pointer to the number of entries in the @p dnsAddresses array that have been filled in,
 *                                      or the actual number of entries that exist if this is greater than @p dnsNumAddresses.
 *
 * @par Description:
 *  The implementation shall complete the @p dnsAddresses array as far as space
 *  allows, and set the @p dnsNumAddressesReturned field to the number of entries
 *  completed.\n
 *  If the DNS server list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p dnsAddresses array
 *  and shall set the @p dnsNumAddressesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p dnsNumAddresses). The client may call this function again having allocated
 *  a larger array for @p dnsAddresses.
 *
 *
 * @retval #NCM_STATUS_OK                    The @p dnsAddresses list of DNS server addresses has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p dnsAddresses list of DNS server addresses has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @see NCM_DNS_GetServers()
 *
 * @code
 * void function (const NCM_SESSION_Handle_t *my_Handle)
 * {
 *      struct sockaddr_storage * my_dns = NULL;
 *      uint32_t                  l_nb_dns_allocated = 0U, l_nb_dns = 0U;
 *      SYSTEM_STATUS             l_ret = NCM_STATUS_OK;
 *
 *      [...]
 *
 *      while ((l_ret = NCM_DNS_GetServers(my_Handle, my_dns, l_nb_dns_allocated, &l_nb_dns)) == NCM_STATUS_OVERFLOW)
 *      {
 *          my_dns = (struct sockaddr_storage *)realloc(my_dns, l_nb_dns*sizeof(struct sockaddr_storage));
 *          if (my_dns == NULL)
 *          {
 *              l_ret = NCM_STATUS_FAILURE;
 *              break;
 *          }
 *          memset(my_dns, 0, l_nb_dns*sizeof(struct sockaddr_storage));
 *          l_nb_dns_allocated = l_nb_dns;
 *      }
 *      if (l_ret == NCM_STATUS_OK)
 *      {
 *          / * NCM_DNS_GetServers() returns NCM_STATUS_OK * /
 *          [...]
 *      }
 *      else
 *      {
 *          / * NCM_DNS_GetServers() returns NCM_STATUS_FAILURE * /
 *          [...]
 *      }
 *
 *      [...]
 *
 * }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DNS_GetServers(
        NCM_SESSION_Handle_t       sessionHandle,
        struct sockaddr_storage  * dnsAddresses,
        uint8_t                    dnsNumAddresses,
        uint8_t                  * dnsNumAddressesReturned);

/*!
 * @brief Set the new DNS server list.
 *
 * @param[in] sessionHandle   Handle on the configuration to apply.
 * @param[in] dnsAddresses    Pointer to an array of dns server addresses.
 * @param[in] dnsNumAddresses Number of addresses in the @p dnsAddresses array. This shall be no more than 3.
 *
 * @retval #NCM_STATUS_OK                    The @p dnsAddresses list of DNS server addresses has been set with success.
 * @retval #NCM_STATUS_FAILURE               The set of the @p dnsAddresses list of DNS server addresses has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The DHCP client or PPPD already manages the DNS server addresses.
 * @retval #NCM_STATUS_CONFIG_BUSY           The configuration in which the dns servers are setting is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_DNS_GetServers(), NCM_IF_DHCP_NegotiateLease(), NCM_PPP_Open()
 *
 * @code
 * void function (const NCM_SESSION_Handle_t *my_Handle)
 * {
 *     [...]
 *     struct sockaddr_storage my_dns[2];
 *
 *     memset(&my_dns, 0, sizeof(my_dns));
 *
 *     my_dns[0].ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_dns[0]);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.253",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *
 *     my_dns[1].ss_family = (sa_family_t)AF_INET;
 *     {
 *         struct sockaddr_in *ll_sin =
 *             (struct sockaddr_in *)(void*)&(my_dns[1]);
 *         (void)inet_pton((int)AF_INET,
 *                 "192.186.0.252",
 *                 (void *)&(ll_sin->sin_addr));
 *     }
 *
 *     switch (NCM_DNS_SetServers(&my_Handle, &my_dns, 2U))
 *     {
 *         case NCM_STATUS_OK:
 *         case NCM_STATUS_EXIST:
 *         {
 *             break;
 *         }
 *         case NCM_STATUS_NO_CONFIG:
 *         {
 *             / * Open the configuration * /
 *             my_OpenConfiguration(&my_Handle, NCM_CONFIG_NEW);
 *             break;
 *         }
 *         case NCM_STATUS_CONFIG_BUSY:
 *         {
 *             NCM_SESSION_Event_t my_Event;
 *
 *             memset(&my_Event, 0, sizeof(my_Event));
 *             my_Event.event = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED;
 *             NCM_SESSION_MonitorEvents(&my_Handle, &my_Event, 1U);
 *             break;
 *         }
 *         default:
 *         case NCM_STATUS_FAILURE:
 *         {
 *             printf("NCM_DNS_SetServers() fails: Can't set the DNS servers.\n");
 *             return;
 *         }
 *     }
 *     [...]
 * }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DNS_SetServers(
        NCM_SESSION_Handle_t             sessionHandle,
        const struct sockaddr_storage  * dnsAddresses,
        uint8_t                          dnsNumAddresses);




/*!
 * @brief Get the DNS server list currently used.
 *
 * @param[in]  sessionHandle           Session handle.
 * @param[out] dnsAddresses            Pointer to the array containing the server addresses retrieved.
 * @param[in]  dnsNumAddresses         Number of entries in the @p dnsAddresses array provided by the client. This shall be at most 3.
 * @param[out] dnsNumAddressesReturned Pointer to the number of entries in the @p dnsAddresses array that have been filled in,
 *                                      or the actual number of entries that exist if this is greater than @p dnsNumAddresses.
 * @param[in]    filter                Optional parsing filter. This is a bitfield where zero or more of the
 *@ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @par Description:
 *  The implementation shall complete the @p dnsAddresses array as far as space
 *  allows, and set the @p dnsNumAddressesReturned field to the number of entries
 *  completed.\n
 *  If the DNS server list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p dnsAddresses array
 *  and shall set the @p dnsNumAddressesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p dnsNumAddresses). The client may call this function again having allocated
 *  a larger array for @p dnsAddresses.
 *
 *
 * @retval #NCM_STATUS_OK                    The @p dnsAddresses list of DNS server addresses has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p dnsAddresses list of DNS server addresses has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @see NCM_DNS_GetServers()
 *
 * @code
 * void function (const NCM_SESSION_Handle_t *my_Handle)
 * {
 *      struct sockaddr_storage * my_dns = NULL;
 *      uint32_t                  l_nb_dns_allocated = 0U, l_nb_dns = 0U;
 *      SYSTEM_STATUS             l_ret = NCM_STATUS_OK;
 *
 *      [...]
 *
 *      while ((l_ret = NCM_DNS_GetCurrentServers(my_Handle, my_dns, l_nb_dns_allocated, &l_nb_dns, NCM_FILTER_ALL_ENTRIES)) == NCM_STATUS_OVERFLOW)
 *      {
 *          my_dns = (struct sockaddr_storage *)realloc(my_dns, l_nb_dns*sizeof(struct sockaddr_storage));
 *          if (my_dns == NULL)
 *          {
 *              l_ret = NCM_STATUS_FAILURE;
 *              break;
 *          }
 *          memset(my_dns, 0, l_nb_dns*sizeof(struct sockaddr_storage));
 *          l_nb_dns_allocated = l_nb_dns;
 *      }
 *      if (l_ret == NCM_STATUS_OK)
 *      {
 *          / * NCM_DNS_GetServers() returns NCM_STATUS_OK * /
 *          [...]
 *      }
 *      else
 *      {
 *          / * NCM_DNS_GetServers() returns NCM_STATUS_FAILURE * /
 *          [...]
 *      }
 *
 *      [...]
 *
 * }
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DNS_GetCurrentServers(
        NCM_SESSION_Handle_t            sessionHandle,
        struct sockaddr_storage       * dnsAddresses,
        uint8_t                         dnsNumAddresses,
        uint8_t                       * dnsNumAddressesReturned,
        uint32_t                        filter);


/*! @} */ /* NCM_DNS */

/*! @} */ /* NCM_CONFIG */

#ifdef __cplusplus
}
#endif
#endif /* NCM_SESSION_H*/

