#ifndef __nds_xstd_h__
#define __nds_xstd_h__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>
	
#if defined(__linux__) && !defined(__NDS_FOS_REF_PLATFORM__)

//typedef int64_t xint64_t;
//typedef uint64_t xuint64_t;
typedef signed long long xint64_t;
typedef unsigned long long xuint64_t;
#elif defined(STBS)

#if defined (CROSSNT)

typedef signed long long xint64_t;
typedef unsigned long long xuint64_t;

#else

typedef signed __int64 xint64_t;
typedef unsigned __int64 xuint64_t;

#endif

#else /*OS20 and other platforms which doesnt support native 64 bit integer support.*/
typedef struct
{
	int32_t high;
	uint32_t low;
} xint64_t;

typedef struct
{
	uint32_t high;
	uint32_t low;
} xuint64_t;
#endif



extern const xint64_t i64zero;
extern const xint64_t i64one;
extern const xint64_t i64minus_one;
extern const xuint64_t u64zero;
extern const xuint64_t u64one;

extern int32_t xint64_t_high(const xint64_t * origin);
extern uint32_t xint64_t_low(const xint64_t * origin);
extern xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low);
extern xint64_t xint64_t_add(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_sub(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_mult(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_div(const xint64_t * const a, const xint64_t * const b);
extern int xint64_t_cmp(const xint64_t * const a, const xint64_t * const b);

extern uint32_t xuint64_t_high(const xuint64_t * origin);
extern uint32_t xuint64_t_low(const xuint64_t * origin);
extern xuint64_t u32_to_xuint64_t(uint32_t origin_high, uint32_t origin_low);
extern xuint64_t xuint64_t_add(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_sub(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_mult(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_div(const xuint64_t * const a, const xuint64_t * const b);
extern int xuint64_t_cmp(const xuint64_t * const a, const xuint64_t * const b);

#define IS_ZERO(aVal)       (! xint64_t_cmp((const xint64_t * const)aVal, &i64zero))
#define IS_ONE(aVal)        (! xint64_t_cmp((const xint64_t * const)aVal, &i64one))
#define IS_MINUS_ONE(aVal)  (! xint64_t_cmp(aVal, &i64minus_one))

#ifdef __cplusplus
};
#endif

#endif /* __nds_xstd_h__ */



