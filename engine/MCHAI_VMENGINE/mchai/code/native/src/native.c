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

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "apirtc.h"
#include <stddef.h>
#include "nat.h"
#include "mchai.h"
#include "nds_comm.h"
#include <time.h>
#include <string.h>
#include "applog.h"
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_MCHAI_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* ULive00883339 */
#define MAX_MESSAGE_LEN 256 /* including '\0' */

char *
jstring_to_chars(void* env, jstring str);

char *
jstring_to_chars(void* env, jstring str)
{
    int len = (int)JSTRING_LEN(env, str);
    jchar *chars = JSTRING_CHARS(env, str);
    char *asc_chars = NULL;
    int i;
	
	if(chars != NULL)
		{
			asc_chars = (char *)PDalloc((u16)(len + 1));
			for (i = 0; i < len; i++) {
				asc_chars[i] = (char)chars[i];
			}
	        asc_chars[i] = 0;
		}

    return asc_chars;
}

NATEXPORT void NATCALL Java_java_lang_System_00024PDOutStream_pdwrite__IZ(NatEnv* env, jclass thisClass, jint byte,
                    jboolean err)
{
    char a[2];
    a[0] = (UBYTE)byte;
    a[1] = '\0';
    PDdbg_msg(a);
}

NATEXPORT void NATCALL Java_java_lang_System_00024PDOutStream_pdwrite___3BIIZ(NatEnv* env, jclass thisClass,
                    jbyteArray obj, jint offset, jint len, jboolean err)
{
    /* ULive00883339 - avoid mem corruption by making copyLen = 255 */
    static char tmp[MAX_MESSAGE_LEN];
    int copyLen = MAX_MESSAGE_LEN-1;
    u8 *datap = (u8*) GET_OBJPTR(env, obj) + 2;

    if (datap != NULL)
    {
        if ( (int)len < copyLen)
        {
            copyLen = (int)len;
        }
        memcpy (tmp,datap+offset,(size_t)copyLen);
        tmp[copyLen] = '\0';
        PDdbg_out_string(tmp);
    }
    else
    {
        EPGE_ERROR_DBG(("java_lang_System_00024PDOutStream_pdwrite___3BIIZ => null object :: raising FD_errNULL_PTR exception"));
        signal_exception((Globals *)env,FD_errNULL_PTR, (MCError)0);
    }
}

NATEXPORT void NATCALL Java_java_lang_System_00024PDOutStream_pdflush(NatEnv* env, jclass thisClass, jboolean err)
{
    /* JamesW(NDS) : nothing to flush!*/
    return;
}

NATEXPORT void NATCALL Java_com_nds_lang_Debug_print_1str(NatEnv *env, jclass thisClass, jstring s)
{
    char *asc_chars = jstring_to_chars(env, s);
    int str_len;
    if (asc_chars)
    {
        /* Range check so that we don't overflow our debug buffer */
        str_len = strlen(asc_chars);
        if (str_len > DEBUG_STR_LEN-1)
        {
            asc_chars[DEBUG_STR_LEN-1] = '\0';  /* Leave room for '\n' */
        }
        PDdbg_msg("%s\n",asc_chars);
        PDfree(asc_chars);
    }
    else
    {
        PDdbg_msg("\n");
    }
}

NATEXPORT void NATCALL Java_com_nds_lang_Debug_print_1int(NatEnv *env, jclass thisClass, jint i)
{
    PDdbg_msg("%ld (0x%X)\n", i, i);
}

NATEXPORT void NATCALL Java_com_nds_lang_Debug_print_1long(NatEnv *env, jclass thisClass, jlong l)
{
    UBYTE   hex_buf[8];
    memcpy (&hex_buf[0],&l.hi,4);
    memcpy (&hex_buf[4],&l.lo,4);
    PDdbg_msg ("0x%02X%02X%02X%02X%02X%02X%02X%02X\n", hex_buf[3],hex_buf[2],hex_buf[1],hex_buf[0],
                                                       hex_buf[7],hex_buf[6],hex_buf[5],hex_buf[4]);
}

