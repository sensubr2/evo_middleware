/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Test support functions for XTVFS API

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <stdio.h>
#endif
#include <stdarg.h>

/* project include files */
#include "xtvdisk.h"
#include "xtvfstest.h"
#include "xtvfs.h"
#include "xdat.h"

/* GNU header is crazy. To make GCC happy, put it the last */ 
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif 


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef DEBUG
  #define XDAT_DEBUG_PRINT 1
  #ifndef __KERNEL__
    #define XDAT_PRINTF printf
  #else
    #define XDAT_PRINTF printk
  #endif 
#else
  #undef XDAT_DEBUG_PRINT 
  #define XDAT_PRINTF(a) 
#endif 

#define BUF_MSG_SIZE (200)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
int XDATDebugPrint=1;
int XDATDebugPrintLow=0;

int iXdatWriteEnableBypass;   /* to be used by XDAT-PC */

/* for testing without XDAT component only */
static int XDAT_stub_init = 0;
static int DFAT_same_err = 0;
static int VFAT_same_err = 0;
static int HDD_Low_failed = 0;
static int disable_xdat_print = 0;
static int disable_xdat = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void print_test_name(_in_ XDAT_TEST test);
void DisableXDAT(int disable);
void DisableXDATPrintout(int disable);
static void Xtvfs_Msg( char *format, va_list args);
static void XdatInit( int print);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*******************************/
/* for testing without XDAT component only */
/* have temporary XDAT stubs here */
/*******************************/



/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_Store2 (_in_ XDAT_COMPONENT component, _in_ XDAT_TEST test,
		_in_ XDAT_LOG_LEVEL level, _in_ char * format, ...)
/*!<
  \Description: Stores a debug log.
  \Parameters:
      \- component : Component producing the debug
      \- test : Test currently running
      \- level : level of severity of the message
      \- format : printf compatible string
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	va_list	args;

	if (!XDAT_stub_init) {
		XDAT_stub_init = 1;
		XdatInit(0);		/* init, do not print */
	}
	if (disable_xdat_print) {
		return XSTATUS_OK;
	}
	/* print to regular debug */
	print_test_name(test);
	va_start( args, format );
	Xtvfs_Msg(format,args);
	va_end( args );
	XDAT_PRINTF ("\n");
	return (X_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestResult (_in_ XDAT_TEST test, _in_ XDAT_STATUS status, _in_ XULONG private_data)
/*!<
  \Description: Store a test status.
  \Parameters:
      \- test : Test currently running
      \- status : One of the pre-defined XDAT statuses that will be used to select the next text
	  \- private_data : 4 bytes that the component can use, if necessary, for additional data
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
#ifdef XDAT_DEBUG_PRINT	
		char stat[10];
#endif

	if (!XDAT_stub_init) {
		XDAT_stub_init = 1;
		XdatInit(1);		/* init, and print */
	}
	if (status!=XDAT_STATUS_PASS) {
		/* rememeber status for XDAT testing */
		switch (test) {
		   case E_XDAT_TEST_XTVFS_DFAT_CROSS_BAD_SECTORS :
				DFAT_same_err = 1;
			 break;
		   case E_XDAT_TEST_XTVFS_VFAT_CROSS_BAD_SECTORS :
				VFAT_same_err = 1;
			 break;
			case E_XDAT_TEST_XTVFS_INIT_LOW :
				HDD_Low_failed = 1;
			 break;
			default:  /* others are not interesting, because it is a stub */
			 break;
		}
	}
#ifdef XDAT_DEBUG_PRINT	
	switch (status)
	{
		case XDAT_STATUS_ABORT:
			strcpy(stat,"ABORT"); 
		break;
		case XDAT_STATUS_RESET:
			strcpy(stat,"RESET"); 
		break;
		case XDAT_STATUS_PASS:
			strcpy(stat,"PASS"); 
		break;
		case XDAT_STATUS_FAIL:
			strcpy(stat,"FAIL"); 
		break;
		case XDAT_STATUS_WARN:
			strcpy(stat,"WARN"); 
		break;
		default:
			strcpy(stat,"??????"); 
		break;
	}
	XDAT_LOG_Store2 (E_XDAT_COMPONENT_XTVFS, test, E_XDAT_LOG_LEVEL_TRACE, " ----------------> SetResult=%s, private_data=%u",stat,private_data);
#endif
return (X_OK);
}

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDAT_LOG_SetTestText (_in_ XDAT_TEST test, _in_ char * format,  ...)
/*!<
  \Description: Store a free text (limited to XDAT_TEST_SUMMARY_TEXT_LENGTH) for each test.
  \Parameters:
      \- test : Test currently running
      \- format : printf compatible string
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{

#ifdef XDAT_DEBUG_PRINT	
	va_list	args;
	/* print to debug log in case of a problem in addition to XDAT report */
	print_test_name(test);
	XDAT_PRINTF (" ------------------> summary text is: ");
	va_start( args, format );
	Xtvfs_Msg(format,args);
	va_end( args );
	XDAT_PRINTF ("\n");
#endif
return (X_OK);
}


