#ifndef _LOG_H_
#define _LOG_H_

/* start NDS */
#include "lighttpd_assert.h"
/* end NDS */
#include "server.h"

ssize_t write_all(int fd, const void* buf, size_t count);

/* start NDS */
#include <lighttpd_memman.h>
#include <lighttpd_systemutil_md5.h>
#include <lighttpd_systemtime.h>
#include <libc_ext.h>

#include <httpserver_common.h>

extern DIAG_LOG_uiSegmentId_t g_LIGHTTPD_diag_seg;

/* Macros */
#define LIGHTTPD_DEBUG_DECLARE(msg)    DIAG_DECLARE_FUNCTION(msg)
#define LIGHTTPD_DEBUG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); do{DIAG_LOG_FN_ENTRY(g_LIGHTTPD_diag_seg);}while(0)
#define LIGHTTPD_DEBUG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(g_LIGHTTPD_diag_seg, value);}while(0)
#define LIGHTTPD_DEBUG_PARAMS(msg)     do{DIAG_LOG_PARAMS(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_RETURN(msg)     do{DIAG_LOG_RETURN(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_INFO(msg)       do{DIAG_LOG_INFO(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_EVENT(msg)      do{DIAG_LOG_EVENT(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_WARN(msg)       do{DIAG_LOG_WARN(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_ERROR(msg)      do{DIAG_LOG_ERROR(g_LIGHTTPD_diag_seg, msg);}while(0)
#define LIGHTTPD_DEBUG_FATAL(msg)      do{DIAG_LOG_FATAL(g_LIGHTTPD_diag_seg, msg);}while(0)
/**/
/* end NDS */

/* Close fd and _try_ to get a /dev/null for it instead.
 * Returns 0 on success and -1 on failure (fd gets closed in all cases)
 */
int openDevNull(int fd);

int open_logfile_or_pipe(server *srv, const char* logfile);

int log_error_open(server *srv);
int log_error_close(server *srv);
int log_error_write(server *srv, const char *filename, unsigned int line, const char *fmt, ...);
int log_error_write_multiline_buffer(server *srv, const char *filename, unsigned int line, buffer *multiline, const char *fmt, ...);
int log_error_cycle(server *srv);

#endif
