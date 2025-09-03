#ifndef __DIAGOUT_H__
#define __DIAGOUT_H__

UBYTE nexus_shim_compId;

/* these are Xdebug severity levels */
#define SEVERITY_FATAL         ((ULONG)(0x0)) /* Anything from which the STB cannot recover */
#define SEVERITY_CRITICAL      ((ULONG)(0x1)) /* Critical errors from which there is no recovery code */
#define SEVERITY_WARNING       ((ULONG)(0x2)) /* Intended for errors from which the component can recover */
#define SEVERITY_LOW_REPORT    ((ULONG)(0x5)) /* For normal trace messages (this is called DEBUG) */

#define COMP_ID		nexus_shim_compId
#define INS_LOCAL	__FILE__,__FUNCTION__,__LINE__

unsigned int APIDebug(UBYTE comp_id, char *file_name, char *func_name, ULONG line, ULONG severity, const char *msg, ...);

#define NEXUS_SHIM_MSG(X) 	APIDebug X
#define NEXUS_SHIM_WRN(X) 	APIDebug X
#define NEXUS_SHIM_ERR(X) 	APIDebug X

#endif /* __DIAGOUT_H__ */

