/*****************************************************************************
*  Copyright (c) 2000 - 2004 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : iEngine
*  Task/Module Name : AppSign
*  File Name        : appsign.c
*  Author           :
*  Creation Date    :
*
*  Description      : Application Signing feature.
*                     This feature verifies application integrity using
*                     a carouseled hashfile - refer IQT214 and STA 22057 for details
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/

#include <string.h>

#ifdef FEATURE_APPLICATION_SIGNING
#include "ieng_cfg.h"


#ifdef IVIDEOGUARD_SUPPORTED

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "cmi_cmm.h"
#include "ucos.h"
#include "api_ieng.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "ofs.h"
#include "ndstypes.h"
#include "n3t309.h"
#include "apicagen.h"
#include "dverkcm.h"
#include "ivg_rm.h"

#include "coretask.h"
#include "apievent.h"
#include "iengevnt.h"
#include "iengtask.h"
#include "iengine.h"
#include "ivg.h"
#include "appsign.h"
#include "x509.h"
#include "api_util.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params)   IENG_APPSIGN_DBG(params)
#else
    #define IENG_DBG(params)
#endif


#define IVG_HASHFILE_URL              ("nds.hashfile")

#define DIGEST_TYPE_SHA1             (3)
#define SHA1_DIGEST_LENGTH         (20)

#define BITS_IN_BYTE                       (8)
#define BYTES_IN_SHORT                  (2)
#define BYTES_IN_LONG                    (4)
#define NIBBLES_IN_BYTE                 (2)
/*
#define HEX_MAP_LENGTH                 (6)

typedef struct _HEX_MAP
{
    unsigned char chr;
    unsigned char value;
} HEX_MAP;


static const HEX_MAP hex_map[HEX_MAP_LENGTH] = {
    {'A', 0x0A}, {'B', 0x0B},{'C', 0x0C}, {'D', 0x0D},{'E', 0x0E},{'F', 0x0F}

};
*/

typedef struct _APPFILE_DATA
{

    UBYTE digest_type;          /* Type of algorithm used */
    USHORT name_count;          /* Number of files in nds.hashfile */
    UBYTE name_len;             /* file name length */
    UBYTE *filename;            /* ptr to file name */
    UBYTE digest_length;        /* length of digest value */
    UBYTE *digest_value;        /* digest value */
    struct _APPFILE_DATA *next; /* List ptr */
} APPFILE_DATA;

typedef struct _HASHFILE_DATA
{
    USHORT digest_count;    /* Number of files */
    APPFILE_DATA *app_data; /* file list and digest codes */
    ULONG application_id;   /* Application ID */
    ULONG provider_id;      /* Provider ID */
    USHORT cert_len;        /* FS certificatre length */
    UBYTE *certificate;     /* certifcate bytes excluding certificate signature */
    UBYTE *cert_signature;  /* certifcate RSA signature */
    UBYTE signature_len;    /* RSA signature length for RSA signature of whole hashfile */
    UBYTE * signature;      /* RSA signature length */

} HASHFILE_DATA;


static void   RequestHashfileUpdates(NDS_HASHFILE *hashfile);
static STATUS ValidateHashFile(UBYTE *hashfile,ULONG length);
static STATUS ExtractDigestCount(UBYTE *hashfile, USHORT *inbytes_processed);
static STATUS ExtractFileData(UBYTE *hashfile,USHORT *inbytes_processed);
static STATUS ExtractApplicationID(UBYTE *hashfile, USHORT *inbytes_processed);
static STATUS ExtractProviderID(UBYTE *hashfile, USHORT *inbytes_processed);
static STATUS ExtractFSCertificate(UBYTE *hashfile, USHORT *inbytes_processed);
static STATUS ExtractRSASignature(UBYTE *hashfile,USHORT *inbytes_processed);
static STATUS PostHashFileStatusNotification(void);
static STATUS RetrieveShort(UBYTE *buf, USHORT *out_val, USHORT *inbytes_processed);
static STATUS RetrieveLong(UBYTE *buf, ULONG *out_val, USHORT *inbytes_processed);
static STATUS RetrieveByte(UBYTE *buf, UBYTE *out_byte, USHORT *inbytes_processed);
static STATUS BuildAppFileDataFromHashfile(APPFILE_DATA *appfile_data, UBYTE *hashfile, USHORT *inbytes_processed);
static STATUS ExtractSignatureLength(UBYTE *hashfile,USHORT *inbytes_processed);
static STATUS ExtractCertificateLength(UBYTE *hashfile,USHORT *inbytes_processed);

static BOOLEAN CheckFileName(UBYTE *file_name1, UBYTE *file_name2);
static BOOLEAN CheckDigest(APPFILE_DATA *appfile_data, UBYTE *file_data,ULONG len_data);
static void    CloseHashfileObjectRequest(OBJ_TAG *request_tag);
static STATUS  OpenHashfileObjectRequest(UBYTE *szUrl, OBJ_TAG *requestTag);
static STATUS  CreatePublicKeyInVerifierFormat(void);
static void stripURLQueryString(UBYTE *fileURL);

static OBJ_TAG f_hashfileRequestTag = 0;
static MEMORY_TAG f_hashfileTag = NULL;
static TAG f_hashfileUpdateTag = 0;

/* hashfile data */
static HASHFILE_DATA f_hashfile_data = {0};
static APPFILE_DATA *f_appfile_data = NULL;
static HASHFILE_STATUS f_hashfile_status = HASHFILE_NOT_ACQUIRED;
X509   f_x509 = { 0 };

/* General purpose URL bufer */
static UBYTE g_iengineStartURL[MAX_URL_LENGTH + 1] = { 0 };
static UBYTE f_hashFile_Urlbuffer[MAX_URL_LENGTH + 1] = { 0 };
static UBYTE  f_tempfileName[MAX_URL_LENGTH] = {0};


/*****************************************************************************
*
* Function Name : APIIsVerificationRequestSent
* Description   : It will tell that nds.hashfile request has been sent or not
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : BOOLEAN
*
*****************************************************************************/


BOOLEAN APIIsVerificationRequestSent(UBYTE *szStartUrl)
{
	BOOLEAN ret = FALSE;
    IENG_ENTRY_DBG((" APIIsVerificationRequestSent "));
	if(strcmp((char *)g_iengineStartURL,(char *)szStartUrl))
	{
		ret = FALSE;
	}
	else
	{
		if(f_hashfile_status == HASHFILE_VALID || f_hashfile_status == HASHFILE_ACQUISITION_IN_PROGRESS)
		{
			ret = TRUE;
		}
		else
		{
			ret = FALSE;
		}
	}
    IENG_DBG((" APIIsVerificationRequestSent=> hashfile status = %d, status = %d", f_hashfile_status, ret));
    IENG_EXIT_DBG((" APIIsVerificationRequestSent "));
	return ret;
}


