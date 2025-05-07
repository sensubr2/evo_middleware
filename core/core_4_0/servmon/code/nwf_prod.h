/**********************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              :  Network File Playback
*  Task/Module Name          :  Service Monitor
*  File Name                 :  nwf_prod.h
*  Author                    :  Rohit Ballurgi
*  Originated                :  20/04/2011
*
*  Description               :  Contains function prototypes, datatypes used for network file playback
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:
*
******************************************************************************/
#ifndef _NWF_PROD_H_
#define _NWF_PROD_H_

/* Function Prototypes */

/****************************************************************
 *
 *  Function Name  : XCIpFrontendTuneNewStream
 *  Description        : Tune the Network File FE given as parameter and select the
 *                               service stored in XC_NWFILE_PRODUCER.
 *
 *  Parameters      : XC_PRODUCER * : pointer to XC_PRODUCER
 *                              UBYTE: xconn index
 *  Changes           : Update structures because of tuning and service selection.
 *  Returns            : None
 *
 *****************************************************************/
void XCNwFileProducerTuneNewStream(XC_PRODUCER *pprod, UBYTE xconn_index);

/*******************************************************************************
 *
 *  Function Name : XCInitializeNWFileClassMethods
 *  Description   : Initialises Function pointers for NW File producer
 *
 *  Parameters    :
 *        PRODUCER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeNWFileClassMethods(PRODUCER_CLASS *prod_class);

/*******************************************************************************
*  Function Name : XCIpFrontendInitConstruct
*  Description       : Initialises pointers to IpFrontend_PRODUCER structure member
*                              functions and intialise front-end producer state machine.
*
*  Parameters      : [IN] XC_PRODUCER *fp * : Pointer to the producer structure to be initialised
*                              [IN] DEVICE_NO: Device number
*  Changes           : None
*  Returns            : None
*******************************************************************************/
void XCNwFileProducerInitConstruct(XC_PRODUCER *fp, DEVICE_NO dev_no);


/* GET - IP  CQ1134276 */
/*******************************************************************************
*  Function Name :  NWPbStartPlay
*  Description   :  Function called for IPTV  on
*                   connecting back the Ethernet cable, after adding multicast IPs
*  Parameters    :  CORE_CONNECTION * : pointer to core connection structure
*  Changes       :  None
*  Returns       :  None
*******************************************************************************/

void NWPbStartPlay(CORE_CONNECTION *pcc);


/*******************************************************************************
*  Function Name :  NWPbStopPlay
*  Description   :  Function called for IPTV on
*                   connecting back the Ethernet cable, before removing/adding multicast entries
*  Parameters    :  CORE_CONNECTION * : pointer to core connection structure
*  Changes       :  None
*  Returns       :  None
*******************************************************************************/
void NWPbStopPlay(CORE_CONNECTION *pcc);

/* ULive01718646 */
/*******************************************************************************
*  Function Name :  NwFileProducerStopRun
*  Description   :  Function to stop network file producer
*  Parameters    :  XC_PRODUCER *pprod : Pointer to the producer
*  Changes       :  None
*  Returns       :  None
*******************************************************************************/
STATUS NwFileProducerStopRun (XC_PRODUCER *pprod);

STATUS ActionSetPMTData(void *payload);

#ifdef ENABLE_NWFILE_PLAYBACK
STATUS SetNonTsVodPlayPosition(CORE_CONNECTION *pcc);
#endif /* ENABLE_NWFILE_PLAYBACK */

STATUS ActionSetPRData(void *payload);

#endif /* !_NWF_PROD_H_ */

