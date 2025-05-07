#ifndef CWB_FRIEND
#define CWB_FRIEND

#include <stdio.h>
#include "system_common.h"

typedef int32_t             Int32;
typedef int16_t             Int;
typedef	int8_t		          Int8;
typedef int16_t		          Int16;
/*typedef int64_t             Int64;*/
typedef struct _Int64		    Int64;

typedef uint8_t	  Card8;
typedef uint16_t	Card16;
typedef uint32_t	Card32;

typedef void      Void;
typedef char      *String;
typedef char      Char;

typedef uint8_t   Boolean;
typedef uint8_t   Bit8;

struct _Int64
	{
		Int32	  high;
		Card32	low;
	};


#define TRUE      1
#define FALSE     0

 
#endif
