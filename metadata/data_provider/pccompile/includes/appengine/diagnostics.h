/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  System Diagnostics								  *
*  File Name		   :  Diagnostics.h 									  *
*  Author			   :  Ramaraj Bijur 									  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with System Diagnostics 		  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.3  $$Author:   surendras  $$Date:   Nov 08 2006 16:21:30  $ *
*																			  *
******************************************************************************/

#ifndef _DIAGNOSTICS_H_
#define _DIAGNOSTICS_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define MAX_CA_DIAG_CHARACTERS		(25)
#define MAX_CA_DIAG_STRING_LENGTH	(512)
#define VERSION_ID_STRING_LENGTH	(32)
#define VERSION_ID_COMPONENT_COUNT	(6)
#define VERSION_STRING_SIZE 		(128) /* The string returned by rcsID */
#define MAX_STB_PROP_DATA_LENGTH		(255)

/* Feature Id to get the diagnostic info from components,
 * these constant values are directly referring to DiagnosticsManager.java
 * constants related to debug diagnostcis feature id */
typedef enum _feature_id
{
    DIAG_FEATURE_ID_THUMBNAIL = 1,
    DIAG_FEATURE_ID_DISK,
    DIAG_FEATURE_ID_CAL,
    DIAG_FEATURE_ID_HTTP,
    DIAG_FEATURE_ID_AMS,
    DIAG_FEATURE_ID_CATALOG
} DIAG_FEATURE_ID;

/* Component IDs used in DIAGNOSTICS_GetSoftwareDiagnostics */

typedef enum
{
    IENGINE = 1,        /* Component ID of iEngine Software Component */
    VMENGINE,           /* Component ID of VM Software Component */
    HTMLENGINE,         /* Component ID of HTML Engine Software Component */
    APPMGR,             /* Component ID of AppManager Software Component */
    APPLICATION,        /* Component ID of Application Software Component */
    CASM,               /* Component ID of CASM Software Component */
    APPENGINE,          /* Component ID of AppEngine Software Component */
    MIDDLEWARE,         /* Component ID of Core Software Component */
    RECVSOFTWARE,       /* Component ID of Reciever Software Component */
    HDI2CDISHIM,        /* Component ID of HDI2CDI SHIM Software Component */
    GRAPHICS,           /* Component ID of Graphics Software Component*/
    VERIFIER_GLUE,      /* Component ID of Verifier Glue Software Component*/
    XTV,                /* Component ID of XTV Software Component*/
    EPGENGINE,          /* Component ID of EPGEngine Software Component*/
    NETFRONT_BROWSER,    /* Component ID of NetFront Browser Software Component*/
    ACM                 /* Component ID of ACM Software Component*/

} DIAGNOSTICS_COMPONENT_TYPE;

/*
 * Structure denoting the version to be used for diagnostics data. e.g.
 * The middleware version, the application version and others.
 */
typedef struct
	_DIAGNOSTICS_VERSION
	{
		ULONG  date;							/* Release Date of the component	*/
		UBYTE  id[VERSION_ID_STRING_LENGTH];	/* Version of the component 		*/
	} DIAGNOSTICS_VERSION;


/* CA diagnostics data structure */
typedef struct
    _DIAGNOSTICS_CA
    {
        ULONG               cardID;                                         /* Smart card ID                            */
        ULONG               masterCardID;                                   /* Master Smart card ID                     */
        UBYTE               cardIDCheckdigit;                               /*Smart Card check digit                    */
        UBYTE               masterCardIDCheckdigit;                         /*Master Card check digit                   */
        USHORT              bouquetID;                                      /* bouquet ID                               */
        DIAGNOSTICS_VERSION cardVersion;                                    /* Smart card version                       */
        UBYTE               cardVersionString[VERSION_STRING_SIZE];         /* Smart card version in string format      */
        DIAGNOSTICS_VERSION CAVersion;                                      /* Version of VideoGuard                    */
        UBYTE               CAVersionString[VERSION_STRING_SIZE];           /* Unparsed Version String of VideoGuard    */
        UBYTE               CADiagnosticsData[MAX_CA_DIAG_STRING_LENGTH];   /* Diagnostics data related to VideoGuard   */
        UBYTE               cardAuthorised;                                 /* Card Authorisation Status                */
    } DIAGNOSTICS_CA;

