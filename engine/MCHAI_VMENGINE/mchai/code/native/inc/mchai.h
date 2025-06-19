/*
   (c) Copyright 1999-2000  Hewlett-Packard Company. All rights reserved.

   The contents of this software are proprietary and confidential to 
   the Hewlett-Packard Company. Use of this information is to be in
   accordance with the terms of the license agreement you entered 
   into with Hewlett-Packard. Individuals having access to this
   software are responsible for maintaining the confidentiality of
   the content and for keeping the software secure when not in use.  
   Transfer to any party is strictly forbidden other than as expressly 
   permitted in writing by Hewlett-Packard Company.  Unauthorized 
   transfer to or possession by any unauthorized party may be a 
   criminal offense.
   
   HEWLETT-PACKARD MAKES NO WARRANTIES EITHER EXPRESS OR IMPLIED, 
   INCLUDING BUT NOT LIMITED TO THE IMPLIED WARRANTIES OF MERCHANTABILITY, 
   FITNESS FOR A PARTICULAR PURPOSE, OR NON-INFRINGEMENT. HEWLETT-PACKARD
   SHALL NOT BE LIABLE FOR ANY DAMAGES SUFFERED BY LICENSEE AS A RESULT 
   OF USING, MODIFYING OR DISTRIBUTING THIS SOFTWARE OR ITS DERIVATIVES.
   
                HEWLETT-PACKARD COMPANY
                3000 Hanover St.
                Palo Alto, CA  94304
*/


#ifndef __mchai_h__
#define __mchai_h__

#define EXTERN 

#include "vm_platf.h"

#define PUSH(v) *--opstack = (i32)(v)
#define SET_REF(gp, a) (*((a) + MCP_JAVASTACK_SIZE) = 1)
#define TOS_P() opstack
#define CLEAR_REF(gp, a) (*((a) + MCP_JAVASTACK_SIZE) = 0)
#define CLEAR_REF2(gp, a) (*((a) + MCP_JAVASTACK_SIZE) = 0, \
(*((a+1) + MCP_JAVASTACK_SIZE) = 0))
#ifdef ENABLE_LP64_SUPPORT
#define PTR_DIFF(p1, p2) (((uintptr_t)(p1) - (uintptr_t)(p2))/sizeof(*(p1)))
#else
#define PTR_DIFF(p1, p2) (((u32)(p1) - (u32)(p2))/sizeof(*(p1)))
#endif

enum{
    OUT_OF_MEMORY,
    ILLEGAL_ARRAY_INDEX
};

enum MCArchiveFlag {
	MC_FIRST_ARCHIVE,
	MC_NEXT_ARCHIVE
};

/* Added with reflection support */
#define OBJECT_TYPE_VOID                (0)
#define OBJECT_TYPE_BYTE                (1)
#define OBJECT_TYPE_CHARACTER           (2)
#define OBJECT_TYPE_BOOLEAN             (3)
#define OBJECT_TYPE_SHORT               (4)
#define OBJECT_TYPE_INTEGER             (5)
#define OBJECT_TYPE_LONG                (6)
#define OBJECT_TYPE_FLOAT               (7)
#define OBJECT_TYPE_DOUBLE              (8)
#define OBJECT_TYPE_OBJECT              (9)

typedef struct _CLASS_
{
    int clsid; /* Class ID of a class */
    int type;  /* Type of the class (e.g. OBJECT_TYPE_OBJECT, OBJECT_TYPE_BYTE etc) */
}CLASS;

/* 
	Main hook into MicroChai
*/
EXTERN i32 mchai_execute(void *class_data, char *main_class, void * app_globals);

/*
   Alternative VM hooks for initializing, executing and cleaning up.  
*/
EXTERN struct _globals *
mchai_init(void *class_data, char *main_class, i32 *pstatus,
           void *app_globals);
EXTERN i32
mchai_run(struct _globals *gp, i8 argc, u8 **argv);
EXTERN void
mchai_cleanup(struct _globals *gp);

/* JamesW (NDS), a public method to allow the VM to be shut down. Used by 
   App Manager when control must be returned to the iPG */
EXTERN void 
mchai_abort(void);

i16 VM_GetLastErrorCode(void);

u16 getArrayBaseType (struct _globals *gp, u16 clsid);


#ifdef MC_THREADING
void TriggerCheckTimerQueue(struct _globals *gp);
#endif
#undef EXTERN

#ifdef FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
extern i32 mchai_unfreeze(struct _globals *gp);
extern i32 mchai_freeze(struct _globals *gp);
#endif /*FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */

#endif

