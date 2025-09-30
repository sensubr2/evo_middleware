/*
	slim_browser_log.c
	Copyright(c) 2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME /* logging system : uses global variables */

#define SLIM_LOGGING_BUF_SIZE (1024 * 2)

struct TLog_ {
	/* global - sleep */
	slim_int fAllEnter;
	slim_int fResult[SLIM_LOGGINGS];
	slim_int fStay[SLIM_LOGGINGS];
};
typedef struct TLog_ TLog;

struct TLogPool_ {
	TLog *fLogPool;
	slim_int fSize;
	slim_int fCurrent;
	slim_int fNumber;
	slim_int fFP;
	slim_int fTempTick;
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	slim_bool fDocDone;
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
};
typedef struct TLogPool_ TLogPool;

/*
 * dump in readable format: (ascii version)
 * "All Enter, Stay all,content,preprogress,prepare,decode,display,script,event,timer,netdoc,stylesheet,pagemaker,layout,postprogress, Sleep all,content,preprogress,prepare,decode,display,script,event,timer,netdoc,stylesheet,pagemaker,layout,postprogress"
 *
 * AllEnter : 10 digit
 * Stay : 5 digit
 * Sleep : 10 digit
 * Separater : ',' 1 character
 * EOL : "\n", 1 character
 * => maximum length: 10+(1+5)*14+(1+10)*14 +1(eol) = 249 bytes
 */

static slim_int
TLog_Dump(TLog *self, slim_char *out_dst)
{
	slim_int i;
	slim_char *dst = out_dst;

	SLIM_ASSERT(dst);
	dst += slim_format_int(dst, self->fAllEnter);
	for (i = SLIM_LOGGING_ALL; i < SLIM_LOGGINGS; i++) {
		dst += slim_format_char(dst, SLIM_C(','));
		dst += slim_format_int(dst, self->fStay[i]);
	}
	for (i = SLIM_LOGGING_ALL; i < SLIM_LOGGINGS; i++) {
		dst += slim_format_char(dst, SLIM_C(','));
		dst += slim_format_int(dst, self->fResult[i]);
	}
	dst += slim_format_char(dst, SLIM_C('\n'));
	return dst - out_dst;
}

static slim_int
Log_DumpMaxLength(void)
{
	return 249; /* depend on log format */
}

#define RefLogPool() ((TLogPool*)SLIM_RESOLVE_GLOBAL_VAR(gLogPool))
#define RefCurrentLog() ((TLog*)SLIM_RESOLVE_GLOBAL_VAR(gCurrentLog))
#define RegisterLogPool(a) { SLIM_RESOLVE_GLOBAL_VAR(gLogPool) = (void*)(a); }
#define RegisterCurrentLog(a) { SLIM_RESOLVE_GLOBAL_VAR(gCurrentLog) = (void*)(a); }

#ifndef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
static TLog*
TLog_New()
{
	void *instance;

	instance = slim_memory_zeroalloc(sizeof(TLog));
	return (TLog*)instance;
}

static void
TLog_Delete(TLog *self)
{
	slim_memory_free(self);
}
#endif /* !STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */

static TLogPool*
TLogPool_New()
{
	void *instance;

	instance = slim_memory_alloc(sizeof(TLogPool));
	return (TLogPool*)instance;
}

static void
TLogPool_Delete(TLogPool *self)
{
	slim_memory_free(self);
}

static slim_bool
TLogPool_Initialize(TLogPool *self, slim_int in_size)
{
	self->fLogPool = slim_memory_zeroalloc(sizeof(TLog) * in_size);
	if (!self->fLogPool)
		return slim_false;

#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	RegisterCurrentLog(&self->fLogPool[0])
	self->fDocDone = slim_false; 
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
	self->fSize = in_size;
	self->fCurrent = 0;
	self->fNumber = 0;
	self->fFP = -1;
	return slim_true;
}

