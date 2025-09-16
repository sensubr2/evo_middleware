/*****************************************************************************\
  Copyright (C) 2004 : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Provides asynchrnous work with SML. Allows the client to send
            more than one SML packet in one request.
 
  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef SML_SEND_SERVER_H
#define SML_SEND_SERVER_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "ms_types.h"
#include "sml_api.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* wrapper of all the params needed to send one content packet */
typedef struct _CONTENT_PACKET
{
    /* Fields of XNSP header that SML sends to the XNSP stack. */
    SML_CONTENT_HEADER    *p_content_header; 
    /* Length of Content data. */
    int                 content_length;
    /* Content data. */
    char                *p_content;
    /* Length of additional content data if such exists. */
    int                 content_length_aux;
    /* Additional content data. */
    char                *p_content_aux;
} CONTENT_PACKET;


/* notification that this server can make */
typedef enum _SML_SEND_SERVER_NFY_TYPE
{
    E_SML_SEND_SERVER_NFY_TYPE_INVALID,
    E_SML_SEND_SERVER_NFY_TYPE_CONTENT_SENT,
    E_SML_SEND_SERVER_NFY_TYPE_SEND_PMT_COMPLETE,
    E_SML_SEND_SERVER_NFY_TYPE_LAST
} SML_SEND_SERVER_NFY_TYPE;

typedef struct _SML_SEND_SERVER_CONTENT_SENT_DATA
{
    unsigned int bytes_sent;
}
SML_SEND_SERVER_CONTENT_SENT_DATA;

typedef struct _SML_SEND_SERVER_NFY_INFO
{
    SML_SEND_SERVER_NFY_TYPE 	 type;
    void 			*p_user_data;
    MS_STATUS    		 ms_status;
    union
    {
        SML_SEND_SERVER_CONTENT_SENT_DATA  send_content_complete_data;
    }data;
}
SML_SEND_SERVER_NFY_INFO;


/* singnature of the notification function of this server */
typedef void (*SML_SEND_SERVER_NFY_FUNC)(SML_SEND_SERVER_NFY_INFO *p_info);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC MS_STATUS SML_SEND_SERVER_Init(void);
/*!<
  \Description: Initialize the SML Send Server.
  \Temporal Properties : synchronous, Immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_SendContentPackets(
    _in_  XCONNECTION              xconnection,
    _in_  unsigned int    	   num_packets,
    _in_  CONTENT_PACKET  	   *p_packets,
    _in_  SML_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data);
/*!<
  \Description: Send the given content packets through SML using the given
    xconnection and calls the notification function when done.
  \Parameters:
    \- xconnection - the xconnection which will be given to the SML when 
       each packet is sent.
    \- num_packets - the number of content packets that the server is given.
    \- p_packets - pointer to the content packets to send.
    \- p_func - pointer to the callback function that will be called
                when all the packets are sent or when an error occurs.
    \- p_user_data : a pointer to a user data which will be returned with the
      notification function.
  \Temporal Properties : asynchrnous, immediate
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_SendPmtPacket(
    _in_   XCONNECTION      	   xconnection,
    _in_   SML_PMT_HEADER     	   *p_pmt_header,
    _in_   int              	   pmt_length,
    _in_   char             	   *p_pmt,
    _in_  SML_SEND_SERVER_NFY_FUNC p_nfy_func,
    _in_  void                     *p_user_data);
/*!<
  \Description: Send the given PMT through SML using the given xconnection and
    calls the notification function when send is complete.
    \- xconnection - the xconnection which will be given to the SML when 
       the packet is sent.
    \- p_pmt_header : Fields of XNSP header that SML sends to the XNSP stack.
    \- pmt_length : Length of PMT data.
    \- p_pmt : PMT data.
    \- p_func - pointer to the callback function that will be called
                when the packet is sent or an error occurs.
    \- p_user_data : a pointer to a user data which will be returned with the
       notification function. 
  \Temporal Properties : asynchronous, immediate.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void SML_SEND_SERVER_Term(void);
/*!<
  \Description: Terminates the SML Send server and deallocates all resources.
  \Temporal Properties : synchronous, long
  \Returns:
\*===========================================================================*/



#endif /* SML_SEND_SERVER_H */
