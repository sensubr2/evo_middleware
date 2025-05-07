/*****************************************************************************
*  Copyright (c) 1995  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  US CABLE
*  Task/Module Name    :
*  File Name           :  stbdsnmp.c
*  Author              :  Jeremy Samways
*  Originated          :  03/09/02 15:37:00
*
*  Description         :  Get and functions for the NDS-STB-DIAG-MIB
*                      :  This file was created as a result of CQ18158. Its
*                         a renamed version of stbd_local.c This was done
*                         because the filename was greater than 8 chars long
*                         which screwed up the TP3 compiler.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:00:10  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
/*******	Core includes for API functions	*******/
#include "type.h"
#if CORE >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "hditype.h"
#include "apitype.h"
#include "apisvm.h"
#include "apidev.h"
#include "ucos.h"
#include "apidlddg.h"
#include "apisienq.h"
#include "apirtc.h"

#include "rtc.h"

/*******	Treck and system includes	*******/
#include "trdefs.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"
#include "trmib.h"
#include "trconsts.h"
#include "stbd_var.h"
#include "stbdsnmp.h"
#include "trregstr.h"
#include "trsocket.h"


extern char      *GetReceiverSwVersion		(void);
extern void       GetCurrentServiceStatus	(SERVICE_STATUS *current_service_status);
extern USHORT     GetCurrentBouquetId		(void);

/*******	Function prototypes	*******/

long *tfdiag_group_info_get(u_char , int * );

#ifdef NORTH_AMERICAN_CABLE
/* Default value to return if the get fails */
static ULONG defaultval = 0;
static long *returnval;
#endif

/*******************************************************************************
 *
 *  Function Name :	tfdiag_group_info_get
 *  Description   :	GET functions for the NDS-STB-DIAG-MIB in the SNMP agent.
 *
 *  Parameters    : what    - enumeration of the MIB leaf.
 *  Changes       : length  - Set to the length of the value to be returned to
 *                            the SNMP agent.
 *  Returns       :	*       - The address of the information that the agent GET
 *                            requested.
 *
 ******************************************************************************/
long *tfdiag_group_info_get(u_char what, int *length)
/*
 * what		-	one of #define's in stbd_var.h
 * length	-	pointer to the value length
 * RETURN:		pointer to the variable's value on success, NULL on failure
 */
{
#ifdef NORTH_AMERICAN_CABLE
	DIAGNOSTIC_PARAMETER 	diagnostic_parameter;
	STB_IDENTITY    identity;
    DLD_DIAGNOSTIC  download;
    SERVICE_STATUS  status;
	char            buf[64];
    struct tm       td;
	USHORT			bouquetid;

	defaultval = 0L;
	returnval = (long*)&defaultval;

	switch(what)
	{
		case DIAGSTBMODELNUMBER :
		{
			APIEnquireSTBIdentity(&identity);
			defaultval = (ULONG)identity.model_id;
			*length = 4;
		}
		break;

        case DIAGSTBSERIALNUMBER :
		{
			APIEnquireSTBIdentity(&identity);
			defaultval = (ULONG)identity.serial_no;
			*length = 4;
		}
		break;

		/* It doesn't seem to be possible to get this at the moment so
		   we return a dummy value for now. */
        case DIAGSMARTCARDID :
		{
			defaultval = 0L;
			*length = 4;
		}
		break;

        case DIAGSOFTWAREVERSION :
		{
			returnval = (long*)GetReceiverSwVersion();
			*length = strlen((char*)returnval);
		}
		break;

        case DIAGHARDWAREVERSION :
		{
			APIEnquireSTBIdentity(&identity);
			defaultval = (ULONG)identity.hardware_id;
			*length = 4;
		}
		break;

        case DIAGDOWNLOADSTATUS :
		{
			APIGetDownloadDiagnostic(&download);
			/* enumerations in the MIB start from 1 not 0, so we add 1 onto the
			   enumerated value that is held in the download status structure. */
			defaultval = (ULONG)download.current_status + 1;
			*length = 4;
		}
		break;

        case DIAGBOUQUETID :
		{
			SERV_GetBouquetID(&bouquetid);
			returnval = (long*)&bouquetid;
			*length = 4;
		}
		break;

        case DIAGDOCSISMAC :
		{
			APIGetDiagnosticParameter(DOCSIS_MAC_ADDRESS, &diagnostic_parameter);
			returnval = (long*)&diagnostic_parameter.mac_address;
			*length   = 6;
		}
		break;

        case DIAGMOTHERBOARDMAC :
		{
			APIGetDiagnosticParameter(STB_MAC_ADDRESS, &diagnostic_parameter);
			returnval = (long*)&diagnostic_parameter.mac_address;
			*length   = 6;
		}
		break;

        case DIAGUSBEXTERNALMAC :
		{
			APIGetDiagnosticParameter(EXTERNAL_MAC_ADDRESS, &diagnostic_parameter);
			returnval = (long*)&diagnostic_parameter.mac_address;
			*length   = 6;
		}
		break;

		/* Its not possible to get this value yet */
        case DIAGVODNODEGROUPID :
		{
			defaultval = 0;
			*length = 4;
		}
		break;

		/***************************************************************
		 This is extracted from the SNMPv2 SMI

         DESCRIPTION "The current date and time. This is in the following
		              format :

                       field  octets  contents                  range
                       -----  ------  --------                  -----
                         1      1-2   year                      0..65536
                         2       3    month                     1..12
                         3       4    day                       1..31
                         4       5    hour                      0..23
                         5       6    minutes                   0..59
                         6       7    seconds                   0..60
                                      (use 60 for leap-second)
                         7       8    deci-seconds              0..9
                         8       9    direction from UTC        '+' / '-'
                         9      10    hours from UTC            0..11
                        10      11    minutes from UTC          0..59

                       For example, Tuesday May 26, 1992 at 1:30:15 PM
                       EDT would be displayed as:

                                  1992-5-26,13:30:15.0,-4:0

                       Note that if only local time is known, then
                       timezone information (fields 8-10) is not

         ****************************************************************/

        case DIAGCURRENTDATEANDTIME :
		{
			RTCGetAnsiTimeDate(&td);
			sprintf(buf, "%4d-%d-%d,%d:%d:%d.0,%d:%d",
							td.tm_year + 1900,
							td.tm_mon,
							td.tm_mday,
							td.tm_hour + td.tm_isdst,
							td.tm_min,
							td.tm_sec,
							0, 0);
			returnval = (long*)buf;
			*length   = strlen(buf);
		}
		break;

		/* enumerations in the MIB start from 1 not 0, so we add 1 onto the
		   enumerated value that is held in the download status structure. */
        case DIAGTUNESTATUS :
		{
			GetCurrentServiceStatus(&status);
			defaultval = (ULONG)status + 1;
			*length = 4;
		}
		break;
	}


    return (long*)returnval;
#else

	*length = 0;
	return (long*)NULL;
#endif

}

/* END */

