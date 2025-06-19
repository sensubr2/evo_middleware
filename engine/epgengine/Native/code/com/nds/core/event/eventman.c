/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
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
*  File Name           :  EventMan.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.event.CoreEventManager native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   amits  $$Date:   Mar 05 2007 15:50:36  $
*
******************************************************************************/

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"


#include "mapkey.h"

#include "hdiusrio.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#ifndef FEATURE_STANDARD_JNI
#include "mchai.h"
#include "mch_intf.h"
#endif
#include "apigui.h"
#include "apicagen.h"
#include "apievent.h"
#include "apirtc.h"
#include "apidld.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appmgr.h"
#include "appmgrevent.h"

#include "natdata.h"
#include "nat.h"
#include "com_nds.h"
#include "nds_comm.h"
#include "applog.h"

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifndef WIN32
#include "appbase.h"
#include "nvram.h"
#include "apidld.h"
#include "system.h"
#endif /*WIN32*/
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
#include "nateventman.h"
#include "tv_core.h"
#include "appbase.h"
#include "storage.h"
#include "system.h"

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

static NatEnv * gEnv = NULL;
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_EVENT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef struct __KEY_EVENT_LISTENER__ {
    struct __KEY_EVENT_LISTENER__   *next;
    jobject                         handler;
    ULONG                           *keys;
    NAT_METHOD						methp;
    jsize                           numKeys;
    BOOLEAN                         toBeRemoved;
} KEY_EVENT_LISTENER;

/* Used for dynamically changing the SHIM key config */
typedef struct _JNI_KEY_CONFIG
{
    jint keyLatency;
    jint keyDuration;
} JNI_KEY_CONFIG;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_KEY_CONFIG* JNI_KEY_CONFIG_OBJREF;
#else
typedef jobject JNI_KEY_CONFIG_OBJREF;
#endif

static KEY_EVENT_LISTENER *fKeyListenerHead;

static STATUS gKeyHandlerRetStatus = STATUS_DEFER_DEFAULT;

#ifdef KEY_TRANSLATION_REQUIRED
static ULONG GetMappedKey(ULONG event);
#endif

/* CQ9100 : Provide semaphore protection for the key list. Cannot remove
   a key listener shilst handling a key event as the linked list will get
   screwed */
static BOOLEAN fInKeyHandler = FALSE;

static BOOLEAN fEventListenersToRemove = FALSE;

/* Ulive02210895:[EPGE]CLONE of 1952830: Support For Swipe Key Functionality */
/* Structure to hold the registered listeners */
typedef struct __GESTURE_EVENT_HANDLER__ {
    struct __GESTURE_EVENT_HANDLER__   *next;
    jobject                             handler;
    NAT_METHOD                          methp;
    BOOLEAN                             toBeRemoved;
} GESTURE_EVENT_HANDLER;

/* Defines the Gesture event type, should be mapped to java gesture event type */
typedef enum _JNI_GESTURE_EVENT_TYPE
{
    JNI_GESTURE_EVENT_TYPE_SWIPE = 0x01 /* swipe event */
} JNI_GESTURE_EVENT_TYPE;

static GESTURE_EVENT_HANDLER *fGestureEventHandlerHead;

static BOOLEAN fInGestureEventHandler = FALSE;

static BOOLEAN fGestureEventHandlersToRemove = FALSE;