NATEXPORT void NATCALL Java_com_nds_util_Time_update(NatEnv *env, jobject this_obj)
{
    struct java_time {
        jint seconds;
        jint minutes;
        jint hours;
    };
    struct java_time *java_time;
    struct tm ansi_time;
    NDS_TIME nds_time;

    APIGetUtcNdsCurrentTime(&nds_time);
    APIConvertUtcTimeToLocalTime(&nds_time);
    APIConvertNdsTimeToAnsiTime(&nds_time, (void*)&ansi_time);

    java_time = (struct java_time *)GET_OBJPTR(env, this_obj);
    if (java_time != NULL)
    {
        java_time->seconds = ansi_time.tm_sec;
        java_time->minutes = ansi_time.tm_min;
        java_time->hours = ansi_time.tm_hour;
    }
}

/*
   java.lang.Object
*/
NATEXPORT void NATCALL Java_java_lang_Object__0003cinit_0003e(NatEnv *env, jobject obj)
{
    (void)env;
    (void)obj;
    return;
}

NATEXPORT jint NATCALL Java_java_lang_Object_hashCode(NatEnv* env, jobject obj)
{
    (void)env;
    return (jint)obj;
}

NATEXPORT jint NATCALL Java_java_lang_System_identityHashCode(NatEnv *env, jclass thisClass, jobject obj)
{
    (void)env;
    return (jint)obj;
}

/*
  java.lang.System
*/

NATEXPORT void NATCALL Java_java_lang_System_arraycopy(NatEnv* env, jclass thisClass, jobject src, jint srcIndex, 
                                jobject dest, jint destIndex, jint length)
{
    ClassID src_type;
    ClassID dst_type;
    u16 elem_size;
    int i;
    i16 excep_id;
    Globals *gp = (Globals *) env;
    FDArray *sarrp, *darrp;

    excep_id = FD_errARRAY_STORE;

    if(!src || !dest) {
        excep_id = FD_errNULL_PTR;
        EPGE_ERROR_DBG(("Error :: Java_java_lang_System_arraycopy => either source or destination is null\n"));
        EPGE_ERROR_DBG(("Raising exception\n"));
        goto do_throw;
    }

    src_type = GET_OBJTYPE(src);
    dst_type = GET_OBJTYPE(dest);

    sarrp = GET_ARRAY(gp, src_type);
    darrp = GET_ARRAY(gp, dst_type);

    /* make sure both refs are arrays */
    if (!IS_ARRAY(sarrp) || !IS_ARRAY(darrp)) {
        EPGE_ERROR_DBG(("Error :: Java_java_lang_System_arraycopy => either source or destination reference is not proper array\n"));
        EPGE_ERROR_DBG(("Raising exception\n"));
        goto do_throw;
    }

    /* check array indexes */
    if(length < 0 || srcIndex < 0 || destIndex < 0 ||
        length > (JARRAY_LEN(gp, src) - srcIndex) ||
        length > (JARRAY_LEN(gp, dest) - destIndex)) {
        excep_id = FD_errINDEX;
        EPGE_ERROR_DBG(("Error :: Java_java_lang_System_arraycopy => wrong array indexes\n"));
        EPGE_ERROR_DBG(("Raising exception\n"));
        goto do_throw;
    }

    /*
      Lots of checks needed here.  First, if the arrays are primitive,
      they must be the same kind.  If they are not, then the source array
      elements must be assignable to the dest array element type
    */
    if ((IS_PRIM_ARRAY(sarrp) && sarrp->depth == 1) ||
            (IS_PRIM_ARRAY(darrp) && darrp->depth == 1)) {
        register u8 *src_data;
        register u8 *dst_data;

        /* Primitive arrays - must match */
        if (src_type != dst_type) {
            EPGE_ERROR_DBG(("Error :: Java_java_lang_System_arraycopy => array mismatch\n"));
            EPGE_ERROR_DBG(("Raising exception\n"));
            goto do_throw;
        }

        src_data = GET_OBJPTR(env, src);
        dst_data = GET_OBJPTR(env, dest);

        elem_size = (u16)(1 << (sarrp->base_type & 0x3));
        if (sarrp->base_type & 0x2) {
            src_data += 4;
            dst_data += 4;
        } else {
            src_data += 2;
            dst_data += 2;
        }
        src_data += ((u16)srcIndex * elem_size);
        dst_data += ((u16)destIndex * elem_size);
        length *= elem_size;

        PDmemmove(dst_data, src_data, (size_t)length);
    } else {
        ObjRef *src_refs = JARRAY_OBJREF_DATA(gp, src) + srcIndex;
        ObjRef *dst_refs = JARRAY_OBJREF_DATA(gp, dest) + destIndex;
        ClassID src_cls;
        ClassID dst_cls = darrp->super_name;
/*
            GET_OBJTYPE(
                ARRTAB(gp->fd_buffer)[
                    (dest & 0xFFFF) - gp->fd_buffer->arrBaseID
                    ].super
            );
*/

        	if ((src_refs != NULL) && (dst_refs !=NULL)){
				for(i=0; i<length; i++) {		
					if(src_refs[i] == 0 || dst_cls == CLSID_OBJECT ||
						(src_cls = GET_OBJTYPE(src_refs[i])) == dst_cls ||
						is_instanceof(gp, src_cls, dst_cls)) {
						dst_refs[i] = src_refs[i];
					} else {
						EPGE_ERROR_DBG(("Error :: Java_java_lang_System_arraycopy => wrong instance\n"));
						EPGE_ERROR_DBG(("Raising exception\n"));
						goto do_throw;
					}
				}
        	}
    }

    return;

do_throw:
    signal_exception(gp, excep_id,(MCError)0);
    return;
}

