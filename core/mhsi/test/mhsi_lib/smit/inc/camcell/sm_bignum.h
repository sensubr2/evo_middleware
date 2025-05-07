/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_bignum.h
//	Purpose	:
//	History :
//				2008-03-06 created by X.J.MENG.
//              2012-08-10 Modified by Jollen Wang
//
---------------------------------------------------------------------------*/

#ifndef XYSSL_BIGNUM_H
#define XYSSL_BIGNUM_H

#include "sm_crypto.h"
#ifdef __cplusplus
extern "C"{
#endif

//#define _MODEXP_TO_RAM		//将模幂运算核心部分移至RAM运行，减少运行时间
#define _MODEXP_HARD      	//使用硬件实现模幂运算，只在sm1660实现

#define MPI_CHK(f) if((ret = f) != 0) goto cleanup

typedef unsigned long t_int;

// Initialize one or more mpi
void SM_MpiInit(mpi *X, ...);

// Unallocate one or more mpi
void SM_MpiFree(mpi *X, ...);

// Enlarge to the specified number of limbs
int SM_MpiGrow(mpi *X, int nblimbs);

// Copy the contents of Y into X
int SM_MpiCopy(mpi *X, mpi *Y);

// Swap the contents of X and Y
void SM_MpiSwap(mpi *X, mpi *Y);

// Set value from integer
int SM_MpiLset(mpi *X, int z);

// Return the number of least significant bits
int SM_MpiLsb(mpi *X);

// Return the number of most significant bits
int SM_MpiMsb(mpi *X);

// Return the total size in bytes
int SM_MpiSize(mpi *X);

// Import X from unsigned binary data, big endian
int SM_MpiReadBinary(mpi *X, unsigned char *buf, int buflen);

// Export X into unsigned binary data, big endian
int SM_MpiWriteBinary(mpi *X, unsigned char *buf, int buflen);

// Left-shift: X <<= count
int SM_MpiShiftL(mpi *X, int count);

// Right-shift: X >>= count
int SM_MpiShiftR(mpi *X, int count);

// Compare signed values
int SM_MpiCmp(mpi *X, mpi *Y);

// Compare signed values
int SM_MpiInt(mpi *X, int z);

// Signed addition: X = A + B
int SM_MpiAddMpi(mpi *X, mpi *A, mpi *B);

// Signed substraction: X = A - B
int SM_MpiSubMpi(mpi *X, mpi *A, mpi *B);

// Signed addition: X = A + b
int SM_MpiAddInt(mpi *X, mpi *A, int b);

// Baseline multiplication: X = A * b
int SM_MpiMulInt(mpi *X, mpi *A, t_int b);
// Signed substraction: X = A - b
int SM_MpiSubInt(mpi *X, mpi *A, int b);
// Baseline multiplication: X = A * B
int SM_MpiMulMpi(mpi *X, mpi *A, mpi *B);
#if 0
// Division by mpi: A = Q * B + R
int mpi_div_mpi( mpi *Q, mpi *R, mpi *A, mpi *B );
#endif
// Division by int: A = Q * b + R
int SM_MpiDivInt(mpi *Q, mpi *R, mpi *A, int b);

// Modulo: R = A mod B
int SM_MpiModMpi(mpi *R, mpi *A, mpi *B);

// Modulo: r = A mod b
int mpi_mod_int(t_int *r, mpi *A, int b);


// Sliding-window exponentiation: X = A^E mod N
int SM_MpiExpMod(mpi *X, mpi *A, mpi *E, mpi *N, mpi *_RR);

// Greatest common divisor: G = gcd(A, B)
int SM_MpiGcd( mpi *G, mpi *A, mpi *B );

#ifdef __cplusplus
}
#endif

#endif /* bignum.h */