NATEXPORT void NATCALL Java_com_nds_core_event_CoreEventManager_natAddListener(NatEnv *env, jclass thisClass, jobject listener, jintArray keys)
{
    int meth_index =0;
    NAT_CLASSREF clsp = NULL;
    KEY_EVENT_LISTENER  *kl;
    jsize num_keys;
    jint *javaKeyArray =NULL;
    USHORT              i;
    BOOLEAN             b_ValidKeyArray = FALSE;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natAddListener"));
    /* Add this listener to end of our linked list. Add at the end because we want any
       app registered listeners to be invoked AFTER the AWT listener registered by CoreMain
       so that apps can influence the routing of events. */
    kl = PDalloc(sizeof (KEY_EVENT_LISTENER));
    if (kl != NULL)
    {
        if (keys == 0)
        {
            EPGE_DBG(("core_event_CoreEventManager_natAddListener => promiscuous mode - recieve any key presses"));
            /* promiscuous mode - recieve any key presses */
            b_ValidKeyArray = TRUE;
            num_keys = 0;
            kl->keys = NULL;
        }
        else
        {
	     num_keys= NAT_GET_ARRAY_LEN(env, keys);
            kl->keys = PDalloc((u32)(sizeof (*kl->keys) * (u32)num_keys));
            if (kl->keys != NULL)
            {
                b_ValidKeyArray = TRUE;
            }
        }
        if (b_ValidKeyArray)
        {
		gEnv = env;
	    if(listener != (jobject)0)
	    {
	            clsp = NAT_GET_OBJCLASSREF(env,listener);
           }
            kl->handler = listener;
            kl->numKeys = num_keys;

	     if(clsp!= NULL)
	     {
#ifndef FEATURE_STANDARD_JNI
	         meth_index = clsp->first_method_index;
#endif
		     kl->methp = NAT_GET_METHOD(env, clsp, meth_index, "KeyPressed", "(III)V");
	     }
	     else
            {
		     kl->methp = NULL;
		     EPGE_DBG(("core_event_CoreEventManager_natAddListener => classref is NULL,so not able to set the callback method.."));
            }
            kl->next = NULL;
            kl->toBeRemoved = FALSE;
            if (num_keys > 0)
            {
            		javaKeyArray = NAT_GET_INTARRAY_ELEMENTS(env, keys);
            		if(javaKeyArray!=NULL)
            		{
                        for (i=0; i < num_keys; i++)
                        {
                             kl->keys[i] = javaKeyArray[i];
	            	    }
	            	    NAT_RELEASE_INTARRAY_ELEMENTS(env, keys, javaKeyArray);
            		}
	            	else
	            	{
	            		EPGE_ERROR_DBG(("core_event_CoreEventManager_natAddListener => javaKeyArray is NULL"));
	            		return; /* TO DO: check this */
                }
            }
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
#ifndef WIN32
				ENGAPISystemAddKeySubscription( kl->keys, num_keys);
#endif /*WIN32*/
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/

            if (fKeyListenerHead == NULL)
            {
                /* 1st element in list */
                fKeyListenerHead = kl;
            }
            else
            {
                /* add to existing list */
                KEY_EVENT_LISTENER *tmp = fKeyListenerHead;
                while (tmp->next != NULL)
                {
                    tmp = tmp->next;
                }
                tmp->next = kl;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("core_event_CoreEventManager_natAddListener => PDmalloc(kl->keys) failed"));
            /* PDmalloc(kl->keys) failed */
            PDfree(kl);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("core_event_CoreEventManager_natAddListener => PDalloc(sizeof (KEY_EVENT_LISTENER)) failed"));
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natAddListener"));
}

NATEXPORT void NATCALL Java_com_nds_core_event_CoreEventManager_natRemoveListener(NatEnv *env, jclass thisClass, jobject listener)
{
    KEY_EVENT_LISTENER  *kl;
    KEY_EVENT_LISTENER  *prev_kl = NULL;
    kl = fKeyListenerHead;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natRemoveListener"));
    /* CQ9100 : Firstly check that wer'e not currently handingling an event. Removing
       a handler from the list whilst the list is being traversed is not a good idea! */
    if (!fInKeyHandler)
    {
        EPGE_DBG(("core_event_CoreEventManager_natRemoveListener => keylist not in use :: removing listener"));
        /* List of key listeners not curtrently in use so drectly remove this listener
           from the list */
        while (kl != NULL)
        {
            if (kl->handler == listener)
            {
                if (kl == fKeyListenerHead)
                {
                    /* reset the head of the list */
                    fKeyListenerHead = kl->next;
                }
                else
                {
                    /* re-link the list around this node that will be removed */
                    prev_kl->next = kl->next;
                }
                if (kl->keys != NULL)
                {
                    PDfree(kl->keys);
                    kl->keys = NULL;
                }
                PDfree(kl);
                break;   /* from while */
            }
            prev_kl = kl;
            kl = kl->next;
        }
    }
    else
    {
        EPGE_DBG(("core_event_CoreEventManager_natRemoveListener => keylist in use :: marking listener for removal"));
        /* List is being used, so simply mark this listener for removal */
        while (kl != NULL)
        {
            if (kl->handler == listener)
            {
                kl->toBeRemoved = TRUE;
                /* Set the flag that is checked at the end of event processing to indicate
                   that there are listeners marked for removal */
                fEventListenersToRemove = TRUE;
            }
            kl = kl->next;
        }
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natRemoveListener"));
}

#ifdef ENABLE_DEBUG_DISPLAY_FREE_MEMORY
/* printFreeMemory code works for available memory < 3000 MB*/
void printFreeMemory()
{
#define MAX_NUM_10MB 300
#define MAX_NUM_1MB   30
#define MAX_NUM_10KB 103 // 1MB = 102.4 *10 KB
#define MAX_NUM_100B 103 // 10KB = 102.4 *100 Bytes

    UBYTE buffer[255]={8,7,0xfd,0,0,0,0,7,0};
    USHORT *ptr_10mb[MAX_NUM_10MB];
    USHORT *ptr_1mb[MAX_NUM_1MB];
    USHORT *ptr_10kb[MAX_NUM_10KB];
    USHORT *ptr_100b[MAX_NUM_100B];
    USHORT num_10mb = 0;
    USHORT num_1mb   = 0;
    USHORT num_10kb = 0;
    USHORT num_100b = 0;
    USHORT loop = 0;
    ULONG total_mem_free = 0;

    while (1)
    {
        // Allocating free memory 10MB on each time
        ptr_10mb[num_10mb] = (USHORT *)malloc(10*1024*1024); //10MB
        if (ptr_10mb[num_10mb] != NULL)
        {
            total_mem_free += 10*1024*1024;
            num_10mb++;
            if (MAX_NUM_10MB == num_10mb)
            {
                printf("Eventman.c %d>Warning!!!Reaches max %d MB slot \n", __LINE__, MAX_NUM_10MB);
                break;
            }
        }
        else
        {
            while (1)
            {
                // Allocating free memory 1MB on each time
                ptr_1mb[num_1mb] = (USHORT *)malloc(1*1024*1024); //1MB
                if (ptr_1mb[num_1mb] != NULL)
                {
                    total_mem_free += 1*1024*1024;
                    num_1mb++;
                    if (MAX_NUM_1MB == num_1mb)
                    {
                        printf("Eventman.c %d>Warning!!!Reaches max %d MB slot \n", __LINE__, MAX_NUM_1MB);
                        break;
                    }
                }
                else
                {
                    while (1)
                    {
                        // Allocating free memory 10KB on each time
                        ptr_10kb[num_10kb] = (USHORT *)malloc(10*1024); //10KB
                        if (ptr_10kb[num_10kb] != NULL)
                        {
                            total_mem_free += 10*1024;
                            num_10kb++;
                            if (MAX_NUM_10KB == num_10kb)
                            {
                                printf("Eventman.c %d>Warning!!!Reaches max %d 10KB slot \n", __LINE__, MAX_NUM_10KB);
                                break;
                            }
                        }
                        else
                        {
                            while (1)
                            {
                                // Allocating free memory 100 bytes on each time
                                ptr_100b[num_100b] = (USHORT *)malloc(100); //100 bytes
                                if (ptr_100b[num_100b] != NULL)
                                {
                                    total_mem_free += 100;
                                    num_100b++;
                                    if (MAX_NUM_100B == num_100b)
                                    {
                                        printf("Eventman.c %d>Warning!!!Reaches max %d 100bytes slot \n", __LINE__, MAX_NUM_100B);
                                        break;
                                    }
                                }
                                else
                                {
                                    break;
                                }
                            }
                            break;
                        }
                    }
                    break;
                }
            }
            break;
        }
    }

    // Free up all 10mb pointers
    for (loop=0; loop < num_10mb; loop++)
    {
        free(ptr_10mb[loop]);
    }

    // Free up all 1mb pointers
    for (loop=0; loop < num_1mb; loop++)
    {
        free(ptr_1mb[loop]);
    }

    // Free up all 10kb pointers
    for (loop=0; loop < num_10kb; loop++)
    {
        free(ptr_10kb[loop]);
    }

    // Free up all 100b pointers
    for (loop=0; loop< num_100b; loop++)
    {
        free(ptr_100b[loop]);
    }

    buffer[8] = sprintf(buffer+9, "Total Free Memory is %d.%d MB", total_mem_free/(1024*1024), total_mem_free%(1024*1024));
    buffer[1] += buffer[8];
    CaMsgHandleDisplayMsg(buffer[1]+2, buffer);
}
#endif

STATUS KeyHandler(ULONG event, void *payload)
{
    KEY_EVENT_LISTENER *kl = fKeyListenerHead;
    KEY_EVENT_LISTENER  *prev_kl = NULL;
    USHORT  i;
    BOOLEAN bProcessKeys = TRUE;
    STATUS  ret_status = STATUS_DEFER_DEFAULT;
    UBYTE   exitAction = EXIT_ACTION_OK;
    APPMGR_KEY_PAYLOAD *key_pld = NULL;
    ULONG *virtual_key_event_list = NULL;
    UBYTE key_event_count = 0;
    UBYTE loop = 0;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("KeyHandler"));

    EPGE_DBG(("KeyHandler => keyevent = 0x%x\n", event));
    #if defined(ENABLE_CMAF_LOGS)
    syslog(LOG_INFO, "epgengine eventman KeyHandler => keyevent = 0x%x\n", event);
    #endif

    switch (event)
    {
        case EV_IR_KEY_STANDBY:
        case EV_FP_KEY_STANDBY:

#if defined FEATURE_EPG_FREEZE_ON_ITV_TRANSITION
            /* CQ:270579
                Need to first handle the standby event in APPEngine default handler, before loading the EPG.*/
            APISetMarkerEvent(MARKER_EXIT_ITV_ON_STANDBY);
#elif ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            ExitJavaAppOnStandby();
#else
            APPMGRApplicationFinished(TRUE/* exit all interactive */);
#endif /* FEATURE_EPG_FREEZE_ON_ITV_TRANSITION */

            ret_status = STATUS_DEFER_DEFAULT;
            break;

        case EV_IR_KEYBOARD_KEY_CAPS:
            /* Must call APPMGR to inform it that caps lock is pressed */
            APPMGRCapsLockPressed();
            break;
        case EV_FP_KEY_MULTI:
            /* If MultiKey event occurs do nothing */
            ret_status = STATUS_DEFER_DEFAULT;
            break;

#ifdef ENABLE_DEBUG_DISPLAY_FREE_MEMORY
		case EV_IR_KEY_RED:
			printFreeMemory();
            /* If MultiKey event occurs do nothing */
            ret_status = STATUS_DEFER_DEFAULT;
            break;
#endif
            
        default:
            /* Traverse the list of key listeners */
            fInKeyHandler = TRUE;
            key_pld = (APPMGR_KEY_PAYLOAD*)payload;

            /* Translate Core4.0 Private key codes to Core3.1 Private key codes, If project requires */
            #ifdef KEY_TRANSLATION_REQUIRED
                event = GetMappedKey(event);
            #endif
            
            /* if project has defined the virtual keys for BLE pairing and connection assistance, 
               these keys are not required for iApp. Consume the keys when iApp is running. */
            status = CLIENT_GetVirtualKeyEventList(&virtual_key_event_list,&key_event_count);
            if(status == OK)
            {
                for(loop = 0; loop < key_event_count; loop++)
                {
                    if(virtual_key_event_list[loop] == event)
                    {
                        bProcessKeys = FALSE;
                        gKeyHandlerRetStatus = OK;
                        break;
                    }
                }
            }

            while ((kl != NULL) && bProcessKeys)
            {
                /* Each key listener can have a group of key events - or promiscuous mode (kl->keys==NULL) */
                if (kl->keys == NULL)
                {
                    EPGE_DBG(("KeyHandler => promiscuous mode"));
                    /* promiscuous mode */
                    if (!kl->toBeRemoved)
                    {
#ifndef FEATURE_STANDARD_JNI
                        exitAction =
#endif
                        CALL_VOID_METHOD_NPARAMS(gEnv,
                                                 kl->methp,
                                                 kl->handler,
                                                 0, /* refs_mask */
                                                 9, /* num_params */
                                                 (jint)event,
                                                 (jint)key_pld->last_report_time,
                                                 (jint)key_pld->report_time,
                                                 (jint)key_pld->state,
                                                 (jint)key_pld->input_source,
                                                 (jint)key_pld->total_repeat,
                                                 (jint)key_pld->repeat_pending,
                                                 (jint)key_pld->pressed_count,
                                                 (jboolean)key_pld->is_released);

                        switch (exitAction) {
                            case EXIT_ACTION_EXIT_APP:
                            case EXIT_ACTION_EXIT_ALL:
                                /* listener method called System.exit(0), therefore the method will not
                                   return and gKeyHandlerRetSTatus will not be set. Over-ride it here
                                   to indicate the key has been handled */
                                gKeyHandlerRetStatus = OK;
                                bProcessKeys = FALSE;
                                continue;
                            case EXIT_ACTION_OK:
                                /* Nothing to do - just continue round the loop of key listeners */
                                if(gKeyHandlerRetStatus == OK)
                                {
                                    bProcessKeys = FALSE;
                                }
                                break;
                            default:
                                /* Unknown or error exit code, so stop processing */
                                bProcessKeys = FALSE;
                                continue;
                        }
                    }
                }
                else
                {
                    for (i=0; (bProcessKeys) && (i < kl->numKeys); i++)
                    {
                        /* If the event is found in the list of events for this listener AND the
                           listener is not marked for removal then fire the event handler */
                        if ((kl->keys[i] == event) && (!kl->toBeRemoved))
                        {

#ifndef FEATURE_STANDARD_JNI
                        exitAction =
#endif
                        CALL_VOID_METHOD_NPARAMS(gEnv,
                                                 kl->methp,
                                                 kl->handler,
                                                 0, /* refs_mask */
                                                 9, /* num_params */
                                                 (jint)event,
                                                 (jint)key_pld->last_report_time,
                                                 (jint)key_pld->report_time,
                                                 (jint)key_pld->state,
                                                 (jint)key_pld->input_source,
                                                 (jint)key_pld->total_repeat,
                                                 (jint)key_pld->repeat_pending,
                                                 (jint)key_pld->pressed_count,
                                                 (jboolean)key_pld->is_released);
                            #if defined(ENABLE_CMAF_LOGS)
                            syslog(LOG_INFO, "epgengine eventman KeyHandler with exitAction[%d] ",exitAction);
                            #endif

                            switch (exitAction) {
                                case EXIT_ACTION_EXIT_APP:
                                case EXIT_ACTION_EXIT_ALL:
                                    /* listener method called System.exit(0), therefore the method will not
                                       return and gKeyHandlerRetSTatus will not be set. Over-ride it here
                                       to indicate the key has been handled */
                                    gKeyHandlerRetStatus = OK;
                                    bProcessKeys = FALSE;
                                    continue;
                                case EXIT_ACTION_OK:
                                    /* Nothing to do - just continue round the loop of key listeners */
                                    if(gKeyHandlerRetStatus == OK)
                                    {
                                        bProcessKeys = FALSE;
                                    }
                                    break;
                                default:
                                    /* Unknown or error exit code, so stop processing */
                                    bProcessKeys = FALSE;
                                    continue;
                            }
                        }
                    }
                }
                if (bProcessKeys)
                {
                    /* The VM (and hence the key listener linked-list might have been shut down
                      if the Java method called System.exit(). Check for this before dereferencing
                      a potentially duff pointer */
                    kl = kl->next;
                }
            }
            ret_status = gKeyHandlerRetStatus;
            gKeyHandlerRetStatus = STATUS_DEFER_DEFAULT;    /* revert to default state */
            /* Now clean up any event listeners that have been marked for removal whilst
               firing the listeners. */
            if (fEventListenersToRemove)
            {
                kl = fKeyListenerHead;
                while (kl != NULL)
                {
                    if (kl->toBeRemoved)
                    {
                        if (kl == fKeyListenerHead)
                        {
                            /* reset the head of the list */
                            fKeyListenerHead = kl->next;
                        }
                        else
                        {
                            /* re-link the list around this node that will be removed */
                            prev_kl->next = kl->next;
                        }
                        if (kl->keys != NULL)
                        {
                            PDfree(kl->keys);
                            kl->keys = NULL;
                        }
                        PDfree(kl);
                        break;   /* from while */
                    }
                    prev_kl = kl;
                    kl = kl->next;
                }
                fEventListenersToRemove = FALSE;
            }
            fInKeyHandler = FALSE;
#ifdef FEATURE_AUTO_STANDBY
            APPMGRInvokeOperation(APPMGR_CB_AUTOSTANDBY_ACTION_ON_KEY_PRESSED, NULL);
#endif /*FEATURE_AUTO_STANDBY*/

            break;
    }
    EPGE_EXIT_DBG(("KeyHandler"));
    return ret_status;
}

#ifdef KEY_TRANSLATION_REQUIRED
/**************************************************************************/
/* Function:     GetMappedKey                                             */
/*                                                                        */
/* Description:  Generate the translated(from Core4.0 to Core3.1)         */
/*               Private key Codes. It's desigened for legacy Application */
/* Returns:                                                               */
/*               ULONG new_key_code                                       */
/*                                                                        */
/* Parameters:                                                            */
/*               _in_ ULONG event                                         */
/**************************************************************************/
static
    ULONG GetMappedKey(ULONG event)
{
    ULONG new_key_code = 0;
    EPGE_ENTRY_DBG(("GetMappedKey"));

    switch(event)
    {
        case ENG_4X_EV_IR_KEY_PRIVATE_000:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_000;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_001:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_001;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_003:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_003;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_004:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_004;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_005:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_005;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_006:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_006;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_007:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_007;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_008:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_008;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_009:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_009;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_010:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_010;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_011:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_011;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_012:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_012;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_013:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_013;
        break;
        case ENG_4X_EV_IR_KEY_PRIVATE_014:
            new_key_code = ENG_3X_EV_IR_KEY_PRIVATE_014;
        break;
        default:
               new_key_code = event;
        break;
    }
    EPGE_DBG(("GetMappedKey => event = %ld, new_key_code = %ld", event, new_key_code));
    EPGE_EXIT_DBG(("GetMappedKey"));
    return new_key_code;
}
#endif

NATEXPORT void NATCALL Java_com_nds_core_event_CoreEventManager_natSetListenerReturnValue(NatEnv *env, jclass thisClass, jboolean ret)
{
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natSetListenerReturnValue"));
    /* This is some scary sh*t :-) As the java "callback" method that gets invoked by the
       keyHandler function above cannot return a value (it's got a void return type), the
       Java code calls this native method to set the return value. All we do is update a
       global that is used in KeyHandler to return the appropriate return status to the CORE.*/
    if (ret == (jboolean)1)
    {
        /* DO NOT cascade the event */
        gKeyHandlerRetStatus = OK;

        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "epgengine eventman natSetListenerReturnValue with ret[%d] DO NOT cascade",ret);
        #endif
    }
    else
    {
        /* cascade the event */
        #if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "epgengine eventman natSetListenerReturnValue with ret[%d] cascade",ret);
        #endif

        gKeyHandlerRetStatus = STATUS_DEFER_DEFAULT;
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natSetListenerReturnValue"));
}

/* Ulive02210895:[EPGE]CLONE of 1952830: Support For Swipe Key Functionality */
NATEXPORT void NATCALL Java_com_nds_core_event_CoreEventManager_natAddGestureEventHandler(NatEnv *env, jclass thisClass, jobject handler)
{
    int                     meth_index =0;
    NAT_CLASSREF            clsp = NULL;
    GESTURE_EVENT_HANDLER  *gl = NULL;

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natAddGestureEventHandler"));
    /* Add this listener to end of our linked list. Add at the end because we want any
       app registered listeners to be invoked AFTER the AWT listener registered by CoreMain
       so that apps can influence the routing of events. */
    gl = PDalloc(sizeof (GESTURE_EVENT_HANDLER));
    if (gl != NULL)
    {
        gEnv = env;
        if(handler != (jobject)0)
        {
            clsp = NAT_GET_OBJCLASSREF(env,handler);
        }

        gl->handler = handler;
        gl->toBeRemoved = FALSE;

        if(clsp!= NULL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            gl->methp = NAT_GET_METHOD(env, clsp, meth_index, "notifyGestureEvent", "(IIII)V");
        }
        else
        {
            gl->methp = NULL;
            EPGE_DBG(("core_event_CoreEventManager_natAddGestureEventHandler => classref is NULL,so not able to set the callback method.."));
        }

        gl->next = NULL;

        if (fGestureEventHandlerHead == NULL)
        {
            /* 1st element in list */
            fGestureEventHandlerHead = gl;
        }
        else
        {
            /* add to existing list */
            GESTURE_EVENT_HANDLER *tmp = fGestureEventHandlerHead;
            while (tmp->next != NULL)
            {
                tmp = tmp->next;
            }
            tmp->next = gl;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("core_event_CoreEventManager_natAddGestureEventHandler => PDalloc(sizeof (KEY_EVENT_LISTENER)) failed"));
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natAddGestureEventHandler"));
}

NATEXPORT void NATCALL Java_com_nds_core_event_CoreEventManager_natRemoveGestureEventHandler(NatEnv *env, jclass thisClass, jobject handler)
{
    GESTURE_EVENT_HANDLER  *gl = fGestureEventHandlerHead;
    GESTURE_EVENT_HANDLER  *prev_gl = NULL;

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natRemoveGestureEventHandler"));
    /* CQ9100 : Firstly check that wer'e not currently handling an event. Removing
       a handler from the list whilst the list is being traversed is not a good idea! */
    if (!fInGestureEventHandler)
    {
        EPGE_DBG(("core_event_CoreEventManager_natRemoveGestureEventHandler => keylist not in use :: removing Handler"));
        /* List of gesture listeners not curtrently in use so directly remove this handler
           from the list */
        while (gl != NULL)
        {
            if (gl->handler == handler)
            {
                if (gl == fGestureEventHandlerHead)
                {
                    /* reset the head of the list */
                    fGestureEventHandlerHead = gl->next;
                }
                else
                {
                    /* re-link the list around this node that will be removed */
                    prev_gl->next = gl->next;
                }
                PDfree(gl);
                break;   /* from while */
            }
            prev_gl = gl;
            gl = gl->next;
        }
    }
    else
    {
        EPGE_DBG(("core_event_CoreEventManager_natRemoveGestureEventHandler => keylist in use :: marking Handler for removal"));
        /* List is being used, so simply mark this handler for removal */
        while (gl != NULL)
        {
            if (gl->handler == handler)
            {
                gl->toBeRemoved = TRUE;
                /* Set the flag that is checked at the end of event processing to indicate
                   that there are handlers marked for removal */
                fGestureEventHandlersToRemove = TRUE;
            }
            gl = gl->next;
        }
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natRemoveGestureEventHandler"));
}

STATUS SwipeKeyHandler(ULONG event, void *payload)
{
    GESTURE_EVENT_HANDLER *gl           = fGestureEventHandlerHead;
    GESTURE_EVENT_HANDLER *prev_gl      = NULL;
    STATUS ret_status                   = STATUS_DEFER_DEFAULT;
    PL_KEY_SWIPE_HCI *pl_key_swipe      = (PL_KEY_SWIPE_HCI *)payload;

    EPGE_ENTRY_DBG(("SwipeKeyHandler"));

    EPGE_DBG(("SwipeKeyHandler => keyevent = 0x%x\n", event));

    /* Traverse the list of key listeners */
    fInGestureEventHandler = TRUE;

    while (gl != NULL)
    {
        if (!gl->toBeRemoved)
        {
            /* Need to invoke the handler */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                gl->methp,
                                gl->handler,
                                0, /* refs_mask */
                                4, /* num_params */
                                JNI_GESTURE_EVENT_TYPE_SWIPE, /* for swipe event type of gesture event */
                                pl_key_swipe->direction_side,
                                pl_key_swipe->speed_level,
                                pl_key_swipe->time);

            /* The VM (and hence the key handler linked-list might have been shut down
              if the Java method called System.exit(). Check for this before dereferencing
              a potentially duff pointer */
            gl = gl->next;
        }
    }

    /* Now clean up any event listeners that have been marked for removal whilst
    firing the listeners. */
    if (fGestureEventHandlersToRemove)
    {
        gl = fGestureEventHandlerHead;
        while (gl != NULL)
        {
            if (gl->toBeRemoved)
            {
                if (gl == fGestureEventHandlerHead)
                {
                    /* reset the head of the list */
                    fGestureEventHandlerHead = gl->next;
                }
                else
                {
                    /* re-link the list around this node that will be removed */
                    prev_gl->next = gl->next;
                }
                PDfree(gl);
                break;   /* from while */
            }
            prev_gl = gl;
            gl = gl->next;
        }
        fGestureEventHandlersToRemove = FALSE;
    }
    fInGestureEventHandler = FALSE;

    EPGE_EXIT_DBG(("SwipeKeyHandler"));
    return ret_status;
}


/* Called by platform code on shutdown */
void com_nds_core_event_eventman_shutdown( void )
{
    KEY_EVENT_LISTENER *kl = fKeyListenerHead;
    KEY_EVENT_LISTENER *kl_next = NULL;
    GESTURE_EVENT_HANDLER *gl = fGestureEventHandlerHead;
    GESTURE_EVENT_HANDLER *gl_next = NULL;

    EPGE_ENTRY_DBG(("core_event_eventman_shutdown"));
    while (kl != NULL)
    {
        kl_next = kl->next;
        if (kl->keys != NULL)
        {
            PDfree(kl->keys);
        }
        PDfree(kl);
        kl = kl_next;
    }
    fKeyListenerHead = NULL;

    /* Ulive02210895:[EPGE]CLONE of 1952830: Support For Swipe Key Functionality */
    while (gl != NULL)
    {
        gl_next = gl->next;
        PDfree(gl);
        gl = gl_next;
    }
    fGestureEventHandlerHead = NULL;

    gEnv = NULL;
    EPGE_EXIT_DBG(("core_event_eventman_shutdown"));
}

NATEXPORT jstring NATCALL Java_com_nds_core_event_CoreEventManager_getKeyboardLanguage(NatEnv *env, jclass thisClass, jint id)
{
    STATUS  status;
    const   APPMGR_KEYBOARD *keyboard;
    ISO639  language;
    jstring ret=0;
    u8      tmp_str[4];
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_getKeyboardLanguage"));
    status = APPMGREnquireCurrentKeyboard (&keyboard, &language);
    if ((status == OK) && (id < keyboard->numLanguages))
    {
        /* ISO639 is an array of 3 chars, need to convert to a string */
        tmp_str[0] = keyboard->mappings[id]->language.lang[0];
        tmp_str[1] = keyboard->mappings[id]->language.lang[1];
        tmp_str[2] = keyboard->mappings[id]->language.lang[2];
        tmp_str[3] = '\0';
        ret = allocateJavaStringFromDVBString(env, tmp_str);
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_getKeyboardLanguage"));
    return ret;
}

NATEXPORT jstring NATCALL Java_com_nds_core_event_CoreEventManager_getKeyboardName(NatEnv *env, jclass thisClass, jint id)
{
    STATUS  status;
    const   APPMGR_KEYBOARD **keyboards;
    UBYTE   numberKeyboards;
    jstring ret=0;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_getKeyboardName"));
    status = APPMGREnquireKeyboards(&keyboards, &numberKeyboards);
    if ((id < numberKeyboards) && (status == OK))
    {
        ret = allocateJavaStringFromDVBString(env, (u8 *)keyboards[id]->keyboardName);
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_getKeyboardName"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_getNumKeyboards(NatEnv *env, jclass thisClass)
{
    STATUS status;
    const APPMGR_KEYBOARD **keyboards;
    UBYTE numberKeyboards;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_getNumKeyboards"));
    status = APPMGREnquireKeyboards(&keyboards, &numberKeyboards);
    if (status != OK)
    {
        /* On error, return no mapping tables */
        numberKeyboards = 0;
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_getNumKeyboards"));
    return numberKeyboards;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_getNumKeyMappings(NatEnv *env, jclass thisClass)
{
    STATUS status;
    const   APPMGR_KEYBOARD *keyboard;
    ISO639  language;
    jint    numberKeyMappings = 0;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_getNumKeyMappings"));
    status = APPMGREnquireCurrentKeyboard (&keyboard, &language);
    if (status == OK)
    {
        numberKeyMappings = keyboard->numLanguages;
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_getNumKeyMappings"));
    return numberKeyMappings;
}

/* ret 0 on OK */
NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natSelectKeyboard(NatEnv *env, jclass thisClass, jstring name)
{
    jint ret = -1;
    STATUS status;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natSelectKeyboard"));
    if (name!=0)
    {
        CollapseJavaStringToANSI( env, name );
        status = APPMGRSelectKeyboard (tempStringBuffer);
        if (status == OK)
        {
            ret = 0;
        }
    }
    /* if name unspecified then return error which will throw an exception in Java */
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natSelectKeyboard"));
    return ret;
}

/* ret 0 on OK */
NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natSelectKeyboardMapping(NatEnv *env, jclass thisClass, jstring iso639)
{
    jint ret = -1;
    STATUS status;
    ISO639 lang;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natSelectKeyboardMapping"));
    if (iso639!=0)
    {
        CollapseJavaStringToANSI( env, iso639 );
        lang.lang[0] = tempStringBuffer[0];
        lang.lang[1] = tempStringBuffer[1];
        lang.lang[2] = tempStringBuffer[2];
        status = APPMGRSelectKeyboardLanguage (lang);
        if (status == OK)
        {
            ret = 0;
        }
    }
    /* if language unspecified then return error which will throw an exception in Java */
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natSelectKeyboardMapping"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_translateKeyPress(NatEnv *env, jclass thisClass, jint key)
{
    ULONG translatedChar=0;
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_translateKeyPress"));
    APPMGRTranslateKeyboardKey((ULONG)key, &translatedChar);
    EPGE_EXIT_DBG(("core_event_CoreEventManager_translateKeyPress"));
    return translatedChar;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natEnableEnhancedKeyHandling(NatEnv *env, jclass thisClass, jboolean enable)
{
    jint ret = -1;
    STATUS status;

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natEnableEnhancedKeyHandling"));
    status = APPMGREnableEnhancedKeyHandling((BOOLEAN)enable);
    if (status == OK)
    {
        ret = 0;
    }
    EPGE_EXIT_DBG(("core_event_CoreEventManager_natEnableEnhancedKeyHandling"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natGetEnhancedKeyConfig(NatEnv *env, jclass thisClass, jobject jobjKeyConfig)
{
    jint ret = JNI_ERROR;
    STATUS status = ERROR;
    JNI_ENHANCED_KEY_CONFIG_OBJREF jKeyConfig = NULLVAL;
    APPMGR_ENHANCE_KEY_CONFIG key_config = {0,0,0,0};

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natGetEnhancedKeyConfig"));

    jKeyConfig = (JNI_ENHANCED_KEY_CONFIG_OBJREF) NAT_GET_OBJREF(env, jobjKeyConfig);
    if (jKeyConfig != NULLVAL)
    {
        key_config.key_code = NAT_GET_INT(env, jKeyConfig, keyCode);
        status = APPMGREvent_GetEnhancedKeyConfig(&key_config);
        if (status == OK)
        {
            if(OK == SerialiseKeyConfig(env, &key_config,jobjKeyConfig))
            {
                ret = JNI_OK;
            }
        }
        EPGE_DBG(("core_event_CoreEventManager_natGetEnhancedKeyConfig: KeyCode =%ld, KeyType=%ld, KeyDuration =%ld, KeyLatency =%ld", key_config.key_code, key_config.key_type, key_config.key_duration, key_config.key_latency));
    }

    EPGE_EXIT_DBG(("core_event_CoreEventManager_natGetEnhancedKeyConfig"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natSetEnhancedKeyConfig(NatEnv *env, jclass thisClass, jobject jobjKeyConfig)
{
    jint ret = JNI_ERROR;
    STATUS status;
    JNI_ENHANCED_KEY_CONFIG_OBJREF jKeyConfig = NULLVAL;
    APPMGR_ENHANCE_KEY_CONFIG key_config = {0,0,0,0};

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natSetEnhancedKeyConfig"));

    jKeyConfig = (JNI_ENHANCED_KEY_CONFIG_OBJREF) NAT_GET_OBJREF(env,jobjKeyConfig);
    if (NULLVAL != jKeyConfig)
    {
        key_config.key_duration = NAT_GET_INT(env, jKeyConfig, keyDuration);
        key_config.key_latency = NAT_GET_INT(env, jKeyConfig, keyLatency);
        key_config.key_code = NAT_GET_INT(env, jKeyConfig, keyCode);
        key_config.key_type = NAT_GET_INT(env, jKeyConfig, keyType);
        status = APPMGREvent_SetEnhancedKeyConfig(&key_config);
        if (status == OK)
        {
            ret = JNI_OK;
        }
        EPGE_DBG(("core_event_CoreEventManager_natSetEnhancedKeyConfig::  key_code =%ld, key_type=%ld, key_Duration =%ld, key_Latency =%ld", key_config.key_code, key_config.key_type, key_config.key_duration, key_config.key_latency));
    }

    EPGE_EXIT_DBG(("core_event_CoreEventManager_natSetEnhancedKeyConfig"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natReloadAllDefaultKeyConfig(NatEnv *env, jclass thisClass)
{
    jint ret = JNI_ERROR;

    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natReloadAllDefaultKeyConfig"));
    if (OK == APPMGREvent_InitEnhancedKeyConfigMap())
     {
        ret = JNI_OK;
     }
    EPGE_ENTRY_DBG(("core_event_CoreEventManager_natReloadAllDefaultKeyConfig"));
    return ret;
}

STATUS SerialiseKeyConfig(void* env, APPMGR_ENHANCE_KEY_CONFIG *key_config , jobject jKeyConfigObj)
{
    STATUS status = ERROR;
    JNI_ENHANCED_KEY_CONFIG_OBJREF  jKeyConfig  = NULLVAL;

    jKeyConfig = (JNI_ENHANCED_KEY_CONFIG_OBJREF) NAT_GET_OBJREF(env, jKeyConfigObj);
    if (jKeyConfig != NULLVAL)
    {
        NAT_SET_INT(env, jKeyConfig, keyType, key_config->key_type);
        NAT_SET_INT(env, jKeyConfig, keyDuration, key_config->key_duration);
        NAT_SET_INT(env, jKeyConfig, keyLatency, key_config->key_latency);
        status = OK;
    }
    return status;
}

#ifdef FEATURE_RCU_LOW_BATTERY
STATUS LowBatteryHandler(ULONG event, void *payload)
{
    STATUS ret_status = STATUS_CONTINUE;

    EPGE_ENTRY_DBG(("LowBatteryHandler"));

    ret_status = ENGAPISystemLowBatteryHandler(event);

    EPGE_EXIT_DBG(("LowBatteryHandler"));

    return ret_status;
}
#endif /* FEATURE_RCU_LOW_BATTERY */

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig(NatEnv *env, jclass thisClass, _out_ jobject jKeyConfigObj)
{
    jint ret = JNI_ERROR;
    STATUS status = OK;
    JNI_KEY_CONFIG_OBJREF jni_key_config = NULLVAL;
    ULONG repeat_latency = 0;
    ULONG repeat_period = 0;

    EPGE_ENTRY_DBG(("Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig"));

    jni_key_config = (JNI_KEY_CONFIG_OBJREF) NAT_GET_OBJREF(env, jKeyConfigObj);

    if (jni_key_config != NULLVAL)
    {

    status = ENGAPISystemGetDefaultRepeatKeyConfig(&repeat_latency, &repeat_period);
        if (status == OK)
        {
            NAT_SET_INT(env, jni_key_config, keyLatency, repeat_latency);
            NAT_SET_INT(env, jni_key_config, keyDuration, repeat_period);

            ret = JNI_OK;
        }
    }

    EPGE_EXIT_DBG(("Java_com_nds_core_event_CoreEventManager_natGetDefaultKeyConfig"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natSetKeyConfig(NatEnv *env, jclass thisClass, _in_ jobject jKeyConfigObj)
{
    jint ret = JNI_ERROR;
    ULONG repeat_period = 0;
    ULONG repeat_latency = 0;
    JNI_KEY_CONFIG_OBJREF jni_key_config = NULLVAL;

    EPGE_ENTRY_DBG(("Java_com_nds_core_event_CoreEventManager_natSetKeyConfig"));

    jni_key_config = (JNI_KEY_CONFIG_OBJREF)NAT_GET_OBJREF(env, jKeyConfigObj);

    if (jni_key_config != NULLVAL)
    {
        repeat_period = (ULONG)NAT_GET_INT(env, jni_key_config, keyDuration);
        repeat_latency = (ULONG)NAT_GET_INT(env, jni_key_config, keyLatency);

        if (ENGAPISystemSetRepeatKeyConfig(repeat_latency, repeat_period) == OK)
        {
            ret = JNI_OK;
        }
    }

    EPGE_EXIT_DBG(("Java_com_nds_core_event_CoreEventManager_natSetKeyConfig"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natResetKeyConfig(NatEnv *env, jclass thisClass)
{
    jint ret = JNI_ERROR;

    EPGE_ENTRY_DBG(("Java_com_nds_core_event_CoreEventManager_natResetKeyConfig"));

    if (ENGAPISystemResetRepeatKeyConfig() == OK)
    {
        ret = JNI_OK;
    }

    EPGE_EXIT_DBG(("Java_com_nds_core_event_CoreEventManager_natResetKeyConfig"));
    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode(
                            NatEnv *env, jclass thisClass, jint mode)
{
    jint ret = JNI_ERROR;

#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
    EPGE_ENTRY_DBG(("Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode"));

    /* CQ1749594: Clear the key data on any key handling mode change. */
    if(mode != ENGAPISystemGetCollapsedKeyHandlingMode())
    {
        APPMGREvent_ClearEnhanceKeyData();
    }

    if (ENGAPISystemSetCollapsedKeyHandlingMode(mode) == OK)
    {
        ret = JNI_OK;
    }

    EPGE_EXIT_DBG(("Java_com_nds_core_event_CoreEventManager_natSetCollapsedKeyHandlingMode"));
#endif /* FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

    return ret;
}

NATEXPORT jint NATCALL Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode(
                            NatEnv *env, jclass thisClass)
{
    jint ret = JNI_ERROR;

#ifdef FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR
    EPGE_ENTRY_DBG(("Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode"));

    ret = (jint)ENGAPISystemGetCollapsedKeyHandlingMode();

    EPGE_EXIT_DBG(("Java_com_nds_core_event_CoreEventManager_natGetCollapsedKeyHandlingMode"));
#endif /* FEATURE_ADVANCE_KEY_EVENT_BEHAVIOR */

    return ret;
}

