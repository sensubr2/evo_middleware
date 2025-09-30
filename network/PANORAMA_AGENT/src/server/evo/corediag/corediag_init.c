/*
Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "stdio.h"
#include "malloc.h"

#include "corediag_params_api.h"
#include "corediag_client.h"
#include "corediag_internal.h"
#include "corediag_debug.h"

static uint32_t f_corediag_num_initialised = 0;


 /*****************************************************************************
 *
 *  Function Name : IsCoreDiagInitialised
 *  Description   : Checks if the CoreDiag module has been intialised.  
 *  Parameters    : None
 *  Returns       : true - if the module has been initialised.
                    false - if the module has not been initialised.
 *
 *****************************************************************************/
bool IsCoreDiagInitialised( void )
{
    bool ret = false;
    if (f_corediag_num_initialised > 0)
    {
        ret = true;
    }
    return ret;
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_Init
 *  Description   : Initialsed the CoreDiag module. This is called during the 
                    initialisation of the system. It sets the static flag to true.
 *  Parameters    : None
 *  Returns       : COREDIAG_API_STATUS_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_Init(void)
{
    COREDIAG_MESSAGE_LOG ("COREDIAG_API_Init");
    
    if ( f_corediag_num_initialised == 0 )
    {
        COREDIAG_LIST_Init();
    }
    
    f_corediag_num_initialised++;
    
    return ( COREDIAG_API_STATUS_OK ); 
}

 /*****************************************************************************
 *
 *  Function Name : COREDIAG_API_Term
 *  Description   : Terminates the CoreDiag module. 
 *  Parameters    : None
 *  Returns       : COREDIAG_API_STATUS_OK
 *
 *****************************************************************************/
COREDIAG_API_STATUS COREDIAG_API_Term(void)
{
    COREDIAG_MESSAGE_LOG ("COREDIAG_API_Term");
    if ( f_corediag_num_initialised > 0 )
    {
        f_corediag_num_initialised--;
    }
    if ( f_corediag_num_initialised == 0 )
    {
        COREDIAG_LIST_Term();
    }
    
    return ( COREDIAG_API_STATUS_OK ); 
}

