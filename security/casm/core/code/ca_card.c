/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CASM
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  ca_card.c
*  Author              :  Madhusudhan Nagaraju
*  Originated          :  22 April 2010
*
*  Description         :  Functions to set or get information from smart-card through verifier
*
*
******************************************************************************/

/* General includes */
#include "type.h"

/* API includes */
#include "apicagen.h"

/* Intramodule includes */
#include "_n3t008.h"
#include "ca_core.h"

/* Intermodule includes */
#include "n3t009.h"

/*******************************************************************************
 *
 *  Function Name : CA_IssueSmartCardCommand
 *  Description   : This function acts as a wrapper to verifier API CaApi_IssueSmartCardCommand()
 *                  which issue a command to the smart card.
 *
 *  Parameters    : [in]TAG data_to_card :- pointer to the data to be sent to card
 *                       [in]LONG data_to_card_length : -Length (in bytes) of data to be transferred to the card.
 *                       [in/out]TAG data_from_card :-   pointer to the data to be received from card
 *                       [in/out]data_from_card_length :- size of buffer allocated to receive data from the card.
 *                                                                     when card returns data this will be actual length of data received
 *                       [in]data_direction :- This parameter indicates the direction of the data transfer
 *                                                    0: Read data from card.
 *                                                    1: Send data to card.
 *                       [in]timeout - Timeout value for smart card command in milliseconds.
 *  Returns       : OK - success
 *                     CARD_ERROR - failure
 *
 ******************************************************************************/

USHORT CA_IssueSmartCardCommand(TAG data_to_card, LONG data_to_card_length, TAG data_from_card, LONG *data_from_card_length, UBYTE data_direction, LONG timeout)
{

    return(CaApi_IssueSmartCardCommand(data_to_card, data_to_card_length, data_from_card,(int*)data_from_card_length, data_direction, timeout));

}




