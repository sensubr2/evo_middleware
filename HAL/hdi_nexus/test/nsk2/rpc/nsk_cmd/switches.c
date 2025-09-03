#include <memory.h>

#define ALG_AES    0
#define ALG_DES    1
#define ALG_TDES   2

#define SUBALG_ECB   0
#define SUBALG_CBC   1
#define SUBALG_CTR   2

#if 0
#define DES_ECB_CLR_CLR     0x13
#define DES_CBC_SCTE52_IV2  0x14
#define DES_CBC_SCTE52_IV1  0x15
#define DES_CBC_CLR_CLR     0x19
#define TDES_ECB_CLR_CLR    0x25
#define TDES_CBC_SCTE52_IV2 0x26
#define TDES_CBC_SCTE52_IV1 0x27
#define TDES_CBC_CLR_CLR    0x2B
#define AES_ECB_CLR_CLR     0x36
#define AES_CTR             0x40
#define AES_CBC_CTS_IV2     0x37
#define AES_CBC_CTS_CLR     0x39
#define AES_CBC_SCTE52_IV2  0x3A
#define AES_CBC_SCTE52_CLR  0x3C
#define AES_CBC_CLR_CLR     0x3F
#define RC4                 0x50
#else
#define DES_ECB_CLR_CLR     1
#define DES_CBC_SCTE52_IV1  2
#define DES_CBC_SCTE52_IV2  3
#define DES_CBC_CLR_CLR     4
#define TDES_ECB_CLR_CLR    5
#define TDES_CBC_SCTE52_IV1 6
#define TDES_CBC_SCTE52_IV2 7
#define TDES_CBC_CLR_CLR    8
#define AES_ECB_CLR_CLR     9
#define AES_CBC_CTS_IV1     10
#define AES_CBC_CTS_CLR     11
#define AES_CBC_SCTE52_IV1  12
#define AES_CBC_SCTE52_CLR  13
#define AES_CBC_CLR_CLR     14
#define RC4_64              15
#define AES_CTR             16
#endif

int getSwitches(int alg, unsigned char switches[12], int *useNsk, unsigned char *key_size)
{
	memset(switches, 0, 12);
	switches[5] = 0x03;   /* bits 0 and 1 (allow encrypt and decrypt) */
	*useNsk = 1;
	switch (alg)
	{
	case DES_ECB_CLR_CLR:
		switches[7] = (ALG_DES << 4) | (SUBALG_ECB << 1);
        *key_size = 8;
		break;
	case DES_CBC_SCTE52_IV2:
		switches[7] = (ALG_DES << 4) | (SUBALG_CBC << 1);
        *key_size = 8;
		break;
	case DES_CBC_SCTE52_IV1:
		switches[7] = (ALG_DES << 4) | (SUBALG_CBC << 1);
        *key_size = 8;
		break;
	case DES_CBC_CLR_CLR:
		switches[7] = (ALG_DES << 4) | (SUBALG_CBC << 1);
        *key_size = 8;
		break;
	case TDES_ECB_CLR_CLR:
		switches[7] = (ALG_TDES << 4) | (SUBALG_ECB << 1);
        *key_size = 16;
		break;
	case TDES_CBC_SCTE52_IV2:
		switches[7] = (ALG_TDES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case TDES_CBC_SCTE52_IV1:
		switches[7] = (ALG_TDES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case TDES_CBC_CLR_CLR:
		switches[7] = (ALG_TDES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case AES_ECB_CLR_CLR:
		switches[7] = (ALG_AES << 4) | (SUBALG_ECB << 1);
        *key_size = 16;
		break;
	case AES_CTR:
		switches[7] = (ALG_AES << 4) | (SUBALG_CTR << 1);
        *key_size = 16;
		break;
	case AES_CBC_CTS_IV1:
		switches[7] = (ALG_AES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case AES_CBC_CTS_CLR:
		switches[7] = (ALG_AES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case AES_CBC_SCTE52_IV1:
		switches[7] = (ALG_AES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case AES_CBC_SCTE52_CLR:
		switches[7] = (ALG_AES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case AES_CBC_CLR_CLR:
		switches[7] = (ALG_AES << 4) | (SUBALG_CBC << 1);
        *key_size = 16;
		break;
	case RC4_64:
		*useNsk = 0;
		break;
	default:
		return (0);  
	}
	return (1);   
}
