/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  environt.c
*  Author              :  Steve Coul
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.Environment native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   ishab  $$Date:   May 16 2007 13:08:42  $
*
******************************************************************************/
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif 
#include "string.h"
#include "type.h"
#include "natdata.h"



#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "com_nds.h"
#include "nds_comm.h"

#include "apiofs.h"
#include "apigui.h"
#include "apiscrmn.h"
#include "apirtc.h"
#include "apisvm.h"

#include "api_ieng.h"
#include "apisienq.h"
#include "appmgr.h"
#include "nat.h"
#include "natutil.h"

#include "applog.h"
#include "api_dvci.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_ENVIRON_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef GRAPHICS_USE_COVERT_FP_AREA
/* start form 0,0 since covert FP is not used  */
#define Y_MARGIN 0
#else
#define Y_MARGIN 4
#endif

/* Ruled by the RTC/Core environment, this is used to convert OS "ticks" into Milliseconds */

#define TICK_TIME_IS_MS (10)
#define JNI_OK                                  (0)
#define JNI_ERROR                               (-1)

/*IPv4 Address length define value*/
#define IPv4_ADDRESS_LENGTH   4

/*user agent max buffer size*/
#define MAX_USER_AGENT_BUFFER   256

/*strucs */
typedef enum core_type
{
     CORE_31 = 1,
     CORE_40 = 2
} CORE_TYPE;

typedef struct
    _JNI_IPADDRESS
    {
        jbyteArray jIPAddress;
        jint       jAddressType;
    } JNI_IPADDRESS;

#ifndef FEATURE_STANDARD_JNI
extern void dump_live_java_objects_prefix(struct _globals *gp, char *strPrefixName, jobject obj);
#endif 
extern char *Microchai_GetVersion(void);
/*Function Prototypes*/
static STATUS ExtractIPAddress(NatEnv * env, const IPADDRESS* ipaddress,jbyteArray *jAddress);


NATEXPORT jint NATCALL Java_com_nds_core_Environment_getApplicationPath(NatEnv *env , jclass thisClass, jbyteArray returnArray )
{
    jint    rc = (jint)-1;
	jint len = 0;
    USHORT  length;
	jbyte *a = NULL;
    EPGE_ENTRY_DBG((" core_Environment_getApplicationPath "));

    if ( gFDRUrl != NULL )
    {
        EPGE_DBG(("core_Environment_getApplicationPath => application url = %s\n ", gFDRUrl));
        if ( APIStrLen( gFDRUrl, &length ) == OK )
        {
            if ( returnArray == (jbyteArray)0 )
            {
                rc = (jint)length;
            } else {
				a=NAT_GET_BYTEARRAY_ELEMENTS(env, returnArray);
				len= NAT_GET_ARRAY_LEN(env, returnArray);
				if(a != NULL)
				{
                if ( length <= len )
                {
                    if ( APIStrCpy((UBYTE*)a, gFDRUrl) == OK )
                    {
                        rc = (jint)length;
                    }
					}
					NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, a);
				}
				else
				{
					EPGE_DBG(("core_Environment_getApplicationPath => a is NULL"));
                }
            }
        }
    }
    else
    {
        EPGE_DBG((" application url is null "));
    }

    EPGE_EXIT_DBG((" core_Environment_getApplicationPath "));
    return rc;
}


NATEXPORT jstring NATCALL Java_com_nds_core_Environment_getApplicationName(NatEnv *env , jclass thisClass)
{
	jstring temp_appname = 0;
	EPGE_ENTRY_DBG((" core_Environment_getApplicationName "));
	if(gAppName != NULL)
	{
		temp_appname = allocateJavaStringFromDVBString(env,gAppName);
	}
	EPGE_EXIT_DBG(("core_Environment_getApplicationName"));
	return temp_appname;
}

