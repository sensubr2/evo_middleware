#ifdef MH_CORE_4_0_TTXT
#include "fusion2core.h"
#endif

#include "cappres_ttx_hamming.h"

static const unsigned char  _unham8[256] =
{
  (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x01, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x01, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07,
  (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x00, (unsigned char)0xFF, (unsigned char)0x00,
  (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x03, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07,
  (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07, (unsigned char)0xFF, (unsigned char)0x07, (unsigned char)0x07, (unsigned char)0x07,
  (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x0D, (unsigned char)0xFF,
  (unsigned char)0x06, (unsigned char)0x06, (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07,
  (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09,
  (unsigned char)0x02, (unsigned char)0x02, (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x03, (unsigned char)0xFF,
  (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x03, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x03, (unsigned char)0xFF, (unsigned char)0x03, (unsigned char)0xFF, (unsigned char)0x03, (unsigned char)0x03,
  (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0x04, (unsigned char)0x04, (unsigned char)0x04, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07,
  (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0x05, (unsigned char)0x05, (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05,
  (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x03, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x01, (unsigned char)0xFF, (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09,
  (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0x0A, (unsigned char)0x0A, (unsigned char)0x0A, (unsigned char)0xFF,
  (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0xFF, (unsigned char)0x00, (unsigned char)0x0D, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0x0B, (unsigned char)0x0B, (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B,
  (unsigned char)0x0C, (unsigned char)0x0C, (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x0D, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x07,
  (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x0D, (unsigned char)0xFF, (unsigned char)0x0D, (unsigned char)0xFF, (unsigned char)0x0D, (unsigned char)0x0D,
  (unsigned char)0x06, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x0D, (unsigned char)0xFF,
  (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09, (unsigned char)0xFF, (unsigned char)0x09, (unsigned char)0x09, (unsigned char)0x09,
  (unsigned char)0xFF, (unsigned char)0x02, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x0A, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09,
  (unsigned char)0x08, (unsigned char)0x08, (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09,
  (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x0B, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x03, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0C, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x04, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x09,
  (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x0F, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x0F, (unsigned char)0xFF,
  (unsigned char)0x08, (unsigned char)0xFF, (unsigned char)0xFF, (unsigned char)0x05, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x0D, (unsigned char)0xFF,
  (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x0F, (unsigned char)0xFF, (unsigned char)0x0E, (unsigned char)0x0E, (unsigned char)0xFF, (unsigned char)0x0E
};


CAPPRES_APIDEF( int )
CAPPRES_TTX_hamm8( const unsigned char*  p )
{
  unsigned char  c = _unham8[ p[0] ];
  unsigned int result;

  if ( c & (unsigned char)0x40 )
    {return -1;}
  result = c & (unsigned int)15;
  return ((int)result);
}


CAPPRES_APIDEF( int )
CAPPRES_TTX_hamm16( const unsigned char*  p )
{
  unsigned char  a = _unham8[ p[0] ];
  unsigned char  b = _unham8[ p[1] ];

  if ( (a|b) & (unsigned char)0x40 )
    {return -1;}

  /*return ((int)(a + ((unsigned int)16*b)));*/
  return((int)a +(16*(int)b));
}


static const char _hamm24par[3][256] =
{
  {
     0, 33, 34,  3, 35,  2,  1, 32, 36,  5,  6, 39,  7, 38, 37,  4,
    37,  4,  7, 38,  6, 39, 36,  5,  1, 32, 35,  2, 34,  3,  0, 33,
    38,  7,  4, 37,  5, 36, 39,  6,  2, 35, 32,  1, 33,  0,  3, 34,
     3, 34, 33,  0, 32,  1,  2, 35, 39,  6,  5, 36,  4, 37, 38,  7,
    39,  6,  5, 36,  4, 37, 38,  7,  3, 34, 33,  0, 32,  1,  2, 35,
     2, 35, 32,  1, 33,  0,  3, 34, 38,  7,  4, 37,  5, 36, 39,  6,
     1, 32, 35,  2, 34,  3,  0, 33, 37,  4,  7, 38,  6, 39, 36,  5,
    36,  5,  6, 39,  7, 38, 37,  4,  0, 33, 34,  3, 35,  2,  1, 32,
    40,  9, 10, 43, 11, 42, 41,  8, 12, 45, 46, 15, 47, 14, 13, 44,
    13, 44, 47, 14, 46, 15, 12, 45, 41,  8, 11, 42, 10, 43, 40,  9,
    14, 47, 44, 13, 45, 12, 15, 46, 42, 11,  8, 41,  9, 40, 43, 10,
    43, 10,  9, 40,  8, 41, 42, 11, 15, 46, 45, 12, 44, 13, 14, 47,
    15, 46, 45, 12, 44, 13, 14, 47, 43, 10,  9, 40,  8, 41, 42, 11,
    42, 11,  8, 41,  9, 40, 43, 10, 14, 47, 44, 13, 45, 12, 15, 46,
    41,  8, 11, 42, 10, 43, 40,  9, 13, 44, 47, 14, 46, 15, 12, 45,
    12, 45, 46, 15, 47, 14, 13, 44, 40,  9, 10, 43, 11, 42, 41,  8
  }, {
     0, 41, 42,  3, 43,  2,  1, 40, 44,  5,  6, 47,  7, 46, 45,  4,
    45,  4,  7, 46,  6, 47, 44,  5,  1, 40, 43,  2, 42,  3,  0, 41,
    46,  7,  4, 45,  5, 44, 47,  6,  2, 43, 40,  1, 41,  0,  3, 42,
     3, 42, 41,  0, 40,  1,  2, 43, 47,  6,  5, 44,  4, 45, 46,  7,
    47,  6,  5, 44,  4, 45, 46,  7,  3, 42, 41,  0, 40,  1,  2, 43,
     2, 43, 40,  1, 41,  0,  3, 42, 46,  7,  4, 45,  5, 44, 47,  6,
     1, 40, 43,  2, 42,  3,  0, 41, 45,  4,  7, 46,  6, 47, 44,  5,
    44,  5,  6, 47,  7, 46, 45,  4,  0, 41, 42,  3, 43,  2,  1, 40,
    48, 25, 26, 51, 27, 50, 49, 24, 28, 53, 54, 31, 55, 30, 29, 52,
    29, 52, 55, 30, 54, 31, 28, 53, 49, 24, 27, 50, 26, 51, 48, 25,
    30, 55, 52, 29, 53, 28, 31, 54, 50, 27, 24, 49, 25, 48, 51, 26,
    51, 26, 25, 48, 24, 49, 50, 27, 31, 54, 53, 28, 52, 29, 30, 55,
    31, 54, 53, 28, 52, 29, 30, 55, 51, 26, 25, 48, 24, 49, 50, 27,
    50, 27, 24, 49, 25, 48, 51, 26, 30, 55, 52, 29, 53, 28, 31, 54,
    49, 24, 27, 50, 26, 51, 48, 25, 29, 52, 55, 30, 54, 31, 28, 53,
    28, 53, 54, 31, 55, 30, 29, 52, 48, 25, 26, 51, 27, 50, 49, 24
  }, {
    63, 14, 13, 60, 12, 61, 62, 15, 11, 58, 57,  8, 56,  9, 10, 59,
    10, 59, 56,  9, 57,  8, 11, 58, 62, 15, 12, 61, 13, 60, 63, 14,
     9, 56, 59, 10, 58, 11,  8, 57, 61, 12, 15, 62, 14, 63, 60, 13,
    60, 13, 14, 63, 15, 62, 61, 12,  8, 57, 58, 11, 59, 10,  9, 56,
     8, 57, 58, 11, 59, 10,  9, 56, 60, 13, 14, 63, 15, 62, 61, 12,
    61, 12, 15, 62, 14, 63, 60, 13,  9, 56, 59, 10, 58, 11,  8, 57,
    62, 15, 12, 61, 13, 60, 63, 14, 10, 59, 56,  9, 57,  8, 11, 58,
    11, 58, 57,  8, 56,  9, 10, 59, 63, 14, 13, 60, 12, 61, 62, 15,
    31, 46, 45, 28, 44, 29, 30, 47, 43, 26, 25, 40, 24, 41, 42, 27,
    42, 27, 24, 41, 25, 40, 43, 26, 30, 47, 44, 29, 45, 28, 31, 46,
    41, 24, 27, 42, 26, 43, 40, 25, 29, 44, 47, 30, 46, 31, 28, 45,
    28, 45, 46, 31, 47, 30, 29, 44, 40, 25, 26, 43, 27, 42, 41, 24,
    40, 25, 26, 43, 27, 42, 41, 24, 28, 45, 46, 31, 47, 30, 29, 44,
    29, 44, 47, 30, 46, 31, 28, 45, 41, 24, 27, 42, 26, 43, 40, 25,
    30, 47, 44, 29, 45, 28, 31, 46, 42, 27, 24, 41, 25, 40, 43, 26,
    43, 26, 25, 40, 24, 41, 42, 27, 31, 46, 45, 28, 44, 29, 30, 47
  }
};


static const char  _hamm24err[64] =
{
  0, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1,
  1, 1, 1, 1, 1, 1, 1, 1,

  0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0,
  1, 1, 1, 1, 1, 1, 1, 1
};


static const signed char  _hamm24cor[64] =
{
  -1, -1, -1, -1, -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1,
  -1, -1, -1, -1, -1, -1, -1, -1,

  -1, -1, -1,  0, -1,  1,  2,  3,
  -1,  4,  5,  6,  7,  8,  9, 10,
  -1, 11, 12, 13, 14, 15, 16, 17,
  -1, -1, -1, -1, -1, -1, -1, -1
};


CAPPRES_APIDEF( int )
CAPPRES_TTX_hamm24( const unsigned char* p )
{
  unsigned char  a, b, c;
  unsigned int result,result2;
  unsigned char result_char;
  int            val, par, bit;

  a = p[0];
  b = p[1];
  c = p[2];

  result = (((unsigned int)a >> 2) &  (unsigned int)1) |
        (((unsigned int)a >> 3) & (unsigned int)14) ;
        
  result2 = ((b & (unsigned int)127) << (unsigned int)4)  |
        ((c & (unsigned int)127) << (unsigned int)11);
  result =   result | result2;
  val = (int)result;

#if 1
  result_char = (unsigned char)_hamm24par[0][a] ^
        (unsigned char)_hamm24par[1][b] ^
           (unsigned char)_hamm24par[2][c];
  par = (int)result_char;

  if ( _hamm24err[par] )
    {return -1;}

  bit = _hamm24cor[par];
  if ( bit >= 0 )
    {
        result = ((unsigned int)val)^((unsigned int)1 << (unsigned int)bit);
        val = (int)result;
    }
#endif

  return val;
}