NATEXPORT jbyteArray NATCALL Java_java_lang_Class_get_1resource(NatEnv* env, jobject thisCls, jbyteArray name)
{
    u8 *res_name = NULL;
    u16 name_len;
    u8 *term_name = NULL;
    u8 *data = NULL;
    u32 data_size;
    jbyteArray retval;
    u8 *retval_p = NULL;

    (void)thisCls;
    res_name = (u8 *)JARRAY_BYTE_DATA(env, name);
	name_len = JARRAY_LEN(env, name);
	
	if (res_name != NULL){
		term_name = (u8 *)PDalloc((u32)name_len+1);
		if (term_name != NULL){
			PDmemcpy(term_name, res_name, name_len);
			term_name[name_len] = 0;
			data = PDget_data_file(term_name, &data_size);
			PDfree(term_name);
		}
	}

    if (!data) {
        return 0;
    }
    retval = (jbyteArray)allocate_primarray((Globals *)env, T_BYTE,
                                            (int)data_size);
    if (retval) {
        retval_p = (u8 *)GET_OBJPTR(env, retval);
            /* skip array length */
        retval_p += sizeof(u16);
        PDmemcpy(retval_p, data, (size_t) data_size);
    }
    else {
        EPGE_ERROR_DBG(("java_lang_Class_get_1resource => memory allocation failed :: Raising FD_errNO_MEMORY exception\n"));
        signal_exception((Globals *)env, FD_errNO_MEMORY,(MCError)0);
    }
    PDfree(data);
    return retval;
}

NATEXPORT jlong NATCALL Java_java_lang_System_currentTimeMillis(NatEnv* env, jclass thisClass)
{
    u32 sec, usec;

    (void)env;
    PDget_calendar_time(env, &sec, &usec);

#ifdef USE_SIMULATED_LONG
    {
        i64 l1, l2;
        i64 thou = I64_MAKE(1000, 0);

        l1 = I64_MAKE(sec, 0);
        l1 = I64_MUL(l1, thou);
        l2 = I64_MAKE((usec+999)/1000, 0);

        return I64_ADD(l1, l2);
    }
#else
    return 1000 * (i64) sec + (usec+999)/1000;
#endif
}