NATEXPORT jint NATCALL Java_com_nds_core_Environment_getScreenWidth(NatEnv *env, jclass thisClass )
{
    USHORT w;
    EPGE_ENTRY_DBG((" core_Environment_getScreenWidth "));

    w = APIDavinci_GetCurrentOSDWidth();
    EPGE_DBG(("core_Environment_getScreenWidth => screen width = %d\n ", w));
    EPGE_EXIT_DBG((" core_Environment_getScreenWidth "));
    return (jint)w;
}

NATEXPORT jint NATCALL Java_com_nds_core_Environment_getScreenHeight(NatEnv *env, jclass thisClass )
{
    USHORT h;
    EPGE_ENTRY_DBG((" core_Environment_getScreenHeight "));
    h = APIDavinci_GetCurrentOSDHeight() - Y_MARGIN; 
    EPGE_DBG(("core_Environment_getScreenHeight => screen Height = %d\n ", h));
    EPGE_EXIT_DBG((" core_Environment_getScreenHeight "));
    return (jint)h;
}

NATEXPORT jint NATCALL Java_com_nds_core_Environment_getOSTimeMs(NatEnv *env, jclass thisClass)
{
    ULONG tick = 0;
    EPGE_ENTRY_DBG((" core_Environment_getOSTimeMs "));
    APIGetOSTime(&tick);
    EPGE_DBG(("core_Environment_getOSTimeMs => OS Time in MS = %d\n ", tick * TICK_TIME_IS_MS));
    EPGE_EXIT_DBG((" core_Environment_getOSTimeMs "));
    return (jint)(tick * TICK_TIME_IS_MS);
}


NATEXPORT jint NATCALL Java_com_nds_core_Environment_coreIdentityIntValue(NatEnv *env, jclass thisClass)
{
    USHORT core_ver=0;
    EPGE_ENTRY_DBG((" core_Environment_coreIdentityIntValue "));
#if API >= 40
    core_ver=CORE_40;
#else
    core_ver=CORE_31;
#endif

    EPGE_DBG((" core_Environment_coreIdentityIntValue => CORE version = %d\n ", core_ver));
    EPGE_EXIT_DBG((" core_Environment_coreIdentityIntValue "));
    return(jint)core_ver;
}

NATEXPORT jstring NATCALL Java_com_nds_core_Environment_stbIdentityStringValue(NatEnv *env, jclass thisClass, jint jOption)
{
    STB_IDENTITY stb_identity;
    UBYTE id_str[10] = { '\0' };
    EPGE_ENTRY_DBG((" core_Environment_stbIdentityStringValue "));

    if (APIEnquireSTBIdentity(&stb_identity) != OK)
    {
        stb_identity.serial_no = 0L;  /* Always return a value but just 0 if a problem */
#ifdef DIRECTV
        stb_identity.main_software_version = 0;
#else /*DIRECTV*/
        stb_identity.core_version = 0;
#endif /*DIRECTV*/
    }

    switch(jOption)
    {
    case -1:    /* softwareVersion */
#ifdef DIRECTV
        APISprintf( 0, id_str, (const UBYTE *)"%04X", stb_identity.main_software_version );
#else /*DIRECTV*/
        APISprintf( 0, id_str, (const UBYTE *)"%03X", stb_identity.core_version );
#endif /*DIRECTV*/
        break;
    case -2:    /* serialNumber */
        APISprintf( 0, id_str, (const UBYTE *)"%08X", stb_identity.serial_no );
        break;
    case -3:    /* ISO639 language code */
        {
            ISO639 iso639_language;
            STATUS status;

            status = APPMGRGetISO639Language(&iso639_language);

            if (status == OK)
            {
                id_str[0] = iso639_language.lang[0];
                id_str[1] = iso639_language.lang[1];
                id_str[2] = iso639_language.lang[2];
                id_str[3] = '\0';
            }
        }
        break;
    default:
        break;
    }
    EPGE_DBG(("core_Environment_stbIdentityStringValue => stbIdentityStringValue = 0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x\n ",
            id_str[0],id_str[1],id_str[2],id_str[3],id_str[4],id_str[5],id_str[6],id_str[7],id_str[8],id_str[9]));
    EPGE_EXIT_DBG((" core_Environment_stbIdentityStringValue "));

    return( allocateJavaStringFromDVBString(env, id_str) );
}