/*****************************************************************************
*
* Function Name : APIInitAppVerification
* Description   : Initialises the iVideoGuard functionality of Application Verification
*                 within the iEngine. This triggers the loading and verification of the
*                 hashfile by the IEngine task. Called by the EPG after a
*                 EV_OFS_START_URL_TRIGGER event is received OR
*                 for a stored trigger event just before
*                 interactive is started.
* NOTE          : It should be called to load nds.hashfile.
*
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIInitAppVerification(UBYTE *szStartUrl)
{
    STATUS rc = APPSIGN_URL_ERROR;
    IENG_PL_INIT_IVG pl = {0};
    IENG_ENTRY_DBG((" APIInitAppVerification "));

    if ((szStartUrl != NULL) && (*szStartUrl != '\0'))
    {

        /* store the original url in a static variable*/
        stripURLQueryString(szStartUrl);
        strcpy((char *)g_iengineStartURL, (char *)f_tempfileName);

        /* Allocate memory for storing the start URL string. The iEngine task will be
           freeing this memory later on receipt of the EV_IENG_INIT_APP_VERIFY event. */

            rc = APIMemoryRequest(&pl.startUrlTag, NO_DISCARD, strlen((char *)f_tempfileName) + 1);

            if (rc == OK)
            {
                UBYTE *szUrl = NULL;
                if(APIMemoryLock(pl.startUrlTag, (void**)&szUrl) == OK)
                {
                    /* Copy the start URL string */
                    strcpy((char *)szUrl, (char *)f_tempfileName);

                    APIMemoryUnlock(pl.startUrlTag);

                    /* Trigger the loading of the configuration object file by the
                       iEngine task */
                    rc = OSQEasyPost(&pl,
                                     sizeof(pl),
                                     IENGINE_EV_QUEUE,
                                     OSGetTaskID(),
                                     IENGINE_TASK,
                                     EV_IENG_INIT_APP_VERIFY);

                }
                /* Free the memory for the start URL string if there was a problem */
                if (rc != OK)
                {
                    IENG_DBG((" APIInitAppVerification => Trigger for loading of the configuration object file by iEngine task failed rc = %d\n", rc));
                    APIMemoryRelease(&pl.startUrlTag);
                }
            }
            else
            {
                IENG_DBG((" APIInitAppVerification => APIMemoryRequest failed rc = %d\n", rc));
    }

    }
    IENG_DBG((" APIInitAppVerification => return status = %d\n", rc));
    IENG_EXIT_DBG((" APIInitAppVerification "));
    return rc;
}


/*****************************************************************************
*
* Function Name : APIGetHashfileStatus
* Description   : Returns the status of the hashfile for a given application URL.
*                 should be called by active Engine (HTML/VM) prior to
*                 loading the application.
* Arguments     : IN: szStartUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*                 OUT:hashfile_status - status of the hashfile
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
STATUS APIGetHashfileStatus( HASHFILE_STATUS *hashfile_status)
{
    STATUS status = APPSIGN_HASHFILE_TAG_ERR ;
    UBYTE *szHashfileUrl    = NULL;
    NDS_HASHFILE *hashfile  = NULL;
    IENG_ENTRY_DBG((" APIGetHashfileStatus "));
	
	if (f_hashfileTag != NULL)
    {

        /* Lock memory for the hashfile object data */
        if( APIMemoryLock(f_hashfileTag, (void **)&hashfile) == OK)
        {
            /* Lock memory for the absolute config object file URL */
            if (APIMemoryLock(hashfile->szUrlTag, (void **)&szHashfileUrl) == OK)
            {
                if (!strcmp((void *)szHashfileUrl, (void *)f_hashFile_Urlbuffer))
                {

                    *hashfile_status = f_hashfile_status;
                    status = OK;
                }
                else
                {
                    status = APPSIGN_HASHFILE_URL_ERR;
                }
                APIMemoryUnlock(hashfile->szUrlTag);
            }
            APIMemoryUnlock(f_hashfileTag);
        }

    }
    IENG_DBG((" APIGetHashfileStatus => hashfile url = 0x%x, f_hashFile_Urlbuffer = 0x%x, status = %d\n",
                szHashfileUrl, f_hashFile_Urlbuffer, status));
    IENG_EXIT_DBG((" APIGetHashfileStatus "));
    return status;
}


/*****************************************************************************
*
* Function Name : APIValidateFile
* Description   : validates if a name match was found for the file name within the hashfile
*                 If a name match is found, it passes the file data to verifier to compute an SHA1
*                 digest code. this is compared to the corresponding value in the hashfile.
*
* Arguments     : IN: szUrl - Pointer to the start URL trigger string
*                                  for the start trigger event
*                 IN:UBYTE *file_name
*                 IN:UBYTE *file_data, USHORT file_name_len, ULONG file_len
*
* Modifies      :
* Returns       : OK - If file name and digest matches
*                 ERROR - otherwise
*
*****************************************************************************/
STATUS APIValidateFile(UBYTE *szURL, UBYTE *file_data,  ULONG file_len)
{
    STATUS status = APPSIGN_HASHFILE_ERROR;

    BOOLEAN file_found = FALSE;
    BOOLEAN digest_match = FALSE;

    APPFILE_DATA *temp_file_data = NULL;
    IENG_ENTRY_DBG((" APIValidateFile "));

    if ((f_hashfile_status == HASHFILE_VALID) && (f_hashfile_data.app_data != NULL))
    {
        status = APPSIGN_APPDATA_ERROR;

        temp_file_data = f_hashfile_data.app_data;

        while (temp_file_data != NULL)
        {
            if(temp_file_data->filename)
            {
				stripURLQueryString(szURL);
                file_found = CheckFileName(f_tempfileName, temp_file_data->filename);

                if (file_found == TRUE)
                {
                    if (temp_file_data->digest_type != 0)
                    {
                        /* digest type is required */
                        digest_match = CheckDigest(temp_file_data,file_data,file_len);
                    }

                }

            }
            if (file_found == TRUE)
            {
                if ((digest_match == TRUE) || (temp_file_data->digest_type == 0))
                {
                    status = OK;
                }
                else
                {
                    status = APPSIGN_DIGEST_ERR;
                }
                break;
            }
            temp_file_data = temp_file_data->next;
        }

        if(file_found == FALSE)
        {
            status = APPSIGN_FILE_NOT_FOUND_ERR ;			
        }


    }
    else if((f_hashfile_status == HASHFILE_VALID) && (f_hashfile_data.digest_count == 0) )
    {
		status = OK;
	}
    IENG_DBG((" APIValidateFile => digest_match = %d, f_hashfile_data.digest_count = %d, f_hashfile_status = %d, file_found = %d, f_tempfileName = %d, status = %d",
                digest_match, f_hashfile_data.digest_count, f_hashfile_status, file_found, f_tempfileName, status));
    IENG_EXIT_DBG((" APIValidateFile "));
    return  status;
}

static int getURLPrefixIndex(UBYTE *szURL)
{
	int ret = 0;
#if defined(WIN32)
	char *point_slash,app_url[MAX_URL_LENGTH];
#endif/*WIN32*/
    IENG_ENTRY_DBG((" getURLPrefixIndex "));

	switch(szURL[0])
	{
		case 'h':
		case 'H':
            IENG_DBG((" getURLPrefixIndex => http url\n"));
		    ret = 3;
		    break;
		case 'd':
		case 'D':
		    if(szURL[1] == 's' || szURL[1] == 'S')
		    {
               IENG_DBG((" getURLPrefixIndex => dsmcc url\n"));
			   ret = 2;
			}
			else
			{
				ret = 3;
			}
			break;
		default:
		
		#if defined(WIN32)
			
			if(szURL[0] =='f' || szURL[0]=='F')

			{
				strcpy(app_url,f_hashFile_Urlbuffer);
				point_slash=strchr(app_url,'/');
				while (point_slash!=NULL)
				{		
					 ++ret;
					point_slash=strchr(point_slash+1,'/');
				}
				
	 	
			}
            IENG_DBG((" getURLPrefixIndex => file url\n"));
		#endif/*WIN32*/
		 break;


	}
    IENG_DBG((" getURLPrefixIndex => returning %d\n", ret));
    IENG_EXIT_DBG((" getURLPrefixIndex "));
	return ret;
}

