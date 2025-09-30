
/*OPENTV types or anything which is opentv dependent*/

#ifndef OTV_PORT_H
#define OTV_PORT_H

#ifdef __ocod__ /* O-code */
#include "opentv.h"
#include "xstring.h"
#define  MAX_SI_NAME 32
#define APP_BUILD
#define xprintf O_debug
#else /* Native-code */
/*the next files are needed for opentv to compile*/
#include "stdio.h"
#include "custom.h"
#include "opentvx.h" /*in o code: opentv.h */
#include "xstring.h"

#define xprintf o_printf /*in o code : O_debug*/
#define xstrcpy XSTRING_strcpy
#define xstrcmp XSTRING_strcmp
#define xstrcat XSTRING_strcat

#define xmemcpy o_memcpy
/*idea: to sepearate diffrent needs of sprintf to this:
#define xsprintf o_sprintf /--*if we don't need to convert printf back*--/
#define xsprintfOne -if we only need to put one value and to extract it later
#define xsscanfOne -if we want to extract the one value puuted in xsscanf
#define xsprintfMany-to put several values
#define xscanfMany-to extract many
*/
/*
#define xsprintf XSTRING_sprintfMany /--*this should use csrting buildString*--/
#define xsscanf  XSTRING_sscanfMany /--*this should use cstring extract string*--/
*/
#define xstrbuild o_sprintf

/*message */
/*typedef optv_message XMSG;*//*in O code: o_message*/
/*#define XCLASS class*/ /*in real box: class*/
/*#define XTYPE  type*/

/*messages class */
#define CORE_MSG_CLASS OPTV_USER_CLASS


/*typedef XUSHORT coreServiceRef;*/ /*in sky core service ref is channel key*/
/*maybe:*/
typedef struct {
	XUSHORT svl_id;
	XUSHORT channel_key;
}coreServiceRef;

typedef struct {
	coreServiceRef service_ref;
	XUSHORT        event_id;
} coreEventRef;

typedef time_o coreTime;/*in O code: o_time*/
typedef time_in coreDuration; /*in o code: o_time_in*/

/*typedef XUSHORT coreLedMode;*/
 /*debug-should be copied from real opentv.x*/

#endif /* ifdef __ocode__... #else */

#endif /* not OTV_PORT_H */
