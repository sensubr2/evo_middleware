/*
	base.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_BASE_H_PRIVATE
#define SLIM_BASE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE



/* Ugh!: deprecated */
#define SLIM_SS(text_literal) SLIM_T(text_literal), (sizeof(text_literal)-1)

/* obsoleted */
struct slim_locked_handle_ {
	slim_handle h;
	void *p;
};
typedef struct slim_locked_handle_ slim_locked_handle;
struct slim_locked_vhandle_ {
	slim_vhandle h;
	void *p;
};
typedef struct slim_locked_vhandle_ slim_locked_vhandle;
struct slim_locked_pix_ {
	slim_pix pix;
	slim_handle h;
	void *ptr;
};
typedef struct slim_locked_pix_ slim_locked_pix;

/*              */
/* debug macros */
/*              */

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_D(tokens) tokens;
#define SLIM_DP(arg) slimDebugPrintfPeer arg
#ifdef SLIM_CONFIG_DEBUG_PROGRESS_STATUS
#define SLIM_FLAG_DP(arg) slimDebugPrintfPeer arg
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_STATUS*/
#define SLIM_MEM_DP(arg) slimDebugPrintfPeer arg
#define SLIM_DPW(arg) slimDebugPrintfWPeer arg
#define SLIM_ASSERT(test) ((test) ? (void)0 : slimDebugAssertFailPeer(#test, __FILE__, __LINE__, 0, 0))
#define SLIM_ASSERT_MSG(test,msg) ((test) ? (void)0 : slimDebugAssertFailPeer(#test, __FILE__, __LINE__, 0, (msg)))
#define SLIM_ASSERT_INFO(test) ((test) ? (void)0 : slimDebugAssertFailPeer(#test, __FILE__, __LINE__, 1, 0))
#define SLIM_ASSERT_TYPE(var,type) SLIM_ASSERT_MSG(sizeof(var) == sizeof(type), "Type mismatch.")
#define SLIM_VERIFY(test) SLIM_ASSERT(test)
#define SLIM_TRACE() SLIM_DP(("[Trace] %s:%d", __FILE__, __LINE__))
#define SLIM_TRACE_IF(exp) {if (exp) { SLIM_TRACE(); }}
#else
/* Dummy */
#define SLIM_D(tokens) ((void)0);
#define SLIM_DP(arg) ((void)0)

#ifdef SLIM_CONIFG_MEMORY_ALLOC_DEBUG
#define SLIM_MEM_DP(arg) printf arg
#else 
#define SLIM_MEM_DP(arg) ((void)0)
#endif /* SLIM_CONIFG_MEMORY_ALLOC_DEBUG*/


#ifdef SLIM_CONFIG_DEBUG_PROGRESS_STATUS
#define SLIM_FLAG_DP(arg) printf arg
#else 
#define SLIM_FLAG_DP(arg) ((void)0)
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_STATUS*/

#define SLIM_DPW(arg) ((void)0)
#define SLIM_ASSERT(test) ((void)0)
#define SLIM_ASSERT_MSG(test,msg) ((void)0)
#define SLIM_ASSERT_INFO(test) ((void)0)
#define SLIM_ASSERT_TYPE(var,type) ((void)0)
#define SLIM_VERIFY(test) (test)
#define SLIM_TRACE() ((void)0)
#define SLIM_TRACE_IF(exp) ((void)0)
#endif /*SLIM_CONFIG_DEBUG*/

/*special target logging for customer in release mode*/
#ifdef SLIM_CONFIG_RELEASE_LOGGING
#define SLIM_RP(arg) slimDebugPrintfPeer arg
#define SLIM_RPW(arg) slimDebugPrintfWPeer arg
#else
#define SLIM_RP(arg) ((void)0)
#define SLIM_RPW(arg) ((void)0)
#endif /*SLIM_CONFIG_RELEASE_LOGGING*/

