/******************************************************************************
*			Copyright (c) 2008		 : NDS - News Digital Systems
*
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name 	   	:  MHC_ACM
*  Task/Module Name	    :  Data Source management for AppStore
*  File Name		   	:  manifest.h
*  Author			   	:  Sarathkumar S
*  Originated		   	:
*
*  Description		   	:  JSON manifest support
*
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/


#ifndef _MANIFEST_H_
#define _MANIFEST_H_

#ifdef FEATURE_APPSTORE


#define MANIFEST_2_0_PACKAGE_ID		"package-id"
#define MANIFEST_2_0_PACKAGE_VERSION 	"package-version"
#define MANIFEST_2_0_MANIFEST_VERSION 	"manifest-version"
#define MANIFEST_2_0_ICON 		"package-icon"
#define MANIFEST_2_0_USER_INTERFACE 	"user-interfaces"

#define USER_INTERFACE_2_0_ID 		"id"
#define USER_INTERFACE_2_0_ICON		"icon"
#define USER_INTERFACE_2_0_MIME_TYPE	"mime-type"
#define USER_INTERFACE_2_0_LAUNCH_URI	"launch-uri"
#define USER_INTERFACE_2_0_INTENT 		"intents"

#define WEB_INTENT_2_0_ACTION 		"action"
#define WEB_INTENT_2_0_TYPE 		"type"
#define WEB_INTENT_2_0_HREF 		"href"
#define WEB_INTENT_2_0_REGEXP 		"regexp"

/*De allocate a Manifest Structure*/
void Manifest_2_0_Delete(Manifest_2_0 *man);
/*Parse and create a Manifest structure from a JSON manifest file*/
STATUS Manifest_2_0_Parse(void *parent_json_node, Manifest_2_0 **manifest);
/*Get the serialized data size of a Manifest structure*/
USHORT Manifest_2_0_GetSerializedSize(Manifest_2_0 *man);
/*Deep Clone a Manifest structure*/
STATUS Manifest_2_0_Clone(Manifest_2_0 *parent, Manifest_2_0 **child);
/*Serialize a manifest structure into a buffer (for writing into LDS)*/
ULONG Manifest_2_0_Serialize(Manifest_2_0 *man, UBYTE* buffer);
/*Create a manifest structure from deserialized data such as LDS*/
ULONG Manifest_2_0_DeSerialize(Manifest_2_0 **manifest, UBYTE* buffer);
#endif /*FEATURE_APPSTORE*/

#endif

