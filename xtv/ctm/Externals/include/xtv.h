#ifndef __XTV_H__
#define __XTV_H__

#include <xtvtypes.h>

/************************************************************************/
/* Dummy XTV interface                                               */
/************************************************************************/
#ifdef _MSC_VER
#define XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
//#define XTVSER_CONFIG_PROJECT_SKY_PLUS
//#define XTVSER_CONFIG_XTV_ROADMAP_6
#define OPENTV
#define NATIVE

// <Configuration name="HERMES">
#ifndef HERMES
#define HERMES
#else
#define CTM_MW_OTV
#endif /* HERMES */

#define XTVSER_CONFIG_PLATFORM_HERMES
#define XTVFS_CONFIG_POSIX_IO
#define NON_POSIX
#define MEM_ALLOC_STATIC
#define ENABLE_DISKCOPY

#endif /* _MSC_VER */

#ifdef CTM_MW_OTV
#define bool obull
#define class oclass
#define private oprivate
#define new onew
#define u_int64 ou_int64
#endif /* CTM_MW_OTV */

#undef IN
#undef OUT
#undef HIWORD
#undef LOWORD
#undef HIBYTE
#undef LOBYTE
#undef FILE_READ_DATA
#undef FILE_WRITE_DATA
#undef DI_MASK
#undef ERROR

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <xporting.h>
#ifdef CTM_MW_OTV
#include <opentvx_cpp.h>
#endif /* CTM_MW_OTV */
#include <xtv1_037.h>
#include <xtvser_common.h>
#include <xinfo.h>
#include <xtvhd.h>

#ifdef __cplusplus
}
#endif /* __cplusplus */

#undef u_int64
#undef new
#undef private
#undef class
#undef bool

#endif /* __XTV_H__ */
