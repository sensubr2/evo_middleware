/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_dh.h
//	Purpose	:
//	History :
//				2008-03-06 created by X.J.MENG.
//              2012-08-10 Modified by Jollen Wang
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_DH_H
#define XYSSL_DH_H

#ifdef __cplusplus
extern "C"{
#endif

/////////////////////////////////////////////////////////////////////////
///////                     Api for CIPLUS                     //////////
/////////////////////////////////////////////////////////////////////////
unsigned long SM_SoftDhExchange(unsigned char *i_py, unsigned long  i_uylen,
                                unsigned char *i_pp, unsigned long  i_uplen,
                                unsigned char *i_pdata, unsigned long  i_udatalen,
                                unsigned char *o_pdata, unsigned long *o_udatalen);

#ifdef __cplusplus
}
#endif

#endif
