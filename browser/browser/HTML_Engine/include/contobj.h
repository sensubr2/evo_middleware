/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Content object header file
*  File Name           :  contobj.h
*  Author              :  Steve Taylor
*  Originated          :  Peter Rogers
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.51  $$Author:   gibsonw  $$Date:   Feb 28 2005 16:10:24  $
*
******************************************************************************/

#ifndef _CONTOBJ_H
#define _CONTOBJ_H

#include "brow_cfg.h"

#define IS_WHITE_SPACE(c)   (( (c==' ') || (c=='\t') || (c=='\r') || (c=='\n') ) ? TRUE : FALSE)

typedef enum {
   CT_HTML, 
   CT_IMAGE_KNOWN_SIZE, 
   CT_IMAGE_UNKNOWN_SIZE, 
   CT_IMAGE_BUTTON, 
   CT_BG_IMAGE, 
   CT_JAVASCRIPT,
   CT_TABLE_IMAGE,
   CT_DOWNLOADEDFONT,
   CT_DOWNLOADEDPALETTE,
#ifdef JS_SOUNDCLIP_SUPPORTED
   CT_MPEG_AUDIO_CLIP,
#endif
   CT_CSS,
   CT_DOWNLOADED_HOURGLASS,
   CT_XML_DATA_FILE
} CONTENT_TYPE;

typedef struct content_obj_t
{    
    CONTENT_TYPE content_type;

    struct frame_t *frame;

    UBYTE *szSrc;

    ULONG size;
    OBJ_TAG object_tag;

    BOOLEAN data_available;
    BOOLEAN data_requested;
	BOOLEAN	retry_acquisition;	/* retry object acquisition - added by K.C 16/june/200 */
    UBYTE *data;
    UBYTE *data_ptr;
} CONTENT_OBJ;


#ifdef FEATURE_APPLICATION_SIGNING

/* Given bellow structure is use to store content object list if 
   it is from diff. security context.
*/
typedef struct content_obj_list_item_pending
{
    CONTENT_OBJ *content_obj;
	BOOLEAN     hash_file_requested;
	BOOLEAN     send_ofs_request;
    struct content_obj_list_item_pending *next;
} CONTENT_OBJ_LIST_ITEM_PENDING;

#endif /*End of FEATURE_APPLICATION_SIGNING*/




extern void SplitURL(UBYTE *szFullURL, URL_SCHEME_TYPE *url_scheme_type,
					 UBYTE **szScheme, UBYTE **szHostname, UBYTE **szPort, 
                     UBYTE **szPathname, UBYTE **szSearch, UBYTE **szHash);

extern CONTENT_OBJ *RequestContentObject(UBYTE *szFull_Name, CONTENT_TYPE content_type);
extern CONTENT_OBJ *AddContentObject(UBYTE *szFullName, CONTENT_TYPE content_type, OBJ_TAG object_tag);
extern void FreeContentObject(CONTENT_OBJ *obj);
extern BOOLEAN ContentObjectsPending(void);
extern BOOLEAN ContentObjTypePending(CONTENT_TYPE type);
extern STATUS RetryContentObject(void);
extern CONTENT_OBJ *PeekContentObject(OBJ_TAG ObjectTag);
extern CONTENT_OBJ *GetContentObject(OBJ_TAG ObjectTag);
extern void ClearAllPendingContentObjects(void);
extern STATUS FillContentObject(CONTENT_OBJ *obj, PL_OFS_OBJECT_ACQUIRED *pl);
extern BOOLEAN GetCharacter(struct frame_t *frame, UBYTE *c);
extern void ReturnCharacter(struct frame_t *frame, UBYTE c);
extern void WriteTempHTMLBuffer(struct frame_t *frame, UBYTE *temp_html);
extern void EatWhiteSpace(struct frame_t *frame);
extern void EatToEndTag(struct frame_t *frame);

extern void RequestPreloadObject(UBYTE *szURL);

extern UBYTE *URLDecodeString(const UBYTE *input, ULONG length);
extern ULONG GetURLEncodedLength(const UBYTE *szInput);
extern ULONG URLEncodeString(const UBYTE *szInput, UBYTE *output);

extern STATUS StartMonitoringObjUpdates(struct frame_t *frame);
extern STATUS StopMonitoringObjUpdates(struct frame_t *frame);
extern STATUS VerifyObjUpdateNotification(TAG tag, struct frame_t **frame);

extern void StringToLower(UBYTE *string);
extern BOOLEAN IsStringNumeric(UBYTE *szString);
extern BOOLEAN StringsEqualNoCaseMaxLen(const UBYTE *string1, const UBYTE *string2, size_t maxlen);

#ifdef FEATURE_APPLICATION_SIGNING

extern BOOLEAN IsNewVerificationRequestRequired(void);
extern void    sendNewHashFileRequest(void);
extern void    sendPendingContentObjectRequest(UBYTE *szURL);
extern void    ClearAllPendingContObjDiffSecurityContext(void);

#endif /*FEATURE_APPLICATION_SIGNING*/

#endif /* _CONTOBJ_H */