NATEXPORT jint NATCALL Java_com_nds_core_Environment_stbIdentityIntValue(NatEnv *env, jclass thisClass, jint jOption)
{
    STB_IDENTITY stb_identity;
    jint jRetVal = (jint)0;
    EPGE_ENTRY_DBG((" core_Environment_stbIdentityIntValue "));

    if (APIEnquireSTBIdentity(&stb_identity) == OK)
    {
        EPGE_DBG(("core_Environment_stbIdentityIntValue => jOption = %d\n", jOption));
        switch(jOption)
        {
        case -1:    /* manufacture ID */
            EPGE_DBG(("core_Environment_stbIdentityIntValue => manufacturer ID = %d\n ", stb_identity.manufacturer_id));
            jRetVal = (jint)stb_identity.manufacturer_id;
            break;
        case -2:    /* Model ID */
            EPGE_DBG(("core_Environment_stbIdentityIntValue => Model ID = %d\n ", stb_identity.model_id));
            jRetVal = (jint)stb_identity.model_id;
            break;
#ifdef DIRECTV
        case -4:    /* Receiver ID */
            EPGE_DBG(("core_Environment_stbIdentityIntValue => Receiver ID = %d\n ", stb_identity.receiver_id));
            jRetVal = (jint)stb_identity.receiver_id;
            break;
#else /*DIRECTV*/
        case -3:    /* Hardware ID */
            EPGE_DBG(("core_Environment_stbIdentityIntValue => Hardware ID = %d\n ", stb_identity.hardware_id));
            jRetVal = (jint)stb_identity.hardware_id;
            break;
#endif /*DIRECTV*/
        default:
            break;
        }
    }
    EPGE_EXIT_DBG((" core_Environment_stbIdentityIntValue "));
    return(jRetVal);
}

/* CQ159309
   Method for printing objects in Java Heap for memory analysis */

NATEXPORT void NATCALL Java_com_nds_core_Environment_natPrintObjectListInJavaHeap(NatEnv *env,jclass thisClass)
{  
    
    EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeap "));
    
    
   #ifndef FEATURE_STANDARD_JNI
    dump_live_java_objects_prefix((Globals *)env, NULL,0); /* definition in mchai.c */
   #endif 	
    
    EPGE_EXIT_DBG((" core_Environment_natPrintObjectListInJavaHeap "));
}

/*CQ# 484608 */


NATEXPORT void NATCALL Java_com_nds_core_Environment_natPrintObjectListInJavaHeapPrefixPerspective(NatEnv *env, jclass thisClass, jstring jPrefix_name,jobject obj)
{  
    UBYTE *strPrefixName = NULL ;
	int length= 0;
    EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeapPrefix "));
    

    if(jPrefix_name == 0)
     {
     if(obj!=0)
        {
		 EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeap => obj!=0"));
		#ifndef FEATURE_STANDARD_JNI
		 dump_live_java_objects_prefix((Globals *)env, NULL,obj); /* definition in mchai.c */
		#endif 
         PDfree(strPrefixName);
		}
		else
		{
		EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeap => obj==0"));
		#ifndef FEATURE_STANDARD_JNI
        dump_live_java_objects_prefix((Globals *)env, NULL,0); /* definition in mchai.c */
		#endif 
        PDfree(strPrefixName);
		}
     }
	else{
		CollapseJavaStringToANSI(env, jPrefix_name);
		length= strlen((const char*)tempStringBuffer);
		strPrefixName = (UBYTE*)PDalloc(((strlen((const char*)tempStringBuffer))+1) * sizeof(UBYTE)); 
		if(strPrefixName!=NULL)
	{
        
		strncpy((char *)strPrefixName,(const char*)tempStringBuffer,strlen((const char*)tempStringBuffer)+1);

		if(obj!=0)
        {
		 EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeap => obj!=0"));
	#ifndef FEATURE_STANDARD_JNI
		 dump_live_java_objects_prefix((Globals *)env, (char *)strPrefixName,obj); /* definition in mchai.c */
	#endif 
         PDfree(strPrefixName);
		}
		else
		{
		EPGE_ENTRY_DBG((" core_Environment_natPrintObjectListInJavaHeap => obj==0"));
	#ifndef FEATURE_STANDARD_JNI
        dump_live_java_objects_prefix((Globals *)env, (char *)strPrefixName,0); /* definition in mchai.c */
	#endif 
        PDfree(strPrefixName);
		}
	}
   }
    EPGE_EXIT_DBG((" core_Environment_natPrintObjectListInJavaHeapPrefix "));
}