#ifdef SLIM_CONFIG_ENABLE_LOG_TO_FACILITY
#define SLIM_LOG_TO_FACILITY(bitmask, arg) {slim_int in_enable; slimGetLoggingFlagPeer(&in_enable); if (in_enable & bitmask) {slimDebugPrintfPeer arg;)}
#endif /*SLIM_CONFIG_ENABLE_LOG_TO_FACILITY*/


#define SLIM_IF_THEN(test, then) (!(test)||(then))

#ifdef SLIM_CONFIG_DEBUG_STACK
#define SLIM_ENTER(func) slimDebugStackPeer(#func)
#else
#define SLIM_ENTER(func)
#endif

/*
 * Uninitializer
 * NOTE: default enable.
 */
#ifdef SLIM_CONFIG_DISABLE_UNINITIALIZE_VARIABLE
#define SLIM_UNINITIALIZE(tokens) ((void)0);
#define SLIM_BOOL_UNINITIALIZE(vbool) ((void)0)
#define SLIM_BYTE_UNINITIALIZE(vbyte) ((void)0)
#define SLIM_HALF_UNINITIALIZE(vhalf) ((void)0)
#define SLIM_WORD_UNINITIALIZE(vword) ((void)0)
#define SLIM_CHAR_UNINITIALIZE(vint) ((void)0)
#define SLIM_INT_UNINITIALIZE(vint) ((void)0)
#define SLIM_SHORT_UNINITIALIZE(vshort) ((void)0)
#define SLIM_TINY_UNINITIALIZE(vtiny) ((void)0)
#define SLIM_ADDR_WORD_UNINITIALIZE(vaddr_word) ((void)0)
#define SLIM_CPU_WORD_UNINITIALIZE(vcpu_word) ((void)0)
#define SLIM_PTR_UNINITIALIZE(vptr) ((void)0)
#define SLIM_PIX_UNINITIALIZE(vpix) ((void)0)
#define SLIM_OPAQUE_UNINITIALIZE(vopaque) ((void)0)
#define SLIM_OBJECT_UNINITIALIZE(vobject) ((void)0)
#define SLIM_HANDLE_UNINITIALIZE(vhandle) ((void)0)
#define SLIM_VHANDLE_UNINITIALIZE(vvhandle) ((void)0)
#define SLIM_FIXED_POINT_UNINITIALIZE(vfixed_point) ((void)0)
#define SLIM_DECIMAL_FIXED_POINT_UNINITIALIZE(vfixed_point) ((void)0)
#define SLIM_DOUBLE_UNINITIALIZE(vdouble) ((void)0)
#define SLIM_SPLIT_SS_UNINITIALIZE(vsplit_ss) ((void)0)
#define SLIM_OFFLEN_UNINITIALIZE(vofflen) ((void)0)
#define SLIM_STRUCT_UNINITIALIZE(vstruct) ((void)0)
#else
#define SLIM_UNINITIALIZE(tokens) tokens;
#define SLIM_BOOL_UNINITIALIZE(vbool) ((vbool) = ((slim_random(256) > 128) ? slim_false : slim_true))
#define SLIM_BYTE_UNINITIALIZE(vbyte) ((vbyte) = (slim_byte)slim_random(256))
#define SLIM_HALF_UNINITIALIZE(vhalf) ((vhalf) = (slim_half)slim_random(256))
#define SLIM_WORD_UNINITIALIZE(vword) ((vword) = (slim_word)slim_random(256))
#define SLIM_CHAR_UNINITIALIZE(vchar) ((vchar) = (slim_char)slim_random(256))
#define SLIM_INT_UNINITIALIZE(vint) ((vint) = slim_random(256))
#define SLIM_SHORT_UNINITIALIZE(vshort) ((vshort) = (slim_short)slim_random(256))
#define SLIM_TINY_UNINITIALIZE(vtiny) ((vtiny) = (slim_tiny)slim_random(256))
#define SLIM_ADDR_WORD_UNINITIALIZE(vaddr_word) ((vaddr_word) = (slim_addr_word)slim_random(256))
#define SLIM_CPU_WORD_UNINITIALIZE(vcpu_word) ((vcpu_word) = (slim_cpu_word)slim_random(256))
#define SLIM_PTR_UNINITIALIZE(vptr) ((vptr) = slim_nil)
#define SLIM_PIX_UNINITIALIZE(vpix) ((vpix) = slim_pix_nil)
#define SLIM_OPAQUE_UNINITIALIZE(vopaque) ((vopaque) = slim_nil)
#define SLIM_OBJECT_UNINITIALIZE(vobject) ((vobject) = slim_nil)
#define SLIM_HANDLE_UNINITIALIZE(vhandle) ((vhandle) = slim_nil)
#define SLIM_VHANDLE_UNINITIALIZE(vvhandle) ((vvhandle) = slim_nil)
#define SLIM_FIXED_POINT_UNINITIALIZE(vfixed_point) ((vfixed_point) = SLIM_FIXED_POINT_INT(slim_random(256)))
#define SLIM_DECIMAL_FIXED_POINT_UNINITIALIZE(vdfixed_point) ((vdfixed_point) = SLIM_DECIMAL_FIXED_POINT_INT(slim_random(256)))
#define SLIM_DOUBLE_UNINITIALIZE(vdouble) ((vdouble) = (slim_double)slim_random(256))
#define SLIM_SPLIT_SS_UNINITIALIZE(vsplit_ss) { (vsplit_ss).s = slim_nil; (vsplit_ss).len = 0; }
#define SLIM_OFFLEN_UNINITIALIZE(vofflen) { (vofflen).off = 0; (vofflen).len = 0; }
#define SLIM_STRUCT_UNINITIALIZE(vstruct) (slim_memset(&(vstruct), 0, sizeof(vstruct)))
#endif