/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XDAT_ENGINE_IsTestRelevant(XDAT_TEST test, XBOOL * relevant)
/*!<
  \Description: Determine whether or not the given test should be run. XDAT to decide
  \Parameters:
	  \- test : Test in question
	  \- relevant : whether or not (TRUE/FALSE) to run the test
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
#ifdef XDAT_MODE_EMULATION
	*relevant = XTRUE;
#else
	*relevant = XFALSE;
#endif
	return (X_OK);
}

/*---------------------------------------------------------------------------*/
int is_VFAT_same_err()
/*!<
  \Description: Check if there are VFAT cross (same) errors.
  \Parameters: 
  \Returns: 
	Number of cross errors
\*---------------------------------------------------------------------------*/
{
	return VFAT_same_err;
}

/*---------------------------------------------------------------------------*/
int is_HDD_Low_failed()
/*!<
  \Description: Check if XhDDLowxxx functions failed.
  \Parameters: 
  \Returns: 
	1 if XhDDLowxxx functions failed
\*---------------------------------------------------------------------------*/
{
	return HDD_Low_failed;
}



/*---------------------------------------------------------------------------*/
int is_DFAT_same_err()
/*!<
  \Description: Check if there are DFAT cross (same) errors.
  \Parameters: 
  \Returns: 
	Number of cross errors
\*---------------------------------------------------------------------------*/
{
	return DFAT_same_err;
}


static void print_test_name(_in_ XDAT_TEST test)
{
	switch (test)
	{
		case E_XDAT_TEST_XTVFS_INIT :
			XDAT_PRINTF ("XTVFS_INIT");
			break;
		case E_XDAT_TEST_XTVFS_INIT_LOW :
			XDAT_PRINTF ("XTVFS_INIT_LOW");
			break;
	   case E_XDAT_TEST_XTVFS_TEST_2 :
			XDAT_PRINTF ("XTVFS_TEST_2");
		 break;
	   case E_XDAT_TEST_XTVFS_TEST_100 :
			XDAT_PRINTF ("XTVFS_TEST_100");
		 break;
	   case E_XDAT_TEST_XTVFS_SECTOR_0 :
			XDAT_PRINTF ("XTVFS_SECTOR_0");
		 break;
	   case E_XDAT_TEST_XTVFS_BOOT_SECTOR :
			XDAT_PRINTF ("XTVFS_BOOT_SECTOR");
		 break;
	   case E_XDAT_TEST_XTVFS_DFAT1_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_DFAT1_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_DFAT2_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_DFAT2_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_DFAT_CROSS_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_DFAT_CROSS_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_DFAT_INCONSISTENCY :
			XDAT_PRINTF ("XTVFS_DFAT_INCONSISTENCY");
		 break;
	   case E_XDAT_TEST_XTVFS_VFAT1_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_VFAT1_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_VFAT2_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_VFAT2_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_VFAT_CROSS_BAD_SECTORS :
			XDAT_PRINTF ("XTVFS_VFAT_CROSS_BAD_SECTORS");
		 break;
	   case E_XDAT_TEST_XTVFS_VFAT_INCONSISTENCY :
			XDAT_PRINTF ("XTVFS_VFAT_INCONSISTENCY");
		 break;
	   case E_XDAT_TEST_XTVFS_ROOT_DIR :
			XDAT_PRINTF ("XTVFS_ROOT_DIR");
		 break;
	   case E_XDAT_TEST_XTVFS_OTVERT_MAP :
			XDAT_PRINTF ("XTVFS_OTVERT_MAP");
		 break;
	   case E_XDAT_TEST_XTVFS_DEVIO :
			XDAT_PRINTF ("XTVFS_DEVIO");
		 break;
	   case E_XDAT_TEST_XTVFS_DEBUG :
			XDAT_PRINTF ("XTVFS_DEBUG");
		 break;
	   case E_XDAT_TEST_XTVFS_DIR :
			XDAT_PRINTF ("XTVFS_DIR");
		 break;
	   case E_XDAT_TEST_XTVFS_SMART :
			XDAT_PRINTF ("XTVFS_SMART");
		 break;
	   case E_XDAT_TEST_XTVFS_PC :
			XDAT_PRINTF ("XTVFS_PC");
		 break;
	   default :
			XDAT_PRINTF ("XTVFS_unknown");
		  break;
	}
}

void DisableXDAT(int disable)
{
	disable_xdat = disable;

}

void DisableXDATPrintout(int disable)
{
	disable_xdat_print = disable;
}

void Xtvfs_Msg( char *format, va_list args)
{

	char str[BUF_MSG_SIZE];
	vsnprintf(str, BUF_MSG_SIZE, format, args);
	XDAT_PRINTF(str);
	return;
}
/*===========================================================================*/
XSTATUS XDEBUG_Xtvfs_Msg(const char *format, va_list args)
/*!<
  \Description: Used to print messages from Xdbg_prinf when complilation option is set to XDebug
		Allow to control debug printout during run
  \Parameters:
      \- format : format string
      \- args : argument list
  \Returns:
	Status: alyways OK
\*===========================================================================*/
{
	char str[BUF_MSG_SIZE];
	if (XDATDebugPrint) {
		vsnprintf(str, BUF_MSG_SIZE, format, args);
	    XDAT_PRINTF(str);
	}
	return 0;
}

static void XdatInit( int print)
{
#ifdef XDAT_MODE_EMULATION

	int enable;
	
	if (iXdatWriteEnableBypass) {
		enable = 0;
	}
	else {
		enable = 1;
	}

	if (print) {
		XtvfsWriteProtectEnable(enable);
	}
	else {
		XtvfsWriteProtectEnableNoPrint(enable);
	}
#endif
}


