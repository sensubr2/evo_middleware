/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Network Search Module                               *
*  File Name           :  CableScan.h										  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Cable Network Search         *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_CABLESCAN
#ifndef _CABLE_SCAN_H_
#define _CABLE_SCAN_H_

/*********************************************************************/
/* Function				: CABLESCAN_SearchInit						 */
/*                                                                   */
/* Description          : Function to create & initialize the TS list*/
/*  					  for scanning.								 */
/*                                                                   */
/* Returns				: ERROR - If the parameter is valid, OK		 */
/*                        otherwise.                                 */
/* Parameters           : _in_ CABLE_NETWORK_INFO *network_info	     */
/*                        _out_ NETWORK_SEARCH_PARAM *search_param   */
/*                        _in_ BOOLEAN flush						 */
/*********************************************************************/
STATUS
    CABLESCAN_SearchInit (_in_ CABLE_NETWORK_INFO *network_info, _out_ NETWORK_SEARCH_PARAM *search_param, _in_ BOOLEAN flush);

/*********************************************************************/
/* Function				: CABLESCAN_ProcessHomeTS					 */
/*                                                                   */
/* Description          : Function to enquire the Home TS and put	 */
/*  					  them to NVRAM and if there is a mismatch in*/
/*                        Home TS from previous stored, then re-tune */
/*						  to the new Home TS will be performed.		 */
/*						  This function should be called only after  */
/*						  BAT received. BAT notification will not be */
/*						  sent to EPG is the Home TS mismatch present*/
/* Returns				: ERROR - If retrieval of Home TS reference  */
/*						  from NVRAM fails. OK otherwise			 */
/* Parameters           : void										 */
/*********************************************************************/
STATUS
    CABLESCAN_ProcessHomeTS(void);

/*********************************************************************/
/* Function				: CABLESCAN_DoPostProcess					 */
/*                                                                   */
/* Description          : This function will be called after scan	 */
/*  					  stopped. This function enquires			 */
/*						  the Home TS and put them to NVRAM and if	 */
/*						  the Home TS not found then, re-enable the	 */
/*						  BAT services for storing only those		 */
/*						  services whose tuning parameters are		 */
/*						  available.								 */
/* Returns				: ERROR - If retrieval of Home TS reference  */
/*						  from NVRAM fails. OK otherwise			 */
/* Parameters           : void										 */
/*********************************************************************/
void
    CABLESCAN_DoPostProcess(void);

/*********************************************************************/
/* Function             : CABLESCAN_SetHomeTS                        */
/*                                                                   */
/* Description          : This API is used to set HomeTS Ref with    */
/*                        cable scan module, this HomeTS will be made*/
/*                        as default HomeTS of HomeTS list.          */
/* Returns              : void                                       */
/* Parameters           : SERVICE_REF                                */
/*********************************************************************/
void CABLESCAN_SetHomeTS(_in_ SERVICE_REF *srv_ref);

/*********************************************************************/
/* Function             : CABLESCAN_SetHomeTSNITAcquired             */
/*                                                                   */
/* Description          : This API is used to set/unset NIT acquired */
/*                        flag of this module. NIT post processing   */
/*                        will be performed only if this flag is set.*/
/* Returns              : void                                       */
/* Parameters           : BOOLEAN                                    */
/*********************************************************************/
void CABLESCAN_SetHomeTSNITAcquired(_in_ BOOLEAN acquired);

/*********************************************************************/
/* Function             : CABLESCAN_UpdateTSServiceRef               */
/*                                                                   */
/* Description          : This API is used to update                 */
/*                         TS serivce ref.                           */
/* Returns              : void                                       */
/* Parameters           : PL_SEARCH_MODE_TS_FOUND_EX *               */
/*********************************************************************/
void CABLESCAN_UpdateTSServiceRef(_in_ PL_SEARCH_MODE_TS_FOUND_EX *payload);

/*********************************************************************/
/* Function             : CABLESCAN_IsHomeNetworkFound               */
/*                                                                   */
/* Description          : Function to retrieve whether the Home TS    */
/*		                   has been found after scanning                   */
/* Returns              : BOOLEAN TRUE if home network found ,     */
/*                            Otherwise False value */
/* Parameters           : void               */
/*********************************************************************/
BOOLEAN CABLESCAN_IsHomeNetworkFound(void);

/*********************************************************************/
/* Function             : ENGAPICableScanGetHomeTSServiceRef         */
/*                                                                   */
/* Description          : Function to retrieve currently tuned Home  */
/*                        TS service ref                             */
/*                                                                   */
/* Returns              : ERROR - If the home ts srv ref is not,     */
/*                                availabe else OK                   */
/* Parameters           : _out_ locator                              */
/*********************************************************************/
STATUS ENGAPICableScanGetHomeTSServiceRef(_out_ LOCATOR *serv_loc);

#endif /* _CABLE_SCAN_H_ */
#endif /* FEATURE_CABLESCAN */