static slim_int
TLogPool_OpenFile(TLogPool *self)
{
	slim_char filename[13] = {'l', 'o', 'g', 0};
	slim_int written;

	written = slim_format_uintX(&filename[3], self->fNumber, 16, SLIM_C('0'), 9, slim_true);
	filename[3+written] = 0;
	return slimFileOpenPeer((slim_char*)filename, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
}

static void
TLogPool_CloseFile(TLogPool *self, slim_int in_fp)
{
	SLIM_ASSERT(in_fp >= 0);
	slimFileClosePeer(in_fp);
	self->fFP = -1;
}

static void
TLogPool_Finalize(TLogPool *self)
{
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	if (self->fFP >= 0) {
		TLogPool_CloseFile(self, self->fFP);
	}
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
	if (self->fLogPool) {
		slim_memory_free(self->fLogPool);
		self->fLogPool = slim_nil;
	}
}

static void
TLogPool_Reset(TLogPool *self)
{
	slim_memset((void*)self->fLogPool, 0, sizeof(TLog) * self->fSize);
	self->fCurrent = 0;
	self->fNumber++;
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	self->fDocDone = slim_false;
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
}

static void
TLogPool_Dump(TLogPool *self)
{
	slim_char buf[4096];
	slim_char *dst, *check;
	TLog *log;
	slim_int fp;
	slim_int i;

	/* open file */
	fp = self->fFP;
	if (fp < 0) {
		SLIM_DP(("LOG :: Dump failed (no file readied)..."));
		return;
	}
	/* dump */
#ifdef STB_PATCHES_BROWSER_LOG_ZEROTERMINATED
	/* subtract one for safety, when we add trailing zeros to the buffer when using printf for output */
	check = ((slim_char*)buf) + sizeof(buf) - Log_DumpMaxLength() - 1;
#else
	check = ((slim_char*)buf) + sizeof(buf) - Log_DumpMaxLength();
#endif /* STB_PATCHES_BROWSER_LOG_ZEROTERMINATED */
	dst = (slim_char*)buf;
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	for (i = 0, log = &self->fLogPool[0]; i < self->fCurrent; i++, log++) {
#else
	for (i = 0, log = &self->fLogPool[0]; i <= self->fCurrent; i++, log++) {
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
		dst += TLog_Dump(log, dst);
		if (dst > check) {
#ifdef STB_PATCHES_LOGGING_BUFFER_ZEROTERMINATED
			*dst = 0; /* if printf is used for output, it's better to have a trailing zero at the end of the buffer ... */
#endif /* STB_PATCHES_LOGGING_BUFFER_ZEROTERMINATED */
			/* flush */
			slimFileWritePeer(fp, (void*)buf, dst - buf);
			dst = (slim_char*)buf;
		}
	}
	if (dst != (slim_char*)buf) {
#ifdef STB_PATCHES_LOGGING_BUFFER_ZEROTERMINATED
		*dst = 0; 
#endif /* STB_PATCHES_LOGGING_BUFFER_ZEROTERMINATED */
		/* flush */
		slimFileWritePeer(fp, (void*)buf, dst - buf);
	}
	/* close file */
	TLogPool_CloseFile(self, fp);
}

static void
TLogPool_StartOne(TLogPool *self)
{
	if (self->fFP < 0)
		return;
	if (self->fCurrent >= self->fSize)
		return;
	self->fTempTick = slimGetTickCount();
}

static void
TLogPool_EndOne(TLogPool *self, slim_int in_id, slim_int in_res)
{
	TLog *clog;
	slim_int pre;
	SLIM_ASSERT(in_id >= 0 && in_id < SLIM_LOGGINGS);

	if (self->fFP < 0)
		return;
	if (self->fCurrent >= self->fSize)
		return;
	clog = RefCurrentLog();
	if (!clog)
		return;
	SLIM_ASSERT(clog);
	pre = clog->fStay[in_id];
	clog->fStay[in_id] += slimGetTickCount() - self->fTempTick;
	if (!pre) {
		clog->fResult[in_id] = in_res;
	} else {
		clog->fResult[in_id] = SLIM_MIN(clog->fResult[in_id], in_res);
	}
}

static void
TLogPool_StartAll(TLogPool *self)
{
	TLog *clog;
	SLIM_ASSERT(self->fLogPool);

	if (self->fFP < 0)
		return;
	if (self->fCurrent >= self->fSize)
		return;
	clog = &self->fLogPool[self->fCurrent];
	RegisterCurrentLog(clog)
	if (!clog)
		return;
	clog->fAllEnter = slimGetTickCount();
}

static void
TLogPool_EndAll(TLogPool *self, slim_int in_sleep)
{
	TLog *clog;
	if (self->fFP < 0)
		return;
	if (self->fCurrent >= self->fSize)
		return;
	clog = RefCurrentLog();
	if (!clog)
		return;
	SLIM_ASSERT(clog);
	clog->fStay[SLIM_LOGGING_ALL] = slimGetTickCount() - clog->fAllEnter;
	clog->fResult[SLIM_LOGGING_ALL] = in_sleep;
	self->fCurrent++;
	RegisterCurrentLog(slim_nil);
}

static void
TLogPool_DocStart(TLogPool *self)
{
	slim_int fp;

	SLIM_ASSERT(self->fFP < 0);
	if (self->fFP >= 0) {
		/* force flush remaining */
		TLogPool_Dump(self);
		TLogPool_Reset(self);
	}
	/* open file */
	fp = TLogPool_OpenFile(self);
	if (fp < 0) {
		SLIM_DP(("Log :: Failed to open file !!"));
		return;
	}
	self->fFP = fp;
}

static void
TLogPool_DocDone(TLogPool *self, slim_char *in_url, slim_int in_len)
{
	slim_int fp;

	fp = self->fFP;
	if (fp >=  0) {
		/* write URL */
		slimFileWritePeer(fp, SLIM_T("# "), 2);
		slimFileWritePeer(fp, in_url, in_len);
		slimFileWritePeer(fp, SLIM_T("\n"), 1);
	}

#ifndef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	TLogPool_Dump(self);
	TLogPool_Reset(self);
#endif /* !STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
}

#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
static void
TLogPool_DumpProgressLog(TLogPool *self)
{
	TLogPool_Dump(self);
	TLogPool_Reset(self);
}

static void
TLogPool_SetDocDoneFlag(TLogPool *self)
{
	self->fDocDone = slim_true;
}

static slim_bool
TLogPool_IsDocDone (TLogPool *self)
{
	return self->fDocDone;
}
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */

slim_bool
Log_Initialize(void)
{
	TLogPool *pool;
#ifndef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	TLog *cl;

	cl = TLog_New();
	if (!cl) {
		return slim_false;
	}
#endif /* !STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */

	pool = TLogPool_New();
	if (!pool) {
		return slim_false;
	}
#ifndef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	RegisterCurrentLog(cl);
#endif /* !STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
	RegisterLogPool(pool);
	return TLogPool_Initialize(pool, SLIM_LOGGING_BUF_SIZE);
}

void
Log_Finalize(void)
{
	TLogPool_Finalize(RefLogPool());
	TLogPool_Delete(RefLogPool());
#ifndef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	TLog_Delete(RefCurrentLog());
#endif /* !STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
}

void
Log_StartAll(void)
{
	TLogPool_StartAll(RefLogPool());
}

void
Log_EndAll(slim_int in_all_sleep)
{
	TLogPool_EndAll(RefLogPool(), in_all_sleep);
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	if (TLogPool_IsDocDone(RefLogPool())) {
		TLogPool_DumpProgressLog(RefLogPool());
	}
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
}

void
Log_StartOne(void)
{
	TLogPool_StartOne(RefLogPool());
}

void
Log_EndOne(slim_int in_id, slim_int in_result)
{
	TLogPool_EndOne(RefLogPool(), in_id, in_result);
}

void
Log_DocStart(void)
{
	TLogPool_DocStart(RefLogPool());
}

void
Log_DocDone(slim_char *in_url, slim_int in_len)
{
	TLogPool_DocDone(RefLogPool(), in_url, in_len);
#ifdef STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE
	TLogPool_SetDocDoneFlag(RefLogPool());
#endif /* STB_PATCHES_LOGGING_CRASH_AFTER_CLOSE */
}
#endif /* end SLIM_CONFIG_LOGGING_PROGRESS_TIME  */


