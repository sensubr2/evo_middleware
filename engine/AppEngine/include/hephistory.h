/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Head-End Purchase History module                    *
*  File Name           :  hephistory.h                                        *
*  Author              :  Rakesh Pujari                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with HEP History                  *
*                      :                                                      *
******************************************************************************/

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY

#ifndef _HEPHISTORY_H
#define _HEPHISTORY_H

#ifndef _in_
#define  _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*******************************************************************************
 * Function:        ENGAPIHepHistoryRequestPurchaseHistory
 *
 * Description:     Request to collect purchase history from server.
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      filter  _IN_: filter to retrieving the history
 *                  handle  _OUT_: the history handle
 *******************************************************************************/
STATUS ENGAPIHepHistoryRequestPurchaseHistory(
    _in_ HEP_HISTORY_INFO_FILTER *hep_history_info_filter, _out_ ULONG *handle);

/*******************************************************************************
 * Function:        ENGAPIHepHistoryRegisterPurchaseHistoryCallback
 *
 * Description:     Notification handler for Purchase history event
 *
 * Returns: void
 *
 * Parameters:      PurchaseHistoryEventHandler _IN_: Function pointer to handler.
 *******************************************************************************/
void ENGAPIHepHistoryRegisterPurchaseHistoryCallback(_in_ PurchaseHistoryEventHandler event);

/*******************************************************************************
 * Function:        ENGAPIHepHistoryGetHepHistoryInfoList
 *
 * Description:     Get the history info list.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      handle  _IN_: the history handle
 *                  num_of_elements _IN_: number of element need to be filled
 *                  history_list   _OUT_: the history list
 *******************************************************************************/
STATUS ENGAPIHepHistoryGetHepHistoryInfoList(_in_ ULONG handle,
    _in_ ULONG num_of_elements, _out_ HEP_HISTORY_INFO *history_list);

/*******************************************************************************
 * Function:        ENGAPIHepHistoryDestroyHistoryResponse
 *
 * Description:     Free the memory of History list
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      handle    _IN_: the history handle
 *******************************************************************************/
STATUS ENGAPIHepHistoryDestroyHistoryResponse(_in_ ULONG handle);

/*******************************************************************************
 * Function:        HEPHISTORY_HandlePurchaseHistory
 *
 * Description:     Handle the purchase history payload received from lower layer.
 *
 * Returns:
 *   OK             on successful completion
 *   ERROR          otherwise.
 *
 * Parameters:      payload _IN_: the purchase history payload received from lower layer
 *******************************************************************************/
STATUS HEPHISTORY_HandlePurchaseHistory(_in_ PL_CA_GET_PURCHASE_HISTORY_COMPLETED *payload);

#endif  /* _HEPHISTORY_H */
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