NATEXPORT jint NATCALL Java_java_lang_String_hashCode(NatEnv* env, jobject obj)
{
    int i;
    jint hash_value = 0;

    u8 * object_string;
    if(obj != 0 && (object_string = GET_OBJPTR(env, obj)) != 0)
    {
        jchar *str = JSTRINGP_CHARS(object_string);
        int len = (int)(JSTRINGP_LEN(object_string));
        for (i = 0; i < len; i++)
            hash_value = hash_value * 31 + str[i];
    }
    return hash_value;
}


NATEXPORT jint NATCALL Java_com_nds_lang_VM_getVmVersionStr(NatEnv* env, jclass thisClass, jbyteArray aref)
{
    /* Adding 23 to a const char * sets version_str to point to the */
    /* string starting at the numeric version at the end */

#define VER_OFF 23
#define VER_LEN 3

    i8 *version_str = (i8 *) (VER_OFF + "@(#) microchai version 2.0");
    i8 *b = JARRAY_BYTE_DATA(env, aref);
    u16 len;

    if (aref && ((len = JARRAY_LEN(env, aref)) >= VER_LEN) && (b != NULL)) {
        len = VER_LEN;
        while (len--) {
            *b++  = *version_str++;
        }

        return VER_LEN;
    } else
        return 0;
}

/* Java Debug Changes */

#ifdef JDWP_USERMSG
FDMethod *fUserMsgMethp = NULL;
jobject  fUserMsgHandler = 0;

void Java_java_lang_System_registerInput(void *env, jobject callback)
{
    Class *clsp;
    clsp = GET_CLASS((Globals *)env, GET_OBJTYPE(callback));
    if (clsp != NULL)
    {
        fUserMsgHandler = callback;
	    fUserMsgMethp = get_method(GET_CLSP_FDBUF((Globals *)env, clsp), clsp->first_method_index);
    }
}

void Java_java_lang_System_unregisterInput(void *env)
{
        fUserMsgHandler = 0;
	    fUserMsgMethp = NULL;
}

void _System_processMsg(int len, unsigned char *msg) {

	if ((fUserMsgMethp != NULL) && (fUserMsgHandler != 0))
    {
		MCError ret;
		jbyteArray jmsg;

		jmsg = (jbyteArray)allocate_primarray(g_mchai_gp, T_BYTE, len);
		if (jmsg) {
			u8 *jmsg_p;
			jmsg_p = (u8 *)GET_OBJPTR(g_mchai_gp, jmsg);
			/* skip array length */
			jmsg_p += sizeof(u16);
			PDmemcpy(jmsg_p, msg, len);
			ret = CallVoidMethod(fUserMsgMethp, 
								 fUserMsgHandler, 
								 0, /* refs mask */
								 1, /* num params */
								 jmsg);

			CheckCallVoidMethodReturn(ret);
		}
		else {
			PDdbg_msg("System.processMsg failed constructing array\n");
			signal_exception(g_mchai_gp, FD_errNO_MEMORY, 0);
		}
	}
}

void Java_java_lang_System_sendUserMsg(void *env, jbyteArray aref){
    i8 *b = JARRAY_BYTE_DATA(env, aref);
	u16 len = JARRAY_LEN(env, aref);
	sendUserMsg(len, (u8 *)b);
}
#else
/*stubs for Java API if not required*/
/*  Not supporting user messages right now..
void Java_java_lang_System_registerInput(void *env, jobject callback){}
void Java_java_lang_System_unregisterInput(void *env){}
void Java_java_lang_System_sendUserMsg(void *env, jbyteArray aref){}
*/
#endif