/*
	Driver diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_DRIVER
	{
		UBYTE				driverVersionString[VERSION_STRING_SIZE];		/* Version of Driver					*/
		DIAGNOSTICS_VERSION driverVersion;									/* Unparsed version string of driver	*/
	} DIAGNOSTICS_DRIVER;


/*
	Hardware diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_HARDWARE
	{
		UBYTE manufacturerID;		/* Manufacturer ID of the STB	*/
		UBYTE STBModel; 			/* Model of the STB 			*/
		UBYTE hardwareID;			/* Hardware ID of the STB		*/
		UBYTE model_id_bl2;         /* model identification for second loader */
		USHORT software_version_id_bl2; /* second loader software version */
        UBYTE is_valid_bl2;          /* validity of second bootloader */
        UBYTE reserved;              /* reserved for future use */
		ULONG serialNumber; 		 /* Serial number of the STB 	*/
	} DIAGNOSTICS_HARDWARE;


/*
	Software diagnostics data structure
*/
typedef struct
	_DIAGNOSTICS_SOFTWARE
	{
		UBYTE				componentName[VERSION_STRING_SIZE]; 			/* Name of the Software Component.e.g iEngine, VM Engine, etc.		   */
		UBYTE				componentVersionByteArray[VERSION_STRING_SIZE]; /* Unparsed version string (rcsID) of the software component		   */
		UBYTE				componentVersionID[VERSION_STRING_SIZE];		/* Version of the software component								   */
		UBYTE				componentProcType[VERSION_STRING_SIZE]; 		/* Processor type for which the software component was built. e.g,etc  */
		UBYTE				componentBuildType[VERSION_STRING_SIZE];		/* Build Type of the software component , may be PRODUCT or DEBUG	   */
		ULONG				componentVersionDate;							/* Release Date of the software component							   */
	} DIAGNOSTICS_SOFTWARE;

/*
	Download error diagnostics data structure reprenting any error encountered during download.
	It is part of Download Diagnostics data structure.
*/
typedef struct
	_DOWNLOAD_ERROR
	{
		USHORT errorLevel;							/* Level of software download Error 			 */
		USHORT errorNumber; 						/* Number of software download Error			 */
		USHORT errorType;							/* Type of software download Error				 */
		USHORT errorCount;							/* Count of number of software download Errors	 */
		UBYTE  errorText[DLD_MAX_ERR_COMMENT+1];
	} DOWNLOAD_ERROR;


/*
	Software download diagnostics data structure.
*/
typedef struct
	_DIAGNOSTICS_SOFTWARE_DOWNLOAD
	{
		USHORT			downloadStatus; 		/* current download status			  */
		USHORT			percentageCompleted;	/* percentage of download completed   */
		ULONG			startTime;				/* start time of download			  */
		ULONG			endTime;				/* end time of download 			  */
		DOWNLOAD_ERROR	error;					/* Error encountered during download  */
	} DIAGNOSTICS_SOFTWARE_DOWNLOAD;

typedef struct
	_DIAGNOSTICS_MGR
	{
		ULONG	original_release_no;			/* Original release number for the STB	*/
	} DIAGNOSTICS_MGR;

typedef enum
    _CALLBACK_INFO
    {
        CB_INFO_TYPE_TIME,
        CB_INFO_TYPE_STATUS
    } CALLBACK_INFO;

typedef enum
    _SUB_TABLE_TYPE
    {
        SUB_TABLE_TYPE_NIT,
        SUB_TABLE_TYPE_BAT
    } SUB_TABLE_TYPE;

typedef union
	_MODEM_DIAGNOSTICS_INFO
	{
		ULONG	diag_info_long;		/* Modem Diagnostics information as Long value*/
		USHORT	diag_info_int; 		/* Modem Diagnostics information as integer value*/
	} MODEM_DIAGNOSTICS_INFO;


/*********************External Functions exposed*****************************/


/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetCADiagnostics						 */
/*																		 */
/* Description:  Get the CA Diagnostics Data							 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_CA*  OUT   CA Diagnostics data structure				 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetCADiagnostics (_out_ DIAGNOSTICS_CA* ca_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetDriverDiagnostics					 */
/*																		 */
/* Description:  Get the Driver Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_DRIVER*  OUT   Driver Diagnostics data structure		 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetDriverDiagnostics (_out_ DIAGNOSTICS_DRIVER* driver_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetHardwareDiagnostics				 */
/*																		 */
/* Description:  Get the Hardware Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_HARDWARE*  OUT	 Hardware Diagnostics data structure	 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetHardwareDiagnostics (
		_out_ DIAGNOSTICS_HARDWARE* hardware_diagnostics);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetSoftwareDiagnostics				 */