/* Get the CA System ID to which the inserted Smart Card belongs */
NATEXPORT jint NATCALL Java_com_nds_core_Environment_natGetCASystemId(NatEnv *env, jclass thisClass)
{
    jint jCASystemId        = 0;
    STATUS  status          = ERROR;
    USHORT ca_system_id     = 0;
    EPGE_ENTRY_DBG((" core_Environment_natGetCASystemId "));

    status = APPMGRInvokeOperation(APPMGR_CB_GET_CA_SYSTEM_ID, (void*)&ca_system_id);

    if (status == OK)
    {
        EPGE_DBG(("core_Environment_natGetCASystemId => CASystemId = %d\n ", ca_system_id));
        jCASystemId = (jint) ca_system_id;
    }
    else
    {
        EPGE_DBG(("core_Environment_natGetCASystemId => ca_system_id not found\n "));
    }

    EPGE_EXIT_DBG((" core_Environment_natGetCASystemId "));
    return jCASystemId;
}

/*****************************************************************************
*
* Function Name :   Java_com_nds_core_Environment_natGetSTBPhysicalAddress
* Description   :   Get the PhysicalAddress
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL Java_com_nds_core_Environment_natGetSTBPhysicalAddress(NatEnv *env, jclass thisClass, jbyteArray jPhysicalAddress)
{
    STATUS  status = ERROR;
    jint retValue = JNI_ERROR;
	jbyte *jBuffer = NULL;
    DIAGNOSTIC_PARAMETER diag_data   = {{0}};
    DIAGNOSTIC_TYPE diagInfoType = STB_MAC_ADDRESS;
    EPGE_ENTRY_DBG((" core_Environment_natGetSTBPhysicalAddress "));

	jBuffer= NAT_GET_BYTEARRAY_ELEMENTS(env,jPhysicalAddress);

        status = APIGetDiagnosticParameter(diagInfoType, &diag_data);

	if(jBuffer != NULL)
	{
        if(OK == status)
        {
            EPGE_DBG(("core_Environment_natGetSTBPhysicalAddress => STBPhysicalAddress = 0x%x0x%x0x%x0x%x0x%x0x%x\n ", diag_data.mac_address[0],
                                                                           diag_data.mac_address[1],
                                                                           diag_data.mac_address[2],
                                                                           diag_data.mac_address[3],
                                                                           diag_data.mac_address[4],
                                                                           diag_data.mac_address[5]));
            memcpy(jBuffer,diag_data.mac_address,MAC_ADDR_SIZE);
            retValue = JNI_OK;
        }
        else
        {
            EPGE_DBG(("core_Environment_natGetSTBPhysicalAddress => STBPhysicalAddress not found\n "));
        }

		NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPhysicalAddress, jBuffer);
	}
	else
	{
		EPGE_DBG(("core_Environment_natGetSTBPhysicalAddress =>jBuffer is NULL \n "));
    }
    EPGE_EXIT_DBG((" core_Environment_natGetSTBPhysicalAddress "));
    return retValue;
}





/*****************************************************************************
*
* Function Name :   Java_com_nds_core_Environment_natGetSTBIPAddress
* Description   :   Get the IP Address of STB
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jbyteArray NATCALL Java_com_nds_core_Environment_natGetSTBIPAddress(NatEnv *env, jclass thisClass)
{
    STATUS       status       = ERROR    ;
    DIAGNOSTIC_PARAMETER  diag_data = {{0}};
    DIAGNOSTIC_TYPE diagInfoType = STB_NI_IP_ADDRESS;
    jbyteArray ip_address = 0;
    EPGE_ENTRY_DBG((" core_Environment_natGetSTBIPAddress "));

    /*Get the IP ADDRESS of STB*/
    status = APIGetDiagnosticParameter(diagInfoType, &diag_data);
        if(OK == status)
        {
            /*Get the Address from the IPADDRESS data structure*/
            status = ExtractIPAddress(env,(const IPADDRESS*)&(diag_data.ip_address),&ip_address);

            if(OK != status)
            {
              ip_address = 0;
            }
        }
        else
        {
            EPGE_DBG(("core_Environment_natGetSTBIPAddress => STBIPAddress not found\n "));
        }

    EPGE_EXIT_DBG((" core_Environment_natGetSTBIPAddress "));
    return ip_address;
}