/*
 * Log
 */
#ifdef SLIM_CONFIG_DEBUG_LOG

slim_char* slimGetPollName(slim_int in_poll);
slim_char* slimGetErrorName(slim_int in_err);

#define SLIM_LOG_FUNCENTER(obj,method,id,msg) { slimLogEnterFunctionPeer(#obj,#method,(int)id); slimLogMessagePeer msg; }
#define SLIM_LOG_FUNCEXIT(msg) { slimLogExitFunctionPeer(); slimLogMessagePeer msg; }
#define SLIM_LOG_FUNC(func,obj,method,id,entermsg,exitmsg) { SLIM_LOG_FUNCENTER(obj,method,id,entermsg); func; SLIM_LOG_FUNCEXIT(exitmsg); }
#define SLIM_LOG_MSG(msg) slimLogMessagePeer msg
#define SLIM_LOG_SIGNAL(sig) slimLogSignalPeer(SLIM_LOG_SIGNAL_##sig)

#else

#define SLIM_LOG_FUNCENTER(obj,method,id,msg)
#define SLIM_LOG_FUNCEXIT(msg)
#define SLIM_LOG_FUNC(func,obj,method,id,entermsg,exitmsg)
#define SLIM_LOG_MSG(msg)
#define SLIM_LOG_SIGNAL(sig)

#endif /* end SLIM_CONFIG_DEBUG_LOG */


/*
 * IOBuffer
 */
#define TIOBuffer_Head(self) ((self)->fBuffer)
#define TIOBuffer_Tail(self) ((self)->fBuffer ? ((self)->fBuffer + (self)->fLength) : (slim_byte *)slim_nil)
#define TIOBuffer_Length(self) ((self)->fLength)
#define TIOBuffer_ReadOffset(self) ((self)->fReadOff)
#define TIOBuffer_WriteOffset(self) ((self)->fWriteOff)
#define TIOBuffer_ReadPtr(self) ((self)->fBuffer ? ((self)->fBuffer + (self)->fReadOff) : (slim_byte *)slim_nil)
#define TIOBuffer_WritePtr(self) ((self)->fBuffer ? ((self)->fBuffer + (self)->fWriteOff) : (slim_byte *)slim_nil)
#define TIOBuffer_ReadRemain(self) ((self)->fWriteOff - (self)->fReadOff)
#define TIOBuffer_WriteRemain(self) ((self)->fLength - (self)->fWriteOff)
#define TIOBuffer_OffsetOf(self, s) ((s) - (self)->fBuffer)

