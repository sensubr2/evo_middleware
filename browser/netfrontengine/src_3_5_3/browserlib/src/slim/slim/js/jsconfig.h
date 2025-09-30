/*
	jsconfig.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSCONFIG_H
#define SLIM_JSCONFIG_H

/* private configurations */

#define JS_CONFIG_NETSCAPE
#ifndef JS_CONFIG_NETSCAPE
#define JS_CONFIG_ECMA
#endif

/* hash tree */
#ifndef JS_HASH_TABLE_MAX_LEVEL
#define JS_HASH_TABLE_MAX_LEVEL	(5) /* level 0 acts like THash */
#endif /* JS_HASH_TABLE_MAX_LEVEL */

	/* hash table size */
#define	JS_OBJECTSET_HASH_SIZE	(4096)

	/* cash table size */
#define JS_BIND_HIT_TABLE_SIZE (32)
#define JS_BIND_MISS_TABLE_SIZE (64)

#define JS_LOOP_COUNT		(1000000)
#define JS_OBJECT_INITIAL_NUM	(256)
#define JS_OBJECT_GCSTART_COEFFICIENT (2)
#define JS_OBJECT_GCSTART_CONSTANT (512) /* to control the number of calling JSGC */
#define JS_OBJECT_GCSTART_NUM(obj) ((obj) * JS_OBJECT_GCSTART_COEFFICIENT + JS_OBJECT_GCSTART_CONSTANT)
#ifndef JS_DEFAULT_GC_DELAY_PERIOD
#define JS_DEFAULT_GC_DELAY_PERIOD (5000) /* msec */
#endif
#define JS_DEFAULT_GC_SWEEP_MAX_TIME (1500) /* msec, on doc-progress*/
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
#define JS_DEFAULT_MEMORY_CRISIS_GC_SWEEP_MAX_TIME (5000) /* msec, during recovering memory-crisis */
#endif
#define JS_CONFIG_USE_BINDCASH
/* If you think that sharing string causes problems,
	undef JS_CONFIG_TJSSTRING_SHARE. */
#define JS_CONFIG_TJSSTRING_SHARE
#define JS_CONFIG_MAX_STACK_FRAME (1024)

/* initial buffersize for TJSContainerArray */
#define JSCONTAINERARRAY_INITIAL_BUFFERSIZE (4096)

/* for console or debug */

#undef JS_CONFIG_CONSOLE
	/* Set document.write to js debug print */
#undef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
	/* Ignore <html>, <body>, etc. */
#undef JS_CONFIG_HTMLCOMMENT


#endif
