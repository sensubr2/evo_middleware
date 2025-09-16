#ifndef _XTV_STUBS_H
#define _XTV_STUBS_H

#include "xtvtypes.h"

#undef XNULL
#define XNULL 0

#define DEBUG

#define MEM2STR_BATCH_SIZE 16

#define E_XDEBUG_IMPEXP_FILE_ID_LAST 1


/* from 48 */

//#define _in_
//#define _out_
//#define _in_out_
//
//typedef int XSTATUS;

extern char *funcName;

#define XDEBUG_DEFINE_GROUP_INFO(a,b)
#define XDEBUG_DEFINE_FUNC_INFO(a)
#define XDEBUG_DEFINE_FILE_INFO(a,b)
#define XDEBUG_ASSERT(b) {if (!(b)) {int i=5; i=10/(i-5);} }
#define XDEBUG_ASSERT_ZERO XDEBUG_ASSERT(1==2)
#define XDEBUG_WARN1_0(s)
#define XDEBUG_WARN1_1(s,t)

/* to make sure that mdi_logic is debug*/
#define XDEBUG_CONFIG_COMPILE_LEVEL 2
#define XDEBUG_LEVEL_NONE 1


#include <iostream>
#include <fstream>
#include <string>
using namespace std;


extern fstream LogFile;
extern char toFile[200];


#define XDEBUG_TRACE1_0(string) sprintf(toFile, string"\n"); LogFile << toFile;
#define XDEBUG_TRACE1_1(string, var1) sprintf(toFile, string"\n", var1); LogFile << toFile;
#define XDEBUG_TRACE1_2(string, var1, var2) sprintf(toFile, string"\n", var1, var2) ; LogFile << toFile;
#define XDEBUG_TRACE1_3(string, var1, var2, var3) sprintf(toFile, string"\n", var1, var2, var3); LogFile << toFile;
#define XDEBUG_TRACE1_4(string, v1, v2, v3, v4) sprintf(toFile, string"\n", v1, v2, v3, v4); LogFile << toFile;
#define XDEBUG_TRACE1_5(string, v1, v2, v3, v4, v5) sprintf(toFile, string"\n", v1, v2, v3, v4, v5); LogFile << toFile;
#define XDEBUG_TRACE1_6(string, v1, v2, v3, v4, v5, v6) sprintf(toFile, string"\n", v1, v2, v3, v4, v5, v6); LogFile << toFile;

#define XDEBUG_TRACE3_0 XDEBUG_TRACE1_0

#define XDEBUG_ERR1_0 XDEBUG_TRACE1_0
#define XDEBUG_ERR1_1 XDEBUG_TRACE1_1
#define XDEBUG_ERR1_2 XDEBUG_TRACE1_2
#define XDEBUG_ERR1_3 XDEBUG_TRACE1_3
#define XDEBUG_ERR1_4 XDEBUG_TRACE1_4
#define XDEBUG_ERR1_5 XDEBUG_TRACE1_5
#define XDEBUG_ERR1_6 XDEBUG_TRACE1_6

//#define X_OK 0
//#define X_ERROR 1
#define XDEBUG_EXIT_POINT  _myLabel:

//#define XERR_OK_GO(stat) { if (stat != X_OK) { goto _myLabel;}}
#define XERR_GO(b) { if (!(b)) { goto _myLabel;}}

#define XERR_OK_GO(stat) XERR_GO(stat == X_OK)0
#define XERR_OK_GOTO(b) XERR_OK_GO(b)
#define XERR_OK_AB(stat) {XDEBUG_ASSERT(stat==X_OK); XERR_OK_GO(stat); }0
#define XERR_OK_AB_PRINT(stat) XERR_OK_AB(stat)

#define XERR_RAISE(logicStat, error)  XERR_GO((logicStat = (error)))

#define PRVFUNC static
#define PUBFUNC
#define PKGFUNC
//typedef unsigned char    XUCHAR;     /*!< Unsigned  8 bit quantity  */
//typedef char    XCHAR;     /*!< Unsigned  8 bit quantity  */
//typedef unsigned short   XUSHORT;    /*!< Unsigned 16 bit quantity  */
//typedef unsigned long    XULONG;     /*!< Unsigned 32 bit quantity  */
//typedef long    XLONG;     /*!<  32 bit quantity  */
//typedef enum xbool
//{
//    XFALSE = 0,    /*!< FALSE */
//    XTRUE  = 1     /*!< TRUE */
//} XBOOL;
//
//typedef struct XDATA_
//{
//    XUCHAR  *data              /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ;  /*!< The data buffer */
//    XUSHORT length; /*!< The length of the data buffer */
//} XDATA;
//
///*! Pointer to constant character information and the length of the character information. This structure enables transferring data
//  which is not a null-terminated string between functions.  */
//typedef struct XCDATA_
//{
//    const XUCHAR  *data       /* \XRPC IN OUT SIZECONST(15) SIZENULL */ ; /*!< The data buffer */
//    XUSHORT length; /*!< The length of the data buffer */
//} XCDATA;
//
//


typedef struct _XI64{
//	//long DontUseIt[2];
	long long ll;
} XI64;