/*																		 */
/* Description:  Get the Software Diagnostics Data						 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_SOFTWARE*  OUT	 Software Diagnostics data structure	 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSoftwareDiagnostics (
		_out_ DIAGNOSTICS_SOFTWARE* software_diagnostics,
		_in_  DIAGNOSTICS_COMPONENT_TYPE component_id);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics		 */
/*																		 */
/* Description:  Get the Software Download Diagnostics Data 			 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_SOFTWARE_DOWNLOAD*	OUT 								 */
/*						Software Download Diagnostics data structure	 */
/* downloadSoftwareID IN - Type of software for which download info will */
/*                         be fetched                                    */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSoftwareDownloadDiagnostics (
		_out_ DIAGNOSTICS_SOFTWARE_DOWNLOAD* download_diagnostics, 
		_in_ UBYTE downloadSoftwareID);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTuningStatus                        */
/*                                                                       */
/* Description:  Get the Tuning Status of given tuner ID                 */
/*                                                                       */
/* Returns:  STATUS                                                      */
/*      OK     - If successful                                           */
/*      ERROR  - otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  TUNING_STATUS* - OUT   Tuning Status of the given tuner               */
/*************************************************************************/
STATUS
ENGAPIDiagnosticsGetTuningStatus (_in_ FRONTEND_TYPE front_end_type,_in_ DEVICE_NO tuner_id,
        _out_ TUNING_STATUS* tuning_status);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetOriginalReleaseNumber				 */
/*																		 */
/* Description:  Get the orig rel num									 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	DIAGNOSTICS_MGR*  OUT	Diagnostics Manager structure				 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetOriginalReleaseNumber (_out_ ULONG* releaseNum);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetAMSVersion				             */
/*																		 */
/* Description:  Get the AMS Version Number								 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	 UBYTE*  OUT	AMS version				                             */
/*************************************************************************/
#ifdef FEATURE_AMS
STATUS
    ENGAPIDiagnosticsGetAMSVersion (_out_ UBYTE* amsVersion);
#endif /* FEATURE_AMS */

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetBouquetName						 */
/*																		 */
/* Description:  Get Bouquet Name										 */
/*																		 */
/* Returns: 															 */
/*	 OK 		 If successful											 */
/*	 ERROR		 otherwise. 											 */
/*																		 */
/* Parameters:															 */
/*	UBYTE*	OUT   Bouquet_Name											 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetBouquetName(_in_ USHORT bouquet_id,
		_out_ UBYTE* Bouquet_Name,_in_ UBYTE max_size);

/*************************************************************************/
/* Function:	 ENGAPIDiagnosticsGetCaStbId							 */
/*																		 */
/* Description:  Gets the CA_STB_ID (Descriptor 0x53) from CASM.		 */
/*																		 */
/* Returns: 															 */
/*	OK 		 If successful												 */
/*	ERROR	 otherwise. 												 */
/*																		 */
/* Parameters:															 */
/*	UBYTE*	OUT   caStbId												 */
/*  ULONG*	OUT   num_valid_bytes										 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetCaStbId(_out_ UBYTE* caStbId,  _out_ ULONG* num_valid_bytes);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetCaChipId                            */
/*                                                                       */
/* Description:  Gets the CA_CHIP_ID from CASM.                          */
/*                                                                       */
/* Returns:                                                              */
/*  OK       If successful                                               */
/*  ERROR    otherwise.                                                  */
/*                                                                       */
/* Parameters:                                                           */
/*  UBYTE*  OUT   caChipId                                               */
/*  ULONG*  OUT   number_of_valid_bytes                                  */
/*************************************************************************/

STATUS
    ENGAPIDiagnosticsGetCaChipId(_out_ UBYTE* caChipID,_out_ ULONG* number_of_valid_bytes);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetCallbackInfo                        */
/*                                                                       */
/* Description:  Get Callback Diagnostics                                */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  BYTE IN   callback_info_type                                        */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetCallbackInfo(
        _in_ CALLBACK_INFO callback_info_type, _out_ ULONG* callback_info);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetNumberOfTSinTable                   */