/*****************************************************************************
*
* Function Name :   Java_com_nds_core_Environment_natConfigureUserAgent
* Description   :   Configures the user agent
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jboolean NATCALL Java_com_nds_core_Environment_natConfigureUserAgent(NatEnv *env, jclass thisClass, jstring jcomments)
{
	STATUS       status	      = ERROR;
	jboolean    	ret		  = NAT_FALSE;
	UBYTE  userAgentBuff[MAX_USER_AGENT_BUFFER] = {0};
	EPGE_ENTRY_DBG((" core_Environment_natConfigureUserAgent "));

	CollapseJavaStringToANSI( env, jcomments );
	/* Assuming 128 characters would be enough for Engine internal configuration i.e. for Company-Name Engine/Engine-Version-number */

	status = APICreateUserAgentString(userAgentBuff, (const UBYTE*)"NDS VM Engine", (const UBYTE*)NAT_GET_VMVERSION(), NULL, 0);

	status |= APIStrCat(userAgentBuff, (const UBYTE*)" (");
	status |= APIStrCat(userAgentBuff, tempStringBuffer);
	status |= APIStrCat(userAgentBuff, (const UBYTE*)")");
	if(status == OK)
	{
		EPGE_DBG(("core_Environment_natConfigureUserAgent -> calling APIOfsConfigUserAgent() userAgentBuff = 0x%x", userAgentBuff));
	    status = APIOfsConfigUserAgent(userAgentBuff);
	}
	if (status == OK)
	{
		ret = NAT_TRUE;
	}
	EPGE_DBG(("core_Environment_natConfigureUserAgent -> APIOfsConfigUserAgent() returned status = %ld", status));
	EPGE_EXIT_DBG((" core_Environment_natConfigureUserAgent "));
	return ret;
}


/*****************************************************************************
*
* Function Name :   ExtractIPAddress
* Description   :   Converts a IP_ADDRESS UNION to JNI_IPADDRESS
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    ExtractIPAddress(NatEnv * env, const IPADDRESS* ipaddress,
                                  jbyteArray *jAddress)
{
    STATUS  status       = OK;
    ULONG   ipv4_address = 0;

        switch(ipaddress->type)
        {
            case IPV6_ADDRESS_TYPE:
                    /* Get the Address(string) IPv6 from the IP ADDRESS data structure  */
                    *jAddress  =  JavaByteArrayFromCByteArray(env,
                                                &((((IPADDRESS*)ipaddress)->address).IPv6_Address[0]));
                    break;
            case IPV4_ADDRESS_TYPE:
                    /* Get the Address(string)IPv4 from the IP ADDRESS
                       data structure   */
                    ipv4_address   =   ipaddress->address.IPv4_Address;
                    *jAddress   =   JavaByteArrayFromCDataArray(env,
                                               (UBYTE *)&ipv4_address,
                                                IPv4_ADDRESS_LENGTH);
                    break;
					
            default:
                    status = ERROR;
                    break;
        }
    return status;
}



