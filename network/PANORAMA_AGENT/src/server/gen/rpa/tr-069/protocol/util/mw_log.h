#ifndef __MW_LOG_H__
#define __MW_LOG_H__

#include "pan_common.h"

#define DEBUG_LPANIC(format, ...)   ({ PANOS_DECLARE_FUNCTION(__FUNCTION__); PANOS_LOG_FATAL(format, ##__VA_ARGS__); -1;})
#define DEBUG_LERR(format, ...)	 ({ PANOS_DECLARE_FUNCTION(__FUNCTION__); PANOS_LOG_ERROR(format, ##__VA_ARGS__); -1;})
#define DEBUG_LWARN(format, ...)	({ PANOS_DECLARE_FUNCTION(__FUNCTION__); PANOS_LOG_WARN(format, ##__VA_ARGS__); -1;})
#define DEBUG_LNOTICE(format, ...)  ({ PANOS_DECLARE_FUNCTION(__FUNCTION__); PANOS_LOG_INFO(format, ##__VA_ARGS__); -1;})
#define DEBUG_LMILES(format, ...)   ({ PANOS_DECLARE_FUNCTION(__FUNCTION__); PANOS_LOG_INFO(format, ##__VA_ARGS__); -1;})
#define DEBUG_LINFO				 DEBUG_LNOTICE
#define DEBUG_LDEBUG				DEBUG_LNOTICE
#define DEBUG_LENTER(format, ...)   PANOS_DECLARE_FUNCTION(format);PANOS_LOG_FN_ENTER()
#define DEBUG_LEXIT(format, ...)	({ \
											PANOS_DECLARE_FUNCTION(__FUNCTION__); \
											PANOS_LOG_RETURN(format, ##__VA_ARGS__); \
											-1;\
									 })

#define DEBUG_level				 DEBUG_LERR
#define DEBUG_severity			  DEBUG_LERR

#define LENTER					  (0)
#define LMILES					  (0)


#define rg_error(__lev, fmt, ...)   DEBUG_##__lev(fmt, ##__VA_ARGS__)
#define rg_error_full			   rg_error
#define rg_perror				   rg_error 
#define rg_error_f				  rg_error 

#endif /* __MW_LOG_H__ */