/*                                                                       */
/* Description:  Get SI Diagnostics                                      */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  BYTE IN   Number of TS												 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetNumberOfTSinTable(
        _in_ SUB_TABLE_TYPE table_type, _out_ USHORT* number_of_ts);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetTableVersion                        */
/*                                                                       */
/* Description:  Get sub table version 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*  BYTE 	IN	tabletype                                  				 */
/*	LOCATOR IN	evt_loc													 */
/*	UBYTE*	OUT version_number											 */
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetTableVersion(
		_in_ SUB_TABLE_TYPE  table_type, _in_ LOCATOR *evt_loc, _out_ UBYTE* version_number);

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetModemDiagnosticsInfo            	 */
/*                                                                       */
/* Description:  Get Modem Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*  USHORT 	IN	diagnostics info type                                  	 */
/*	MODEM_DIAGNOSTICS_INFO* OUT diag_info								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetModemDiagnosticsInfo(_in_ USHORT diag_info_type, _out_ MODEM_DIAGNOSTICS_INFO* diag_info);

/****************************************************************************/
/* Function:     ENGAPIDiagnosticsGetSTBProperty						            	 	*/
/*                                                                       									*/
/* Description:  Get STB Property data according to the property   						*/
/*                                                                       									*/
/* Returns:                                                              								*/
/*   OK          If successful                                           								*/
/*   ERROR       otherwise.                                              							*/
/*                                                                       									*/
/* Parameters:                                                 			 						*/
/*  _in_ UBYTE stb_property - property for which we need data                     	 		*/
/*  _out_ UBYTE *data - buffer to store data								 		*/
/*  _out_ ULONG *length -length of data copied										*/
/*************************************************************************/
STATUS
	ENGAPIDiagnosticsGetSTBProperty(_in_ int stb_property,_out_ UBYTE *data,_out_ ULONG *length);

#if ((defined FEATURE_GIRGIT_1_0) && (defined FEATURE_DU_TARGETING))
/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetDUDiagnostics                  	 */
/*                                                                       */
/* Description:  Get DU Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*	NVRAM_DU_DIAGNOSTICS* OUT nvram_du_diag								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetDUDiagnostics(_out_ NVRAM_DU_DIAGNOSTICS *nvram_du_diag);
#endif

#ifdef FEATURE_HDSUPPORT
/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetEDIDDiagnostics                  	 */
/*                                                                       */
/* Description:  Get EDID Diagnostics 	                                 */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                 			 */
/*	DIAGNOSTIC_PARAMETER* OUT diagnostic_parameter								 */
/*************************************************************************/
STATUS
    ENGAPIDiagnosticsGetEDIDDiagnostics(_out_ DIAGNOSTIC_PARAMETER* diagnostic_parameter);
#endif

/*************************************************************************/
/* Function:     ENGAPIDiagnosticsGetABRStreamingDiagnostics             */
/*                                                                       */
/* Description:  Get ABR Streaming Diagnostics                           */
/*                                                                       */
/* Returns:                                                              */
/*   OK          If successful                                           */
/*   ERROR       otherwise.                                              */
/*                                                                       */
/* Parameters:                                                           */
/*  CORE_ABR_DIAGNOSTIC_INFO* OUT abr_diagnostics                                          */
/*************************************************************************/
STATUS ENGAPIDiagnosticsGetABRStreamingDiagnostics(_out_ CORE_ABR_DIAGNOSTIC_INFO *abr_diagnostics);

#ifdef FEATURE_DRM_SUPPORT
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetDRMDiagnostics
 *
 *  Description : Get DRM ( Digital Rights Management ) Diagnostics.
 *
 *  Parameters  : _out_ DRM_DIAGNOSTIC_INFO *diagnostics
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetDRMDiagnostics( _out_ CADRM_DIAGNOSTIC_PARAMETER* diagnostic) ;
#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *  Function    :   ENGAPIDiagnosticsGetFeatureDiagnosticInfo
 *
 *  Description : Get Diagnostics info based on feature Id.
 *
 *  Parameters  : _in_out_ UBYTE  *diaginfo_buffer
 *                _in_ ULONG feature_id
 *                _in_ USHORT buffer_size
 *
 *  Returns     : STATUS- OK if successful, ERROR otherwise
 ****************************************************************************/
STATUS ENGAPIDiagnosticsGetFeatureDiagnosticInfo(_in_ ULONG feature_id, _in_out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size);
#endif
#endif /* _DIAGNOSTICS_H_ */