char* XI64ToChar(XI64 *xi64);
///*  Public: Use it */
void	XI64Set(XI64* ptarget, XI64* porigin);
////XBOOL64	XI64Equal(XI64* ptarget, XI64* porigin);
int	XI64GE(XI64* ptarget, XI64* porigin);
int	XI64Equal0(XI64* ptarget);
////XBOOL64	XI64Negative(XI64* ptarget);
void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low);
void	XI64GetLong(const XI64* ptarget, XLONG* phigh, XULONG* plow);
void	XI64Add(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin + *poffset */
void	XI64Sub(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin - *poffset */
void	XI64Div(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin / *poffset */
////void	XI64Mul(XI64* presult, XI64* porigin, XI64* poffset); /* *presult = *porigin * (*poffset) */
void	XI64ShiftL(XI64* presult, XI64* porigin, int numBits); /* *presult = *porigin << *numBits */
////void	XI64ShiftR(XI64* presult, XI64* porigin, int numBits); /* *presult = *porigin >> *numBits */
////char*	XI64ToChar(XI64* ptarget);								/* character representation, 10 based */
#define XI64GR(X,Y) !(XI64GE(Y,X))
//
///* Check bit at offset */
//#define  X_IS_BIT_SET(val,off)   (((val)&(1U<<(off)))!=0)
//
///* Set bit at offset */
//#define  X_SET_BIT(val,off)     {(val)|=(1U<<(off));}
//
///* Clear bit at offset */
//#define  X_CLR_BIT(val,off)     {(val)&=~(1U<<(off));}
//
//#define XNULL (0)
//

PKGFUNC void MEM2STR_PrintBuffer(XUCHAR* inBuff, int inBuffSize);

XSTATUS XMW_CreateVirtualPMT (XCDATA *pOriginal_pmt, XDATA *pVirtual_pmt);

/* error statuses for PDL */
#define XSTATUS_IP_IMPORT_BAD_FILE		((XSTATUS)120) /*!< @brief The function failed because of bad NFF file (version, bad syntax or semantics)*/
#define XSTATUS_IP_USER_ABORT		((XSTATUS)121) /*!< @brief The function failed because application requested abort of transaction*/
#define XSTATUS_IP_ERR_ACCESS_FORBIDDEN    ((XSTATUS)122) /*!< @brief The function failed because server refused to fulfill the request */
#define XSTATUS_IP_ERR_BAD_REQUEST      	((XSTATUS)123) /*!< @brief The function failed because server has not understood the request because of malformed syntax */
#define XSTATUS_IP_ERR_NAME_LOOKUP_FAILED 	((XSTATUS)124) /*!< @brief The function failed because name lookup failed*/
#define XSTATUS_IP_ERR_NO_DATA 		((XSTATUS)125) /*!< @brief The function failed because no more data*/
#define XSTATUS_IP_ERR_PROTO_ERROR 	((XSTATUS)126) /*!< @brief The function failed because an HTTP protocol error occurred*/
#define XSTATUS_IP_ERR_TCP_ERROR 		((XSTATUS)128) /*!< @brief The function failed because TCP error*/
#define XSTATUS_IP_ERR_CONTENT_GONE 	((XSTATUS)129) /*!< @brief The function failed because content moved to another URI*/
#define XSTATUS_IP_ERR_CONTENT_NOT_FOUND   ((XSTATUS)130) /*!< @brief The function failed because server has not found the requested URI*/
#define XSTATUS_IP_ERR_INVALID_URL         ((XSTATUS)131) /*!< @brief The function failed because of invalid URL*/
#define XSTATUS_IP_ERR_OBJECT_REDIRECTED   ((XSTATUS)132) /*!< @brief The function failed because the response to the request should be found under a different URI*/
#define XSTATUS_IP_ERR_INTERNAL 		((XSTATUS)133) /*!< @brief The function failed because of internal error */
#define XSTATUS_IP_ERR_SERVER_ERROR 	((XSTATUS)134) /*!< @brief The function failed because of an error at server */
#define XSTATUS_IP_ERR_UNSPECIFIED 	((XSTATUS)135) /*!< @brief The function failed because of some unspecified error */
#define XSTATUS_IP_ERR_IP_NETWORK_DOWN 	((XSTATUS)136) /*!< @brief The function failed because no IP network */
#define XSTATUS_IP_ERR_CONNECTION_REFUSED 	((XSTATUS)137) /*!< @brief The function failed because connection refused by server */
#define XSTATUS_IP_ERR_CONNECTION_ERROR 	((XSTATUS)138) /*!< @brief The function failed because communication problem*/
#define XSTATUS_IP_ERR_CA_BAD_CARD         ((XSTATUS)139) /*!< @brief The function failed because signing the NMT114 packets are not correct */
#define XSTATUS_IP_ERR_CA_CONTENT_ERROR     ((XSTATUS)140) /*!< @brief The function failed because CA content error */
#define XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND ((XSTATUS)141) /*!< @brief The function failed because missing OECMs at PAS*/
#define XSTATUS_IP_ERR_CA_INTERNAL          ((XSTATUS)142) /*!< @brief The function failed because the answer is with wrong signature */
#define XSTATUS_IP_ERR_SMARTCARD_ERROR	((XSTATUS)143) /*!< @brief The function failed because can not convert packet*/
	
    

#endif /*_XTV_STUBS_H */
