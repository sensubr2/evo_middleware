/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_random.h
//	Purpose	:
//	History :
//				2008-03-06 created by X.J.MENG.
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_HAVEGE_H
#define XYSSL_HAVEGE_H

#ifdef __cplusplus
extern "C"{
#endif

/////////////////////////////////////////////////////////////////////////
///////                     Api for CIPLUS                     //////////
/////////////////////////////////////////////////////////////////////////
//randomizer
unsigned long SM_SoftRandomizer(unsigned char *i_pseed,
								unsigned long  i_useedlen,
								unsigned long i_udatalen,
								unsigned char *o_pdata);

#ifdef __cplusplus
}
#endif

#endif /* havege.h */