/*****************************************************************************
*
* Function Name : APIIsSameStartTriggerContext
* Description   : check the new file url and tell us that this new file is from
*                 same context or not
*
*
* Arguments     : UBYTE *szURL: url of new file
*
*****************************************************************************/


 BOOLEAN APIIsSameStartTriggerContext(UBYTE *szURL)
{
	  int orilen,curlen;
	  int i,j =0;
      BOOLEAN context = FALSE;
      BOOLEAN file_found = FALSE;
      APPFILE_DATA *temp_file_data = NULL;
      UBYTE *oriContext = NULL;
      UBYTE *curContext = NULL;
      IENG_ENTRY_DBG((" APIIsSameStartTriggerContext "));
      IENG_DBG((" APIIsSameStartTriggerContext => new url = 0x%x\n", szURL));

	  if ((f_hashfile_status == HASHFILE_VALID) && (f_hashfile_data.app_data != NULL))
	  {
		  temp_file_data = f_hashfile_data.app_data;

		  while (temp_file_data != NULL)
		  {
			  if(temp_file_data->filename)
			  {
				  stripURLQueryString(szURL);
				  file_found = CheckFileName(f_tempfileName, temp_file_data->filename);

				  if (file_found == TRUE)
				  {
					 context = TRUE;
					 break;
				  }

			  }
			  temp_file_data = temp_file_data->next;
		  }
		  if(curContext)
		  {
			  IENG_FREE(curContext);
			  curContext = NULL;
		  }

	  }
	 if (file_found == FALSE)
	 {
		 UBYTE *tmpPtr     = NULL;

         orilen = strlen((void *)f_hashFile_Urlbuffer);
         curlen = strlen((void *)szURL);
         oriContext = (UBYTE *) IENG_MALLOC((orilen * sizeof(UBYTE))+1);
         curContext = (UBYTE *) IENG_MALLOC((curlen * sizeof(UBYTE))+1);

         if(oriContext && curContext)
		 {
			 for(i = orilen -1;i>=0;i--)
			 {
				 if(f_hashFile_Urlbuffer[i] == '/')
				  break;
			 }
			 if(i>0)
			 {
				 for(j=0;j<i;j++)
				 {
					 oriContext[j] = f_hashFile_Urlbuffer[j];
				 }
			 }
			 for(i = curlen -1;i>=0;i--)
			 {
				 if(szURL[i] == '/')
				  break;
			 }
			 if(i>0)
			 {
				 for(j=0;j<i;j++)
				 {
					 curContext[j] = szURL[j];
				 }
			 }

			 tmpPtr = (UBYTE *)strstr((void *) curContext, (void*)oriContext);
			 if(tmpPtr)
			 {
				 context = TRUE;
			 }
             IENG_FREE(oriContext);
             IENG_FREE(curContext);
	            curContext = oriContext = NULL;
	      }

	 }

  IENG_DBG((" APIIsSameStartTriggerContext => original context = 0x%x, current context = 0x%x, returning context = %d\n",
            oriContext, curContext, context));
  IENG_EXIT_DBG((" APIIsSameStartTriggerContext "));
  return context;
}


/*****************************************************************************
*
* Function Name : IEngineEvent_InitAppVerify
* Description   : Event handler for the EV_IENG_INIT_APP_VERIFY event. This requests
*                 the hashfile according to the start trigger URL
*                 string that was included in the event payload.
*
* Arguments     : IN: payload - Pointer to a EV_IENG_INIT_IVG event payload
* Modifies      : f_hashfileTag
* Returns       :
*
*****************************************************************************/
void IEngineEvent_InitAppVerify(void *payload)
{
    STATUS status = OK;
    IENG_PL_INIT_IVG *pl = (IENG_PL_INIT_IVG *)payload;
    UBYTE temp_Urlbuffer[MAX_URL_LENGTH + 1] = { 0 };
    IENG_ENTRY_DBG((" IEngineEvent_InitAppVerify "));

    if (pl != NULL)
    {
        /* Unload and release resources for any previous hashfile */
        status = APIUnloadHashfile();
        status = APIMemoryRequest(&f_hashfileTag, NO_DISCARD, sizeof(NDS_HASHFILE));

        if (status == OK)
        {
            NDS_HASHFILE *hashfile;

            /* Lock memory for the config object data */
            status = APIMemoryLock(f_hashfileTag, (void **)&hashfile);
            if (status == OK)
            {
                UBYTE *szStartUrl;

                /* Lock memory for the start trigger URL string */
                status = APIMemoryLock(pl->startUrlTag, (void **)&szStartUrl);
                if (status == OK)
                {
                    /* Initialise all config object data */
                    memset(hashfile, 0, sizeof(NDS_HASHFILE));

                    /* Resolve the relative config object file URL against the start trigger URL */
                    APIResolveURL((UBYTE *)IVG_HASHFILE_URL, szStartUrl, temp_Urlbuffer);

                    /* Allocate memory for storing the absolute config object file URL */

                    status = APIMemoryRequest(&hashfile->szUrlTag, NO_DISCARD, strlen((char *)temp_Urlbuffer) + 1);

                    if (status == OK)
                    {
                        UBYTE *szUrl;

                        /* Lock memory for the absolute config object file URL */
                        status = APIMemoryLock(hashfile->szUrlTag, (void **)&szUrl);
                        if (status == OK)
                        {
                            /* Copy the absolute hashfile   URL */
                            strcpy((char *)szUrl, (char *)temp_Urlbuffer);

                            /* Unlock the absolute  hashfile URL for use later */
                            APIMemoryUnlock(hashfile->szUrlTag);

                            /* Request the config object file */
                            status = OpenHashfileObjectRequest(temp_Urlbuffer, &f_hashfileRequestTag);
                        }
                        /* Free memory for the absolute co URL if a problem occurred */
                        if (status != OK)
                        {
                            APIMemoryRelease(&hashfile->szUrlTag);
                        }
                    }
                }
                /* Unlock memory for the config object data */
                APIMemoryUnlock(f_hashfileTag);
            }
        }
        /* Free memory for the start URL trigger */
        APIMemoryRelease(&pl->startUrlTag);
    }
    IENG_DBG((" IEngineEvent_InitAppVerify => returning (%d)\n", status));
    IENG_EXIT_DBG((" IEngineEvent_InitAppVerify "));
}


/*****************************************************************************
*
* Function Name : APIUnloadHashfile
* Description   : releases memory for previously loaded hashfile data.
*                 This will also cancel update notifications and free memory
*                 for any stored hashfile URL.
*
* Arguments     : None
*
*****************************************************************************/
STATUS APIUnloadHashfile()
{
    STATUS status = OK;
    /* If we have currently stored hashfile data */
    IENG_ENTRY_DBG((" APIUnloadHashfile "));
    if (f_hashfileTag != NULL)
    {
        NDS_HASHFILE *hashfile;
         APPFILE_DATA *temp = NULL;

        /* Lock memory for the config object data */
        status = APIMemoryLock(f_hashfileTag, (void **)&hashfile);
        /* If we have a copy of config object file data */
        if (hashfile->dataTag != NULL)
        {
            /* Free memory for the config object data */
            APIMemoryRelease(&hashfile->dataTag);
        }


        /* Stop monitoring updates for the config object */
        if (hashfile->flags & IVG_HASH_FILE_UPDATE_NOTIFY_REQUESTED_MASK)
        {
            OFSRequestStopMonitoringObject(f_hashfileUpdateTag);
            f_hashfileUpdateTag = 0;
            hashfile->flags &= ~IVG_HASH_FILE_UPDATE_NOTIFY_REQUESTED_MASK;


            IENG_DBG((" APIUnloadHashfile => Stopping monitoring config object updates (0x%x)\n", f_hashfileUpdateTag));
         }

       /* Free memory for the stored config object file URL */
       if (hashfile->szUrlTag != NULL)
        {
            APIMemoryRelease(&hashfile->szUrlTag);
        }

        /* Close any active config object file request */
        CloseHashfileObjectRequest(&f_hashfileRequestTag);


        while (f_appfile_data != NULL)
        {

            temp = f_appfile_data->next;

		    if(f_appfile_data->filename != NULL)
		    {
            	IENG_FREE(f_appfile_data->filename);
            	f_appfile_data->filename = NULL;
			}
			if(f_appfile_data->digest_value != NULL)
			{
            	IENG_FREE(f_appfile_data->digest_value);
            	f_appfile_data->digest_value = NULL;
			}
            IENG_FREE(f_appfile_data);
            f_appfile_data = temp;

        }

        f_hashfile_data.app_data = NULL;

        if(f_hashfile_data.certificate != NULL)
        {
            IENG_FREE(f_hashfile_data.certificate);
            f_hashfile_data.certificate = NULL;
        }

        if(f_hashfile_data.signature != NULL)
        {
            IENG_FREE(f_hashfile_data.signature);
            f_hashfile_data.signature = NULL;
        }
		f_hashfile_data.application_id = 0;
		f_hashfile_data.provider_id    = 0;
         /* UnLock memory for the config object data */
        APIMemoryUnlock(f_hashfileTag);
        /* Free memory for the Hashfile object data */
        APIMemoryRelease(&f_hashfileTag);

        f_hashfileTag = NULL;
  }
  f_hashfile_status = HASHFILE_NOT_ACQUIRED;
  IENG_DBG((" APIUnloadHashfile => returning (%d)\n", status));
  IENG_EXIT_DBG((" APIUnloadHashfile "));
  return status;
}



