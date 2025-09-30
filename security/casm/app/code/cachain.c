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
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaChain.c
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Chaining functionality for NDS Jupiter N3T009 based CA
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.3  $$Author:   HOWROYDN  $$Date:   May 08 2002 16:24:42  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "caerr.h"
#include "caoshndl.h"
#include "cachain.h"
#include "cautil.h"
#include "n3t009.h"

static void ExtractChainingStatusParams(UBYTE *payload_ptr, unsigned int bytes_processed);

/*******************************************************************************
 *
 *  Function Name : CaChainCard
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
GCA_STATUS CaChainCard(void)
{
  GCA_STATUS status;
  
  if((status = CaApi_CardChaining()) != GCA_OK)
  {
    CaAssert(CA_CHAIN_JUPITER_ERROR);
    status = ConvertStatusJupiterToCore(status);
  }
  
  return (status);
}


/*******************************************************************************
 *
 *  Function Name : CaChainCard
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
void CaChainHandleChangeInStatus(ULONG payload_length, UBYTE *payload_ptr)
{
  unsigned int bytes_processed = 0;
  UBYTE desc_tag;
  UBYTE desc_len;
    
  do
  {
    /*Extract the descriptor header (this increments bytes_processed)*/
    ExtractDescHeader(payload_ptr, &bytes_processed, &desc_tag, &desc_len);
    
    if(desc_tag == CHAINING_STATUS_DESCRIPTOR_TAG)
    {
      /*Extract Chaining status and send to APP*/
      ExtractChainingStatusParams(payload_ptr, bytes_processed); 
    }

    /*Point to start of next desc*/
    bytes_processed += desc_len;
  }
  while(bytes_processed < payload_length);
}


/*******************************************************************************
 *
 *  Function Name : ExtractChainingStatusParams
 *  Description   : 
 *
 *  Parameters    : 
 *  Changes       : 
 *  Returns       :
 *    
 ******************************************************************************/
static void ExtractChainingStatusParams(UBYTE *payload_ptr, unsigned int bytes_processed)
{
  PL_CA_CHAINING_STATUS app_payload;

  /*Skip the chaining type (1 byte)*/
  bytes_processed++;

  /*Extract the chaining stage (1 byte)*/
  app_payload.chaining_stage = payload_ptr[bytes_processed]; /*No conversion required*/
  bytes_processed++;

  /*Convert all chaining errors to CA_CHAIN_STAGE_FAILED*/
  if(app_payload.chaining_stage > CA_CHAIN_STAGE_FAILED)
  {
    app_payload.chaining_stage = CA_CHAIN_STAGE_FAILED;
  }
  
  /*Send to APP*/
  CaOsEventSendToApp(EV_CA_CHAIN_STATUS, &app_payload, sizeof(PL_CA_CHAINING_STATUS));

#ifdef CA_DEBUG
  CaInfo("GCA: Info: EV_CA_CHAIN_STATUS stage = 0x%X", app_payload.chaining_stage);  
#endif
}






