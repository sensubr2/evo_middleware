LINT_ERRORS_ONLY /* Exclude function with variable number of arguments because it is a wrapper on an open source function */


#ifndef UPNP_LOGS_H
#define UPNP_LOGS_H

#include "upnpconfig.h"

#include <diag_log.h>
#include <diag_common.h>
#include <diag_config.h>


/* UPNP DIAG ID */
extern DIAG_LOG_uiSegmentId_t diag_upnp;

#ifdef _DIAG_TO_PRINTF
#define UPNP_LOG_INFO(STR)              do { printf("INFO:");printf STR; printf("\n"); } while (0)
#define UPNP_LOG_FATAL(STR)             do { printf("FATAL:");printf STR; printf("\n"); } while (0)
#define UPNP_LOG_ERROR(STR)             do { printf("ERROR:");printf STR; printf("\n"); } while (0)
#define UPNP_LOG_EVENT(STR)             do { printf("EVENT:");printf STR; printf("\n"); } while (0)
#define UPNP_LOG_WARN(STR)              do { printf("WARN:");printf STR; printf("\n"); } while (0)

/* macro to indicate entry in a function */
#define UPNP_LOG_FN_ENTRY(funct_Name) do { printf(" => "); printf (funct_Name); printf("\n"); } while (0)

/* macro to indicate output in a function */
#define UPNP_LOG_FN_EXIT(status) do { printf(" <= %d\n",status);} while (0)

/* macro to indicate parameters taken by a function */
#define UPNP_LOG_PARAMS(param) do { printf("PARAM:");printf param; printf("\n"); } while (0)

#define UPNP_LOG_RETURN(STR)              do {printf("<=");printf STR; printf("\n"); } while (0)

#else

#define UPNP_LOG_INFO(STR)              do {DIAG_LOG_INFO(diag_upnp ,STR);} while (0)
#define UPNP_LOG_FATAL(STR)              do {DIAG_LOG_FATAL(diag_upnp ,STR);} while (0)
#define UPNP_LOG_ERROR(STR)              do {DIAG_LOG_ERROR (diag_upnp ,STR);} while (0)
#define UPNP_LOG_EVENT(STR)              do {DIAG_LOG_EVENT(diag_upnp ,STR);} while (0)
#define UPNP_LOG_WARN(STR)              do {DIAG_LOG_WARN(diag_upnp ,STR);} while (0)

/* macro to indicate entry in a function */
#define UPNP_LOG_FN_ENTRY(funct_Name) DIAG_DECLARE_FUNCTION((funct_Name));\
DIAG_LOG_FN_ENTRY(diag_upnp)

/* macro to indicate output in a function */
#define UPNP_LOG_FN_EXIT(status) do {DIAG_LOG_FN_EXIT(diag_upnp,status);} while (0)

/* macro to indicate parameters taken by a function */
#define UPNP_LOG_PARAMS(param) do {DIAG_LOG_PARAMS(diag_upnp,param);} while (0)

#define UPNP_LOG_RETURN(STR)              do {DIAG_LOG_RETURN(diag_upnp ,STR);} while (0)

#endif

#endif

LINT_RESTORE