/* This function allocates memory for the hashfile data, retrieves the data and passes it to function
* ValidateHashFile. If the hashfile is updated successfully it requests for updates to the hashfile url. */
STATUS APPSIGN_ProcessHashfileAcquired(PL_OFS_OBJECT_ACQUIRED *pl)
{
    STATUS status = APPSIGN_HASHFILE_TAG_ERR;
    IENG_ENTRY_DBG((" APPSIGN_ProcessHashfileAcquired "));
    if (pl->object_tag == f_hashfileRequestTag)
    {
        if (pl->object_size != 0)
        {
            /* If we have stored config object data */
            if (f_hashfileTag != NULL)
            {
                NDS_HASHFILE *hashfile = NULL;
				IENG_DBG((" APPSIGN_ProcessHashfileAcquired => we have some stored config object data\n"));

                /* Lock memory for config object data */
                status = APIMemoryLock(f_hashfileTag, (void **)&hashfile);
                if (status == OK)
                {
                    /* Attach the config object file data */
                    /* copy the hashfile data and release the memory */

                    /* If we already have a copy of config object file data */
                    if (hashfile->dataTag != NULL)
                    {

                       /* Free memory for the config object data */
                       APIMemoryRelease(&hashfile->dataTag);
                    }

                    /* Allocate memory for storing the supplied hashfile data */
                    status = APIMemoryRequest(&hashfile->dataTag, NO_DISCARD, (size_t)pl->object_size);

                    if (status == OK)
                    {
                        UBYTE *hashfile_data = NULL;

                        /* Lock memory for the config object file data. This will need to remain
                           locked for the duration that the data is attached to the iVerifier. */
                         status = APIMemoryLock(hashfile->dataTag, (void **)&hashfile_data);
                         if (status == OK)
                         {
                            /* Take a copy of the config object file data */
                            memcpy(hashfile_data, pl->obj_ptr, (size_t)(pl->object_size));

                            /* Validate FS Certificate */
                            status = ValidateHashFile(hashfile_data,pl->object_size);
                            if(status == OK)
                            {
                            	RequestHashfileUpdates(hashfile);
							}
							APIMemoryUnlock(hashfile->dataTag);
                         }
                     }
                     else
                     {
                         IENG_DBG((" APPSIGN_ProcessHashfileAcquired => Failed to allocate memory for config object file data\n"));
                     }

                     /* Unlock memory for config object data for use later */
                     APIMemoryUnlock(f_hashfileTag);
                }

            }

         }
         /* Close the config object file request */
         IENG_DBG((" APPSIGN_ProcessHashfileAcquired => Close the config object file request\n"));
         CloseHashfileObjectRequest(&f_hashfileRequestTag);

    }
    IENG_DBG((" APPSIGN_ProcessHashfileAcquired => returning (%d)\n", status));
    IENG_EXIT_DBG((" APPSIGN_ProcessHashfileAcquired "));
    return status;
}


/* Request Middleware to start monitoring the hashfile */
static void RequestHashfileUpdates(NDS_HASHFILE *hashfile)
{

    STATUS status = ERROR;
    /* If update notifications have not yet been requested */
    IENG_ENTRY_DBG((" RequestHashfileUpdates "));
    if (!(hashfile->flags & IVG_HASH_FILE_UPDATE_NOTIFY_REQUESTED_MASK) && (hashfile->szUrlTag != NULL))
    {
        UBYTE *szUrl;

        /* Lock memory for the config object file URL */
        status = APIMemoryLock(hashfile->szUrlTag, (void **)&szUrl);

        if (status == OK)
        {
            /* Request update notifications from the OFS for this URL */
            IENG_DBG((" RequestHashfileUpdates => requesting monitoring for (0x%x)\n", szUrl));
            status = OFSRequestStartMonitoringObject(szUrl, &f_hashfileUpdateTag, IENGINE_EV_QUEUE);

            if (status == OK)
            {
                /* Flag that update notifications have been requested */
                hashfile->flags |= IVG_HASH_FILE_UPDATE_NOTIFY_REQUESTED_MASK;
                IENG_DBG((" Started monitoring config object updates (0x%08x)\n", f_hashfileUpdateTag));
            }
            else
            {
                IENG_DBG((" OFSRequestStartMonitoringObject failed status = %d\n", status));
            }
            /* Unlock memory for the config object file URL */
            APIMemoryUnlock(hashfile->szUrlTag);
        }
    }/***End Request Updates ***/
IENG_EXIT_DBG((" RequestHashfileUpdates "));
}


STATUS APPSIGN_HashfileObjectUpdated(PL_OFS_MONITORED_OBJECT_UPDATED *pl)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG((" APPSIGN_HashfileObjectUpdated "));
    if (pl->tag == f_hashfileUpdateTag)
    {
        /* If we have stored config object data */
        if (f_hashfileTag != NULL)
        {
            NDS_HASHFILE *hashfile;

            /* Lock memory for the config object data */
            STATUS status = APIMemoryLock(f_hashfileTag, (void **)&hashfile);
            if (status == OK)
            {
                if (hashfile->szUrlTag != NULL)
                {
                    UBYTE *szUrl;

                    /* Lock memory for the config object file URL string */
                    status = APIMemoryLock(hashfile->szUrlTag, (void **)&szUrl);

                    if (status == OK)
                    {
                        /* Open a new config object file request */
                        OpenHashfileObjectRequest(szUrl, &f_hashfileRequestTag);

                        /* Unlock memory for the config object file URL string */
                        APIMemoryUnlock(hashfile->szUrlTag);
                    }
                }
                /* Unlock memory for the config object data */
                APIMemoryUnlock(f_hashfileTag);
            }
        }
        rc = OK;

    }
    IENG_DBG((" APPSIGN_HashfileObjectUpdated => returning (%d)\n", rc));
    IENG_EXIT_DBG((" APPSIGN_HashfileObjectUpdated "));
        return rc;

}