#define TIOBuffer_SetBuffer(self,buf,len) TIOBuffer_SetBufferX((self),(buf),(len),slim_true)
#define TIOBuffer_ExpandBuffer(self,buf,len) TIOBuffer_SetBufferX((self),(buf),(len),slim_false)

/*
 * RingBuffer
 */
#define TRingBuffer_Head(self) TIOBuffer_Head(&(self)->fBase)
#define TRingBuffer_Tail(self) TIOBuffer_Tail(&(self)->fBase)
#define TRingBuffer_Length(self) TIOBuffer_Length(&(self)->fBase)
#define TRingBuffer_ReadOffset(self) TIOBuffer_ReadOffset(&(self)->fBase)
#define TRingBuffer_WriteOffset(self) TIOBuffer_WriteOffset(&(self)->fBase)
#define TRingBuffer_ReadPtr(self) TIOBuffer_ReadPtr(&(self)->fBase)
#define TRingBuffer_WritePtr(self) TIOBuffer_WritePtr(&(self)->fBase)
#define TRingBuffer_ReadRemain(self) TIOBuffer_ReadRemain(&(self)->fBase)
#define TRingBuffer_WriteRemain(self) TIOBuffer_WriteRemain(&(self)->fBase)
#define TRingBuffer_OffsetOf(self, s) TIOBuffer_OffsetOf(&(self)->fBase,(s))

#define TRingBuffer_SetBuffer(self,buf,len) TIOBuffer_SetBuffer(&(self)->fBase,(buf),(len))
#define TRingBuffer_ExpandBuffer(self,buf,len) TIOBuffer_ExpandBuffer(&(self)->fBase,(buf),(len))

#define TRingBuffer_ReadSeek(self,off,whc) TIOBuffer_ReadSeek(&(self)->fBase,(off),(whc))
#define TRingBuffer_WriteSeek(self,off,whc) TIOBuffer_WriteSeek(&(self)->fBase,(off),(whc))

/*
 * ElasticBuf
 */
#define TElasticBuf_Length(self) ((self)->fLength)
#define TElasticBuf_SetBlockSize(self,size) ((self)->fBlockSize = SLIM_ROUNDUP_P2((size), 32))
#define TElasticBuf_Lock(self) ((*(self)->fLockUnlock)((self)->fUserData,slim_true))
#define TElasticBuf_Unlock(self) ((*(self)->fLockUnlock)((self)->fUserData,slim_false))

#define TElasticBuf_LockWithBuffer(self,buf) TIOBuffer_ExpandBuffer((buf), TElasticBuf_Lock((self)), TElasticBuf_Length((self)))

/*
 * TContentString
 */
#define TContentString_Lock(self, off) ((slim_char *)slim_vhandle_lock((self)->fContentString) + (off))
#define TContentString_Unlock(self) (slim_vhandle_unlock((self)->fContentString))
#define TContentString_Locate(self, off) ((slim_char *)slim_vhandle_locate((self)->fContentString) + (off))
#define TContentString_Unlocate(self) (slim_vhandle_unlocate((self)->fContentString))
#define TContentString_String(self) ((self)->fContentString)
#define TContentString_CharSet(self) ((self)->fContentStringCharSet)
#define TContentString_SetCharSet(self, in_charset) ((self)->fContentStringCharSet = (in_charset))
#define TContentString_Len(self) ((self)->fContentStringLen)
#define TContentString_SetLen(self, in_len) ((self)->fContentStringLen = (in_len))
#define TContentString_FreeList(self) ((self)->fContentStringFreeList)
#define TContentString_IsEnableFreeList(self) ((self)->fFlag & SLIM_CONTSTR_ENABLE_FREELIST)

SLIM_END_C_LINKAGE
#endif /* SLIM_BASE_H_PRIVATE */
