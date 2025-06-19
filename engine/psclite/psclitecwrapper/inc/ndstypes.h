/***************************************************************************/
/* NDSTYPES.H                                                  */
/* ----------                                                */
/* Description: Standard NDS typedefs for all applications and libraries   */
/*                                                                         */
/***************************************************************************/

/****************************************************************************/
/*                                                                          */
/*  Modification History                                                    */
/*  --------------------                                                    */
/*  10.12.96 - Changed declaration of NDS_STATUS from NDS_BYTE to NDS_USHORT. (Raquel)  */
/*  12.07.97 - Removed all old and multiplatform definitions. (Leonid)      */
/*                                                                          */
/****************************************************************************/


#ifndef  H_NDSTYPES                   /* Check if included          */
#define  H_NDSTYPES

/***************************************************************************/
/* Type Definitions (New definitions of basic types)                       */
/***************************************************************************/
typedef  char                 NCHAR;
typedef  unsigned char        NUCHAR;
typedef  unsigned char        NDS_BYTE;
typedef  unsigned char        NDS_UBYTE;
typedef  short                NSHORT;
typedef  unsigned short       NUSHORT;
typedef  unsigned short       NDS_USHORT;
typedef  long                 NLONG;
typedef  unsigned long        NULONG;
typedef  unsigned long        NDS_ULONG;

typedef  NDS_USHORT               NDS_STATUS;        /* Added RAQUEL */
typedef  NDS_STATUS               NSTATUS;
typedef  unsigned char        NDS_BOOLEAN;       /* Added RAQUEL */
typedef  NDS_BOOLEAN              NBOOL;

typedef  float                NFLOAT;

typedef  NCHAR                *NSTRING;
typedef  void                 *NDATA;        /* Undefined memory           */

#define STATUS_OK          0
#define STATUS_FAIL        1

#define NDS_TRUE               1
#define NDS_FALSE              0

#define NTRUE              NDS_TRUE
#define NFALSE             NDS_FALSE

#define NWEXPORT

#endif
