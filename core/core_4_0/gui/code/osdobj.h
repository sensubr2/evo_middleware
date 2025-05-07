/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:   TAYLORST  $$Date:   Jun 06 2000 11:55:06  $
*
******************************************************************************/

/* basic object */
#define OSDOBJ_STRUCT   \
    const OSDOBJCLASS *class;  \
    USHORT object_type;  \
    TAG next; \
    TAG area; \
    USHORT x,y; \
    USHORT height, width; \
    const OSDOBJFORMAT *format;\
    void *object_extension;     /* type of extension by ‘type’ */
    /* other parameters are included here in real definition */

/* List Object Extension */

typedef struct
{
    TAG list_control;
    TAG associate;
    STATUS (*Callback)(TAG obj, ULONG event, void *payload);
    UBYTE extra_data[LIST_EXTRA_DATA];
} OSDOBJLIST_EXT;

/* Total : 6 + LIST_EXTRA_DATA (16?  => 22)bytes */

/* Basic Class */

#define OSDOBJ_CLASS \
    STATUS (*Create)(const void *obj, TAG *tag);    \
    STATUS (*Draw)(TAG obj, enum DR_OPT option);    \
    STATUS (*Delete)(TAG obj);

/* macro that takes an object structure pointer and finds the object type */
/* masks to get the specfic object type */
#define OSDOBJSpecificType(obj) ((((OSDOBJ*)(obj))->object_type)&OSDOBJ_SPECIFIC)


/* use macros to build structures */
typedef struct
{
    OSDOBJ_CLASS
} OSDOBJCLASS;

typedef struct
{
    OSDOBJ_STRUCT
} OSDOBJ;