/*****************************************************************************
*
* Function Name : ValidateHashFile
* Description   : Extract Hashfile FS certificate and RSA signature
*                 and validate it with Verifier. Send a corresponding notification
*                 announcing the hashfile status
*
* Arguments     : IN: UBYTE * hashfile_data The hashfile data.
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/

static STATUS ValidateHashFile(UBYTE * hashfile, ULONG length)
{

    STATUS status = ERROR;

    ULONG data_len = 0;
    USHORT inbytes_processed = 0;
    UBYTE *new_signature = NULL;
    LEN_INFO tbs_len_info = {0};
    IENG_ENTRY_DBG((" ValidateHashFile "));

    memset(&f_hashfile_data, 0, sizeof(HASHFILE_DATA));


    /* Extract file count from first 2 bytes */
    status = ExtractDigestCount(hashfile, &inbytes_processed);

    if(status == OK)
    {
        /* Extract all information related to all files */
        status = ExtractFileData(hashfile, &inbytes_processed);

        if(status == OK)
        {
            status = ExtractApplicationID(hashfile,&inbytes_processed);

            if(status == OK)
            {
                status = ExtractProviderID(hashfile,&inbytes_processed);

                if(status == OK)
                {
                    status = ExtractFSCertificate(hashfile,&inbytes_processed);

                    if (status == OK)
                    {
                        memset(&f_x509,0,sizeof(X509));

                        status = X509_GetX509(f_hashfile_data.certificate,&f_x509,&tbs_len_info);

                        if (status == OK)
                        {
                            status = ExtractRSASignature(hashfile,&inbytes_processed);

                            if (status == OK)
                            {

                                /*validate certificate*/
                                data_len = tbs_len_info.tbs_cert_len + tbs_len_info.tbs_cert_header_len;
                                /*based on stuart mail as tbscertificate start from f_hashfile_data.certificate[4]*/

                                status = APICaCheckSwSignature(CA_SW_APPLICATION_TYPE3, &(f_hashfile_data.certificate[tbs_len_info.cert_header_len]), data_len ,f_x509.signature_bytes);

                                if (status == OK)
                                {
                                    status = CreatePublicKeyInVerifierFormat();

                                    if (status == OK)
                                    {

                                        new_signature = (UBYTE *) IENG_MALLOC(sizeof(UBYTE)*(f_hashfile_data.signature_len +1 ));

                                        if((new_signature != NULL )&& (f_hashfile_data.signature_len >0))
                                        {
                                            for(data_len=0;data_len<f_hashfile_data.signature_len;data_len++)
                                            {
                                                new_signature[data_len] = f_hashfile_data.signature[f_hashfile_data.signature_len -data_len -1];
                                            }
                                        }

                                        data_len = length - f_hashfile_data.signature_len -1;

                                        status = (STATUS)CheckAppSignature(hashfile, data_len, new_signature, f_hashfile_data.signature_len ,(NDS_BYTE *) (f_x509.public_key));

                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if(new_signature != NULL)
    {
        IENG_FREE(new_signature);
        new_signature = NULL;
    }
    if(f_x509.public_key != NULL)
    {
        IENG_FREE(f_x509.public_key);
        f_x509.public_key = NULL;
    }
    if(f_hashfile_data.signature != NULL)
    {
        IENG_FREE(f_hashfile_data.signature);
        f_hashfile_data.signature = NULL;
    }

    if (status == OK)
    {
        /* hashfile valid */
        f_hashfile_status = HASHFILE_VALID;
    }
    else
    {
        f_hashfile_status = HASHFILE_INVALID;

		#if defined(WIN32)
		/*CQ 482655 - [MHDK Sanity Testing] : MHDK simulator Applications are not loading */
		PrintErrorLine("Application Signing Enabled, Invalid HASHFILE");
		#endif
    }
    /* post the Hashfile acquired notification to the application engines */
    status = PostHashFileStatusNotification();
    IENG_DBG((" ValidateHashFile => returning (%d)\n", status));
    IENG_EXIT_DBG((" ValidateHashFile "));
	
    return status;

}
/*
_______________________________________________________________________
|   |   |   |
|   |   |
|___|___|__________________________________________________________________

*/
/*This calculation is based on stuart mail & verifier expect the public key in this format only*/
static STATUS CreatePublicKeyInVerifierFormat()
{

    STATUS status = ERROR;

    USHORT i =0;
    USHORT mod_len = 0; /*modulus length of public key*/
    USHORT exp_len = 0; /*exponent length of public key*/
    USHORT  mod_start_byte =0;
    USHORT  exp_start_byte = 0;
    UBYTE *key =  NULL;
    IENG_ENTRY_DBG((" CreatePublicKeyInVerifierFormat "));

    if(f_x509.public_key != NULL)
    {
        key =(UBYTE *) IENG_MALLOC((size_t)(sizeof(UBYTE)*f_x509.pub_key_len));
        if(key == NULL)
        {
            return ERROR;
        }

        for(i =0; i< f_x509.pub_key_len ; i++)
        {
         key[i] =  f_x509.public_key[i];
        }

        i=0;
        while(i<f_x509.pub_key_len)
        {
            /*search for modulous tag 02 is mod_tag in public key*/
            if(key[i] == 0x02 )
            {
              i++;
              /*calculating modulous length*/
              if(key[i] == 0x81)
              {

                  mod_len = (USHORT)key[i+1];
                  i+=2;
              }
              else
              {
                  mod_len = (USHORT)((key[i +1]<<8) | key[i +2]);
                  i+=3;

              }
              break;
            }
            i++;
        }

        if(mod_len != 0)
        {
            exp_len = key[mod_len + 6 + 2];
            exp_start_byte = mod_len + 6 + 3;

            if( key[i] == 0x00)
            {
              mod_start_byte = i+1;
            }
            else
            {
              mod_start_byte = i;
            }

             /*version of public key & fixed */
            f_x509.public_key[0] = (UBYTE)0x10;

            if(mod_len >0x80)
            {
                mod_len--;
            }
            if(mod_len >0x80)
            {
                status = ERROR;
            }
            else
            {
                status = OK;
            }
            f_x509.public_key[1] = (UBYTE)(mod_len>>8); /*modulus lenght first byte*/
            f_x509.public_key[2] = (UBYTE)mod_len;
            f_x509.public_key[3] = (UBYTE)(exp_len >> 8); /*exponent length first byte*/
            f_x509.public_key[4] = (UBYTE)exp_len;
            /*copying modulus */
            for(i =0;i<mod_len;i++)
            {
                f_x509.public_key[  5 + i] = key[mod_start_byte +mod_len - i -1];
            }
            /*copying exponenet*/
            for(i =0;i<exp_len ;i++)
            {

                f_x509.public_key[ 5 + mod_len + i]= key[exp_start_byte + exp_len -i -1];


            }


        }
   }
   if(key != NULL)
   {
        IENG_FREE(key);
   }
   IENG_DBG((" CreatePublicKeyInVerifierFormat => returning (%d)\n", status));
   IENG_EXIT_DBG((" CreatePublicKeyInVerifierFormat "));
   return status;

}




static STATUS PostHashFileStatusNotification()
{

    STATUS rc = ERROR;
    PL_HASHFILE_STATUS_NOTIFICATION pl = { 0};
    IENG_ENTRY_DBG((" PostHashFileStatusNotification "));

    pl.szURL = (UBYTE *)&(g_iengineStartURL[0]);
    APIStrLen((const UBYTE *)&(g_iengineStartURL[0]), &(pl.url_len));

    pl.hashfile_status = f_hashfile_status;

    rc = OSQEasyPost(&pl,
                        sizeof(pl),
                        APP_EV_QUEUE,
                        OSGetTaskID(),
                        APP_TASK,
                        EV_IENG_HASHFILE_STATUS);
    IENG_DBG((" PostHashFileStatusNotification => returning (%d)\n", rc));
    IENG_EXIT_DBG((" PostHashFileStatusNotification "));
    return rc;
}

static STATUS ExtractDigestCount(UBYTE *hashfile, USHORT *inbytes_processed)
{
    STATUS status = OK;
    IENG_ENTRY_DBG((" ExtractDigestCount "));
    if ((hashfile != NULL) && (inbytes_processed != NULL))
    {
        status = RetrieveShort(hashfile,&f_hashfile_data.digest_count, inbytes_processed);

    }
    else
    {
        status = ERROR;
    }
    IENG_DBG((" ExtractDigestCount => returning (%d)\n", status));
    IENG_EXIT_DBG((" ExtractDigestCount "));
    return status;
}

static STATUS ExtractFileData(UBYTE *hashfile, USHORT *inbytes_processed)
{
    STATUS status = APPSIGN_HASHFILE_PARS_ERROR;
    USHORT   i = 0;
    APPFILE_DATA *appfile_data = NULL;
    IENG_ENTRY_DBG((" ExtractFileData "));

    if ((hashfile != NULL) && (inbytes_processed != NULL))
    {
        if (f_appfile_data != NULL)
        {
            IENG_FREE(f_appfile_data);

        }
        if (f_hashfile_data.digest_count > 0)
        {
            appfile_data = (APPFILE_DATA *) IENG_MALLOC(sizeof(APPFILE_DATA));

 /* TODO  Need to improve list flow and the global variable reset */
            if (appfile_data)
            {
                memset(appfile_data, 0, sizeof(APPFILE_DATA));

                status = BuildAppFileDataFromHashfile(appfile_data, hashfile, inbytes_processed);

                if (status == OK)
                {
                    appfile_data->next = NULL;
                    f_appfile_data = appfile_data;
                    f_hashfile_data.app_data = f_appfile_data;
                }
                else
                {
                    IENG_FREE(appfile_data);
                    appfile_data = NULL;
                    f_appfile_data = appfile_data;
                    f_hashfile_data.app_data = f_appfile_data;

                }
                /* continue for remaining files */
                    for (i = 0; i < (f_hashfile_data.digest_count - 1); i++)
                    {
                        appfile_data->next = (APPFILE_DATA *) IENG_MALLOC(sizeof(APPFILE_DATA));
                        if (appfile_data->next)
                        {
                            appfile_data = appfile_data->next;
                            memset(appfile_data, 0, sizeof(APPFILE_DATA));
                            appfile_data->next = NULL;

                            status = BuildAppFileDataFromHashfile(appfile_data, hashfile, inbytes_processed);
                            if (status != OK)
                            {
                                break;
                            }

                        }

                    }/* end for */

            }/* end if (appfile_data)*/
        }/* end if digest count  > 0 ) */
        else if(f_hashfile_data.digest_count == 0)
        {
           /**inbytes_processed +=5; supose to delete once MAST tool will fix this line*/
           status = OK;
        }
    }/* end if ((hashfile != NULL) && (inbytes_processed != NULL))*/
    IENG_DBG((" ExtractFileData => returning (%d)\n", status));

    IENG_EXIT_DBG((" ExtractFileData "));

    return status;

}

static STATUS BuildAppFileDataFromHashfile(APPFILE_DATA *appfile_data, UBYTE *hashfile, USHORT *inbytes_processed)
{
    STATUS status = APPSIGN_HASHFILE_PARS_ERROR;
    USHORT i = 0;
    IENG_ENTRY_DBG((" BuildAppFileDataFromHashfile "));
    if (appfile_data == NULL || hashfile == NULL || inbytes_processed == NULL)
    {
        return status;
    }

    /* Retrieve Digest Type */
    status = RetrieveByte(hashfile, &(appfile_data->digest_type), inbytes_processed);

    if (status == OK)
    {
        if (appfile_data->digest_type == DIGEST_TYPE_SHA1)
        {
            appfile_data->digest_length = SHA1_DIGEST_LENGTH;
        }
        /* Retrieve Name count */
        status = RetrieveShort(hashfile, &(appfile_data->name_count), inbytes_processed);
        if (status == OK)
        {
            /* Retrieve file name and length */
            status = RetrieveByte(hashfile, &(appfile_data->name_len), inbytes_processed);
            if (status == OK)
            {
                UBYTE *file_name = NULL;
                file_name = (UBYTE *)IENG_MALLOC(appfile_data->name_len + 1);
                if (file_name)
                {
                    for (i = 0; i < appfile_data->name_len;i++)
                    {
                        status = RetrieveByte(hashfile,&file_name[i], inbytes_processed);

                        if (status != OK)
                        {
                            break;
                        }
                    }
                     file_name[i] = '\0';
                    appfile_data->filename = file_name;


                }
                if (status == OK)
                {
                    /* extract digest bytes - at present catering only to SHA1 */
                    if (appfile_data->digest_type == DIGEST_TYPE_SHA1)
                    {
                        UBYTE *digest_byte = NULL;
                        digest_byte = (UBYTE *)IENG_MALLOC(SHA1_DIGEST_LENGTH + 1);
                        if (digest_byte)
                        {
                            for (i = 0; i < SHA1_DIGEST_LENGTH;i++)
                            {
                                status = RetrieveByte(hashfile, &digest_byte[i], inbytes_processed);
                                if (status != OK)
                                {
                                    break;
                                }
                            }
                        }
                        if (status == OK)
                        {
                             digest_byte[i] = '\0';
                            appfile_data->digest_value = digest_byte;
                        }
                    }

                }

            }
        }/* Retrive file name, len and digest value */

    }
    IENG_DBG((" BuildAppFileDataFromHashfile => returning (%d)\n", status));
    IENG_EXIT_DBG((" BuildAppFileDataFromHashfile "));

    return status;
}


static STATUS ExtractApplicationID(UBYTE *hashfile, USHORT *inbytes_processed)
{
    return  RetrieveLong(hashfile,&(f_hashfile_data.application_id), inbytes_processed);
}

static STATUS ExtractProviderID(UBYTE *hashfile,USHORT *inbytes_processed)
{
    return RetrieveLong(hashfile,&(f_hashfile_data.provider_id), inbytes_processed);
}

static STATUS ExtractCertificateLength(UBYTE *hashfile,USHORT *inbytes_processed)
{
    return RetrieveShort(hashfile,&(f_hashfile_data.cert_len), inbytes_processed);
}

static STATUS ExtractSignatureLength(UBYTE *hashfile,USHORT *inbytes_processed)
{
    return RetrieveByte(hashfile,&(f_hashfile_data.signature_len), inbytes_processed);
}

static STATUS ExtractFSCertificate(UBYTE *hashfile,USHORT *inbytes_processed)
{
    STATUS status = OK;
    USHORT i = 0;
    IENG_ENTRY_DBG((" ExtractFSCertificate "));
    status = ExtractCertificateLength(hashfile, inbytes_processed);
    if (status == OK)
    {
        f_hashfile_data.certificate = (UBYTE *) IENG_MALLOC(sizeof(UBYTE) * f_hashfile_data.cert_len);
        if (f_hashfile_data.certificate)
        {
            memset(f_hashfile_data.certificate, 0, f_hashfile_data.cert_len);
            for (i = 0; i  < f_hashfile_data.cert_len; i++)
            {
                status = RetrieveByte(hashfile, &(f_hashfile_data.certificate[i]), inbytes_processed);
                if (status != OK)
                {
                    break;
                }
            }
        }



    }
    IENG_DBG((" ExtractFSCertificate => returning (%d)\n", status));
    IENG_EXIT_DBG((" ExtractFSCertificate "));
    return status;
}


static STATUS ExtractRSASignature(UBYTE *hashfile,USHORT *inbytes_processed)
{
    STATUS status = OK;
    USHORT i = 0;
    IENG_ENTRY_DBG((" ExtractRSASignature "));
    status = ExtractSignatureLength(hashfile, inbytes_processed);
    if (status == OK)
    {
        f_hashfile_data.signature = (UBYTE *) IENG_MALLOC(sizeof(UBYTE) * f_hashfile_data.signature_len);
        if (f_hashfile_data.signature)
        {
            memset(f_hashfile_data.signature, 0, f_hashfile_data.signature_len);
            for (i = 0; i  < f_hashfile_data.signature_len; i++)
            {
                status = RetrieveByte(hashfile, &(f_hashfile_data.signature[i]), inbytes_processed);
                if (status != OK)
                {
                    break;
                }
            }
        }



    }
    IENG_DBG((" ExtractRSASignature => returning (%d)\n", status));
    IENG_EXIT_DBG((" ExtractRSASignature "));
    return status;
}



/****************************************************************************
UTIL functions to retrieve values from hashfile - can be transported to a util
module later
*****************************************************************************/
static STATUS RetrieveShort(UBYTE *buf, USHORT *out_val, USHORT *inbytes_processed)
{

    STATUS status = OK;

    USHORT nibbles_remaining = BYTES_IN_SHORT;
    UBYTE  mid_val = 0x00;
    *out_val = 0x0000;
    IENG_ENTRY_DBG((" RetrieveShort "));
    if ((buf != NULL) && (out_val != NULL) && (inbytes_processed != NULL))
    {
        while (nibbles_remaining)
        {
            nibbles_remaining--;
            mid_val = buf[*inbytes_processed];
            *out_val |= (unsigned short) (mid_val) << ((BITS_IN_BYTE) * nibbles_remaining);
            *inbytes_processed +=1 ;
        }
    }
    IENG_EXIT_DBG((" RetrieveShort "));
    return status;
}

static STATUS RetrieveLong(UBYTE *buf, ULONG *out_val, USHORT *inbytes_processed)
{
    USHORT  nibbles_remaining = BYTES_IN_LONG;
    UBYTE   mid_val = 0x00;
    STATUS  status = OK;
    IENG_ENTRY_DBG((" RetrieveLong "));

    *out_val = 0x00000000;
    if ((buf != NULL) && (out_val != NULL) && (inbytes_processed != NULL))
    {
        while (nibbles_remaining)
        {
            nibbles_remaining--;
            mid_val = buf[*inbytes_processed];
            *out_val |=  ((unsigned long)mid_val << ((BITS_IN_BYTE) * nibbles_remaining));
            *inbytes_processed +=1 ;
        }

    }
    else
    {
        status = ERROR;
    }
    IENG_EXIT_DBG((" RetrieveLong "));
    return status;
}

static STATUS RetrieveByte(UBYTE *buf, UBYTE *out_byte, USHORT *inbytes_processed)
{
    STATUS status = ERROR;
    IENG_ENTRY_DBG((" RetrieveByte "));
    *out_byte = 0x00;

    if ((buf != NULL) && (out_byte != NULL) && (inbytes_processed != NULL))
    {

        (*out_byte) = buf[(*inbytes_processed)];
        (*inbytes_processed) ++;

        status = OK;
    }
    IENG_EXIT_DBG((" RetrieveByte "));

    return status;
}
/****************************************************************/

/****************************************************************/
static BOOLEAN CheckFileName(UBYTE *file_name1, UBYTE * file_name2)
{
    int i,count,rem_prefix = 0;

    BOOLEAN nmatch = TRUE;
    UBYTE *tmp_file_name1 = NULL;
    UBYTE *tmp_file_name2 = NULL;
    ULONG len = (ULONG)strlen((void *)file_name1);
    IENG_ENTRY_DBG((" CheckFileName "));
    count =0;
    rem_prefix = getURLPrefixIndex(file_name1);
    for(i=0;i<(int)len;i++) /* Remove "dsmcc:/cid/" or "http://ip/"*/
    {
      if(file_name1[i] == '/')
      {
        count++;
        if(count==rem_prefix)
        {
          break;
        }
      }
    }

    tmp_file_name1 = file_name1 + (i+1);
    tmp_file_name2 = file_name2;
    i++;
    while(tmp_file_name1 && tmp_file_name2 )
    {

        if(*tmp_file_name1 != *tmp_file_name2 )
        {
            nmatch = FALSE;
            if(*tmp_file_name2 == '*')
            {
                if(tmp_file_name1 != (file_name1 + i+1))
                {
                  nmatch = TRUE;
                }
                else if(tmp_file_name2 == file_name2)
                {
                  nmatch = TRUE;
                }
                else
                {
                  nmatch = FALSE;
                }
                break;
            }
            else if(*tmp_file_name1 == '\\' && *tmp_file_name2 == '/')
            {
                tmp_file_name1++;
                tmp_file_name2++;

            }
            else
            {
                if(*tmp_file_name1 == '\0' || *tmp_file_name2 == '\0')
                {
                    nmatch = FALSE;
                    tmp_file_name1 =(UBYTE *) strstr((char *)file_name1,"htm");
                    if(tmp_file_name1 != NULL )
                    {
                        tmp_file_name2 = (UBYTE *)strstr((char *)file_name2,"htm");
                        if(tmp_file_name2 != NULL)
                        {
                            if((tmp_file_name1[3] == '\0' || tmp_file_name1[3] == 'l') && (tmp_file_name2[3] == '\0' || tmp_file_name2[3] == 'l'))
                            {
                               nmatch = TRUE;
                            }
                        }
                    }
                }
              break;
            }
        }
        else if(*tmp_file_name1 == '\0' || *tmp_file_name2 == '\0')
        {
            if(*tmp_file_name1 == '\0' && *tmp_file_name2 == '\0')
             {
                 nmatch = TRUE;

             }
            else
            {
                    nmatch = FALSE;

            }
            break;
        }
        else
        {
            tmp_file_name1++;
            tmp_file_name2++;

        }
    }


    IENG_DBG((" CheckFileName => returning (%d)\n", nmatch));
    IENG_EXIT_DBG((" CheckFileName "));

    return nmatch;

}


/****************************************************************/

/****************************************************************/

static BOOLEAN CheckDigest(APPFILE_DATA *appfile_data, UBYTE *file_data,ULONG len_data)
{
    BOOLEAN digest_match = FALSE;
    int i =0;
    UBYTE sha1digest[20] = { 0 };
    STATUS status = OK;
    IENG_ENTRY_DBG((" CheckDigest "));

    if (appfile_data->digest_type == 0)
    {
        /* no digest type supported */
        digest_match = TRUE;
    }

    if (appfile_data->digest_type == DIGEST_TYPE_SHA1)
    {
        /* SHA1 digest code: call verifier API to check SHA1 digest code */
        memset(sha1digest,'\0',20);
        status = CalculateSHAHash((NDS_BYTE *)file_data, (NDS_ULONG)len_data, (NDS_BYTE *)sha1digest,SHA_1);
        if (status == OK)
        {
           digest_match = TRUE;
            for(i=0;i<20;i++)
            {
                if(sha1digest[i] != appfile_data->digest_value[i])
                {
                    digest_match = FALSE;
                    break;
                }
             }

        }
        else
        {
                    IENG_DBG((" Error in calculation SHA hash Status: %d \n",status));
        }

    }
#if defined(WIN32)
    if(status == OK)
    {
        digest_match = TRUE;
    }
#endif
    IENG_DBG((" CheckDigest => digest_match = %d \n",digest_match));
    IENG_EXIT_DBG((" CheckDigest "));

    return digest_match;
}

/*****************************************************************************
*
* Function Name : APIGetAppId
* Description   : Sets the Application ID Descriptor for a given interactive
*                 application. This is called by ivg module when it finds a valid hashfile containing appID and providerID.
*                 This descriptor must be passed into a number of
*                 iVG Verifier interfaces and has the following format:
*
*                 Field              Length  Description
*                 -----              ------  -----------
*                 Descriptor Tag     1       0x09
*                 Descriptor Length  1       Length of descriptor data
*                 Application ID     4       Unique application ID
*                 Provider ID        4       Unique provider ID
*
* Arguments     : IN: appId - Pointer to a buffer to store the descriptor
*                 IN: url   - Pointer to a URL string for a source file
*                             belonging to the interactive application
* Modifies      :
* Returns       : OK if successful or ERROR otherwise
*
*****************************************************************************/
#if 0
/* We have exposed separate apis for application id and provider id*/
STATUS APIGetAppId(ULONG *applicationID, ULONG *providerID, UBYTE *szURL)
{
    UBYTE *szHashfileUrl;
    STATUS status = ERROR;
    UBYTE temp_Urlbuffer[MAX_URL_LENGTH + 1] = { 0 };

    NDS_HASHFILE *hashfile;

	if (f_hashfileTag != NULL)
    {
        /* Lock memory for the hashfile object data */
        status = APIMemoryLock(f_hashfileTag, (void **)&hashfile);

        if (status == OK)
        {
            /* Resolve the relative config object file URL against the start trigger URL */
            status |= APIResolveURL((UBYTE *)IVG_HASHFILE_URL, szURL, temp_Urlbuffer);
            /* Lock memory for the absolute config object file URL */
            status |= APIMemoryLock(hashfile->szUrlTag, (void **)&szHashfileUrl);
            if (status == OK)
            {
                if (!strcmp((void *)szHashfileUrl, (void *)temp_Urlbuffer))
                {

                    if (applicationID)
                    {
                        *applicationID = f_hashfile_data.application_id;
                    }
                    if (providerID)
                    {
                        *providerID = f_hashfile_data.provider_id;
                    }
                    status = OK;
                }
            }
            APIMemoryUnlock(hashfile->szUrlTag);
            APIMemoryUnlock(f_hashfileTag);
        }
    }
    return status;


}
#endif

/*****************************************************************************
*
* Function Name : OpenHashfileObjectRequest
* Description   : Opens a request for a config object file from the OFS.
*                 This config file can be either the NDS.hashfile or the iCO file
*
* Arguments     : IN: szUrl      - Pointer to a URL string that identifies
*                                  the config file. This must never be
*                                  set to NULL.
*                 IN: requestTag - Pointer to location to store the OFS tag
*                                  for a successful request. This must never
*                                  be set to NULL.
* Modifies      :
* Returns       : OK if successful
*
*****************************************************************************/
static STATUS OpenHashfileObjectRequest(UBYTE *szUrl, OBJ_TAG *requestTag)
{
    STATUS rc = ERROR;
    IENG_ENTRY_DBG((" OpenHashfileObjectRequest "));
    strcpy((void *)f_hashFile_Urlbuffer,(void *)szUrl);
    f_hashfile_status = HASHFILE_ACQUISITION_IN_PROGRESS;

    IENG_DBG((" Requesting hashfile object: \"0x%x\" (0x%x)\n", szUrl, *requestTag));
    rc = OFSOpen(szUrl, (UBYTE *)"r", 0, requestTag, IENGINE_EV_QUEUE);


    if(rc != OK)
    {
       f_hashfile_status = HASHFILE_NOT_ACQUIRED;
       /*PostHashFileStatusNotification();*/
    }
    IENG_DBG((" OpenHashfileObjectRequest => returning (%d)\n", rc));
    IENG_EXIT_DBG((" OpenHashfileObjectRequest "));
    return rc;
}

/*****************************************************************************
*
* Function Name : CloseHashfileObjectRequest
* Description   : Closes any open request for the config object file from the
*                 OFS.
*
* Arguments     :
* Modifies      : f_coRequestTag
* Returns       :
*
*****************************************************************************/
static void CloseHashfileObjectRequest(OBJ_TAG *request_tag)
{
    IENG_ENTRY_DBG((" CloseHashfileObjectRequest "));

    /* If we have an open OFS request for the config object file */
    if (*request_tag != 0)
    {
        IENG_DBG((" Closing config object request (0x%08x)\n", request_tag));

        /* Close the request and clear the request handle */
        OFSClose(*request_tag);
        *request_tag = (OBJ_TAG) 0;
    }
    IENG_EXIT_DBG((" CloseHashfileObjectRequest "));
}



STATUS APPSIGN_HashfileNotAccquired(PL_OFS_OBJECT_NOT_ACQUIRED *pl)
{
    STATUS status = ERROR;
    IENG_ENTRY_DBG((" APPSIGN_HashfileNotAccquired "));

	#if defined(WIN32)
	/*CQ 482655 - [MHDK Sanity Testing] : MHDK simulator Applications are not loading */
	PrintErrorLine("Application Signing Enabled, HASHFILE Not Acquired");
	#endif
    
	f_hashfile_status = HASHFILE_NOT_ACQUIRED;
    if (pl->object_tag == f_hashfileRequestTag)
    {

      CloseHashfileObjectRequest(&(pl->object_tag));
      f_hashfileRequestTag = 0;
      status = PostHashFileStatusNotification();
      status = OK;
    }
    IENG_DBG((" APPSIGN_HashfileNotAccquired => returning (%d)\n", status));
    IENG_EXIT_DBG((" APPSIGN_HashfileNotAccquired "));
    return status;

}

static void stripURLQueryString(UBYTE *fileURL)
{
    int i =0;
    IENG_ENTRY_DBG((" stripURLQueryString "));
    strcpy((char *)f_tempfileName,"\0" );
    while((fileURL != NULL ) && (i < MAX_URL_LENGTH))
    {
        if((fileURL[i] == '?' || fileURL[i] == '\0'))
        {
            break;
        }
        f_tempfileName[i] = fileURL[i];
        i++;
    }

    f_tempfileName[i] = '\0';
    IENG_EXIT_DBG((" stripURLQueryString "));
}

/*****************************************************************************
*
* Function Name : APIGetApplicationId
* Description   : This Api returns the  applicationId of current iApp
*
*
* Arguments     : ULONG *
*
*****************************************************************************/


BOOLEAN APIGetApplicationId(ULONG *appId)
{
    BOOLEAN ret = FALSE;
    IENG_ENTRY_DBG((" APIGetApplicationId "));
    if(appId != NULL)
    {
        *appId  = f_hashfile_data.application_id;
        ret = TRUE;

    }
    IENG_DBG((" APIGetApplicationId => appId = 0x%x => returning (%d)\n", appId, ret));
    IENG_EXIT_DBG((" APIGetApplicationId "));
   return ret;
}


/*****************************************************************************
*
* Function Name : APIGetProviderId
* Description   : This Api returns the  provider Id of current iApp
*
*
* Arguments     : ULONG *
*
*****************************************************************************/


BOOLEAN APIGetProviderId(ULONG *providerId)
{
    BOOLEAN ret = FALSE;
    IENG_ENTRY_DBG((" APIGetProviderId "));
    if(providerId != NULL)
    {
        *providerId  = f_hashfile_data.provider_id;
        ret = TRUE;

    }
    IENG_DBG((" APIGetProviderId => providerId = 0x%x => returning (%d)\n", providerId, ret));
    IENG_EXIT_DBG((" APIGetProviderId "));
   return ret;
}


#else /* IVIDEOGUARD_SUPPORTED */

/* Keep the build machine happy */
static int ivg_dummy = 0;


#endif /* IVIDEOGAURD_SUPPORTED */

#endif/*FEATURE_APPLICATION_SIGNING*/

