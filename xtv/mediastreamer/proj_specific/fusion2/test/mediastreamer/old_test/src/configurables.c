#include "test_chain.h"


TEST_CHANNEL_DESCRIPTOR TEST_CHAIN_Grid[] =
{
    {
	"don't use this entry!",     /* don't use entry 0 of array */
	{0, 0, 0,                    /* don't use entry 0 of array */
	 TEST_STREAM_TYPE_INVALID,   /* don't use entry 0 of array */
	 TEST_ENCODING_TYPE_INVALID, /* don't use entry 0 of array */	
	 0,                          /* don't use entry 0 of array */	
	 0}                          /* don't use entry 0 of array */	
    },
    {
	"kzarim",                   /* channel name */
	{10, 11, 0,                /* pids */
	 TEST_STREAM_TYPE_DSS,      /* stream type */
	 TEST_ENCODING_TYPE_MPEG2,  /* encoding type */
	 974000,
	 20000000}
    },
    {
	"italian stuff",            /* channel name */
	{20, 21, 20,                /* pids */
	 TEST_STREAM_TYPE_DSS,      /* stream type */
	 TEST_ENCODING_TYPE_MPEG2,  /* encoding type */
	 974000,
	 20000000}
    },
    {
	"stupid blonde",            /* channel name */
	{17, 20, 0,                 /* pids */
	 TEST_STREAM_TYPE_ATSC_AC3, /* stream type */
	 TEST_ENCODING_TYPE_MPEG2,  /* encoding type */
	 701000, /* xpnd 52 */
	 -1} /* no symbol rate in atsc */
    },
    {
	"shopping",                 /* channel name */
	{33, 36, 0,                 /* pids */
	 TEST_STREAM_TYPE_ATSC_AC3, /* stream type */
	 TEST_ENCODING_TYPE_MPEG2,  /* encoding type */
	 701000, /* xpnd 52 */
	 -1} /* no symbol rate in atsc */
    },
    {
	"sports",                   /* channel name */
	{201, 258, 0,               /* pids */
	 TEST_STREAM_TYPE_AVC,      /* stream type */
	 TEST_ENCODING_TYPE_MPEG4,  /* encoding type */
	 1691700 /*1061000*/,
	 20000000}
    },
    {
	"nice brunet",              /* channel name */
	{4112, 4113, 0,             /* pids */
	 TEST_STREAM_TYPE_AVC,      /* stream type */
	 TEST_ENCODING_TYPE_MPEG4,  /* encoding type */
	 1691700 /*1061000*/,
	 20000000}
    },
    {
	"MPEG2 HD",                 /* channel name */
	{40, 41, 0,                 /* pids */
	 TEST_STREAM_TYPE_DSS_HD,   /* stream type */
	 TEST_ENCODING_TYPE_MPEG2,  /* encoding type */
	 1032320,
	 20000000}
    },
    {
	"MPEG4 Scrambled",                 /* channel name */
	{4112, 4114, 4113,                 /* pids */
	 TEST_STREAM_TYPE_AVC,   /* stream type */
	 TEST_ENCODING_TYPE_MPEG4,  /* encoding type */
	 1754000,
	 20000000}
    }
};



/* ird serial number used which is requested by verifier (may vary from box to box) */
unsigned long TEST_CHAIN_IrdSerialNumber =  /* 0x4670D894 */ 0xffffffff;

