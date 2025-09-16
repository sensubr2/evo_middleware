/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: NStub.c $    $Revision: 8 $
  VSS last change:    $Author: Dkharito $    $Date: 1/12/04 7:45p $    $Modtime: 1/12/04 11:05a $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include  files */
#include <stdio.h>
#include <stdarg.h>
#ifdef OCODEBRIDGE_WIN_ENV
#include "my_opentv.h"
#else
#include "opentvx.h"
#endif /*OCODEBRIDGE_WIN_ENV*/


/* project include files */
#include "xotvch.h"
#include "ndeclare.h"
#include "bridge_common.h"
#include "xtv1_037.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PVR_DISABLED_ERROR X_ERROR

XDEBUG_DEFINE_FILE("NSTUB", BRDG)


/* native code function prototype */
typedef XOTVCH_STATUS (*pfunc)(void* array);

static secure_attb register_client_attributes;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Numbers-tags for native code functions */
#undef DEF_N_FUNC
#define DEF_N_FUNC(name) name##_tag,
enum NameTags{
#include "totndef.h"		/* Service and user Native code functions */
	FUNC_TABLE_SIZE
};


static pfunc	s_FuncArray[FUNC_TABLE_SIZE];
#ifdef USE_SQC
static sys_driver_ftable    s_ftable; /* function table */
static int                  s_driverID							= 0;                    /* driver ID, returned by o_sys_driver_register */
#endif
/* driver state, in this example is set and get by application */
//static char                 s_state[80]							= "";                   


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XOTVCH_STATUS MyStub(
   			int     request,              /* what to do, set by application */
            voidF   data                 /* input parameters */
			)
/*!<
  \Description: call a native function from the function table
  \Parameters: 
      \- request : 
      \- data : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
#ifdef XTVSER_CONFIG_MW_MI_SLAVE
	XBOOL enabled;
	XPVR_ENABLED_INFO enabledInfo;
	XPVR_GetEnabled(&enabled ,&enabledInfo);
	if (!enabled)
		return PVR_DISABLED_ERROR;
#endif
	return MyStubInternal(request,data);
}

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
XOTVCH_STATUS MyStubInternal(
   			int     request,              /* what to do, set by application */
            voidF   data                 /* input parameters */
			)
/*!<
  \Description: call a native function from the function table
  \Parameters: 
      \- request : 
      \- data : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("MyStubInternal")
	static int callNumber=0;
	XBOOL isMaster;
	static char buff1[10]="NDS XSG";
	static char buff2[10]="IEPG";

	if (callNumber == 0) {
		BRIDGE_IsMaster (&isMaster);
		if (isMaster == XFALSE) {
			callNumber++;
			register_client_attributes.prod_name = F_make(char,0,buff1);
			register_client_attributes.appl_name = F_make(char,0,buff2);
			register_client_attributes.prodid = 0x01;
			register_client_attributes.applid = 0x10;
		    register_client_attributes.expiration_date = 0x7fffffff;
			register_client_attributes.authorization_flags = 0x28cd8;
			register_client_attributes.file_usage = 0xffffffff; 
			register_client_attributes.file_limits = 0xffffffff; 

			o_fs_register_client( &register_client_attributes, NULLF (char) );
			
		}
	}
	
	XDEBUG_HIGH_REPORT_1(0u, "@@@function called = %d\n",request);
	if (request >= FUNC_TABLE_SIZE) {
		XDEBUG_ERROR_0(0u, "!!!!!!!!!!!!!!!!!!!!! EPG ACCESS NON-EXISTING PSC FUNCTION !!!!!!!!!!!!!!!!!!!!!!!!");
	}
	return s_FuncArray[request](data);
}
#endif

/* function table buding macro */
#undef DEF_N_FUNC
#define DEF_N_FUNC(name) s_FuncArray[name##_tag] = name;


	
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*---------------------------------------------------------------------------*/
void XChannelInit(void)
/*!<
  \Description: Function table buding and driver registration.
    Should be called from control.c
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("XChannelInit")
    
	XDEBUG_LOW_REPORT_0(0u, "native XtvInit function called\n");
	/* init function table using macro */
#include "totndef.h"


#ifdef USE_SQC
    s_ftable.name				= DRIVER_NAME;          /* Driver name */
    s_ftable.sys_query_data		= 0;					/* data to be returned with o_sys_info_query */
    s_ftable.sys_query_length	= 0;
    s_ftable.sys_set			= set;					/* function called by application to set state */
    s_ftable.sys_get			= 0;	/*get;			* function called by application to get state */

    s_driverID = o_sys_driver_register(&s_ftable);		/* Register driver with OpenTV */
    XDEBUG_LOW_REPORT_1(0u, "s_driverID = %d \r\n", s_driverID);
#endif
}
#endif

/*---------------------------------------------------------------------------*/
XOTVCH_STATUS MyDebug(void* array)
/*!<
  \Description: 
  \Parameters: 
      \- array : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	if(array)
		o_printf( array );
		return 0;
}

