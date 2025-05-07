#ifndef _SDLM_H_
#define _SDLM_H_

#include "sdlm_if.h"

#ifdef __cplusplus
extern "C" {
#endif

#if 1
#include <syslog.h>
#define SDLM_ERROR(fmt, rest...)    syslog(LOG_ERR, "ERRR " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#define SDLM_WARN(fmt, rest...)    syslog(LOG_WARNING, "WARN " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#define SDLM_NOTICE(fmt, rest...)    syslog(LOG_NOTICE, "NOTC " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#define SDLM_INFO(fmt, rest...)    syslog(LOG_INFO, "INFO " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#define SDLM_DEBUG(fmt, rest...)    syslog(LOG_DEBUG, "DEBG " __FILE__ "[%d],%s: " fmt, __LINE__, __FUNCTION__, ## rest);
#define SDLM_DEBUG2(fmt, rest...)    syslog(LOG_DEBUG, fmt, ## rest);
#else
#include <stdio.h>
#define SDLM_ERROR(fmt, rest...)    printf("ERRR " __FILE__ "[%d],%s: " fmt "\n", __LINE__, __FUNCTION__, ## rest);
#define SDLM_WARN(fmt, rest...)    printf("WARN " __FILE__ "[%d],%s: " fmt "\n", __LINE__, __FUNCTION__, ## rest);
#define SDLM_NOTICE(fmt, rest...)    printf("NOTC " __FILE__ "[%d],%s: " fmt "\n", __LINE__, __FUNCTION__, ## rest);
#define SDLM_INFO(fmt, rest...)    printf("INFO " __FILE__ "[%d],%s: " fmt "\n", __LINE__, __FUNCTION__, ## rest);
#define SDLM_DEBUG(fmt, rest...)    printf("DEBG " __FILE__ "[%d],%s: " fmt "\n", __LINE__, __FUNCTION__, ## rest);
#define SDLM_DEBUG2(fmt, rest...)    printf(fmt, ## rest);

#endif

/*
typedef struct
{
    char url[256];
    char pkgId[256];
    char pkgVer[256];
    char fcid[64];
    char ver[64];
    char imgtype[16];
    char bankerTarget[8];
    bool rebootNeeded;

    char stb_jid[81];
    char svr_jid[81];
} vscvt_t;*/

#define VSCVT_SAVE_PATH "/mnt/flash/vscvt.json"

//sdlm_stat_t sdlm_process_vscvt (const char* buf, bool persist);
vscvt_t* get_newcvt_store_ptr(void);

#ifdef __cplusplus
}
#endif


#endif // _SDLM_H_
