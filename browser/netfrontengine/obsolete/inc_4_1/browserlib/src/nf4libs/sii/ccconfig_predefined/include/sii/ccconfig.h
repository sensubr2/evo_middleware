/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_CCCONFIG_H
#define SII_CCCONFIG_H

 /*
 * Loom config
*/ 
#define SII_CONFIG_LOOM

 /*
 * Debug build config
*/ 
#ifdef SII_CONFIG_LOOM
#ifdef _DEBUG
/*#define SII_CONFIG_DEBUG*/
#endif
#endif

/*                 */
/* compiler config */
/*                 */

/*
    Configurations for architectures below are supported. 
    You can define one of them in config.h of your project or,
  
    SII_CCCONFIG_X86
    SII_CCCONFIG_SH_BE
    SII_CCCONFIG_ARM_LE
    SII_CCCONFIG_ARM_BE
    SII_CCCONFIG_POWERPC_BE

    You can specify each features below one by one. 
    You don't have to define those if you define one of symbol above.

    SII_CCCONFIG_BIGENDIAN
        Define SII_CCCONFIG_BIGENDIAN if you have a big endian processor,
        undef the symbol if you have a little endian one.

    SII_CCCONFIG_ALLOW_UNALIGNED
        Define this if your processor can write a 16 bit word or a 32 bit word 
        to the position which is not aligned. Enable if you have X86 processor.
*/

#ifdef SII_CCCONFIG_X86
#undef  SII_CCCONFIG_BIGENDIAN
#define SII_CCCONFIG_ALLOW_UNALIGNED
#endif

#ifdef SII_CCCONFIG_SH_BE
#define SII_CCCONFIG_BIGENDIAN
#undef  SII_CCCONFIG_ALLOW_UNALIGNED
#endif

#ifdef SII_CCCONFIG_ARM_LE
#undef  SII_CCCONFIG_BIGENDIAN
#undef  SII_CCCONFIG_ALLOW_UNALIGNED
#endif

#ifdef SII_CCCONFIG_ARM_BE
#define SII_CCCONFIG_BIGENDIAN
#undef  SII_CCCONFIG_ALLOW_UNALIGNED
#endif

#ifdef SII_CCCONFIG_POWERPC_BE
#define SII_CCCONFIG_BIGENDIAN
#undef  SII_CCCONFIG_ALLOW_UNALIGNED
#endif

#ifdef __cplusplus
#define SII_CCCONFIG_NIL (0)
#else
#define SII_CCCONFIG_NIL ((void *)0)
#endif

#ifdef SII_CCCONFIG_32BIT
#define SII_CCCONFIG_UI8JUST     unsigned char
#define SII_CCCONFIG_SI8         signed char
#define SII_CCCONFIG_SI16        short
#define SII_CCCONFIG_UI16        unsigned short
#define SII_CCCONFIG_SI32        int
#define SII_CCCONFIG_UI32        unsigned int
#define SII_CCCONFIG_UIADDR      unsigned int
#define SII_CCCONFIG_UICPU       unsigned int
#define SII_CCCONFIG_UICPU_BITS  (32)
#define SII_CCCONFIG_CONST       const
#define SII_CCCONFIG_STRUCTALIGN (4)
#define SII_CCCONFIG_STRUCTALIGN_LOG (2) /* log2(SII_CCCONFIG_STRUCTALIGN) */
#endif /* SII_CCCONFIG_32BIT */

/*
    SII_CCCONFIG_PEEK_nn_en(addr)
    SII_CCCONFIG_POKE_nn_en(addr,value)

    nn ... 16 | 32
    en ... NE | RE | LE | BE

    NE: native endian
    RE: reverse endian
    LE: little endian
    BE: big endian
*/

#define SII_CCCONFIG_PEEK_16_LE(a) \
    ( ((*((SII_CCCONFIG_UI8JUST *)(a) + 1)) <<  8) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a)    ))      ))
#define SII_CCCONFIG_PEEK_16_BE(a) \
    ( ((*((SII_CCCONFIG_UI8JUST *)(a)    )) <<  8) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 1))      ))
#define SII_CCCONFIG_PEEK_32_LE(a) \
    ( ((*((SII_CCCONFIG_UI8JUST *)(a) + 3)) << 24) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 2)) << 16) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 1)) <<  8) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a)    ))      ))
#define SII_CCCONFIG_PEEK_32_BE(a) \
    ( ((*((SII_CCCONFIG_UI8JUST *)(a)    )) << 24) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 1)) << 16) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 2)) <<  8) \
    | ((*((SII_CCCONFIG_UI8JUST *)(a) + 3))      ))
#define SII_CCCONFIG_POKE_16_LE(a,v)                  \
    ((*((SII_CCCONFIG_UI8JUST *)(a) + 1)              \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 8) & 0x00FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a)    )              \
      = (SII_CCCONFIG_UI8JUST)(((v)     ) & 0x00FF)))
#define SII_CCCONFIG_POKE_16_BE(a,v)                  \
    ((*((SII_CCCONFIG_UI8JUST *)(a)    )              \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 8) & 0x00FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 1)              \
      = (SII_CCCONFIG_UI8JUST)(((v)     ) & 0x00FF)))
#define SII_CCCONFIG_POKE_32_LE(a,v)                       \
    ((*((SII_CCCONFIG_UI8JUST *)(a)     )                  \
      = (SII_CCCONFIG_UI8JUST)(((v)      ) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 1)                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >>  8) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 2)                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 16) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 3)                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 24) & 0x000000FF)))
#define SII_CCCONFIG_POKE_32_BE(a,v)                       \
    ((*((SII_CCCONFIG_UI8JUST *)(a) + 3)                   \
      = (SII_CCCONFIG_UI8JUST)(((v)      ) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 2)                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >>  8) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a) + 1)                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 16) & 0x000000FF)), \
     (*((SII_CCCONFIG_UI8JUST *)(a)    )                   \
      = (SII_CCCONFIG_UI8JUST)(((v) >> 24) & 0x000000FF)))

#define SII_CCCONFIG_PEEK_16_NE(a) \
    (*(SII_CCCONFIG_UI16 *)(a))
#define SII_CCCONFIG_PEEK_32_NE(a) \
    (*(SII_CCCONFIG_UI32 *)(a))

#define SII_CCCONFIG_POKE_16_NE(a,v) \
    (*(SII_CCCONFIG_UI16 *)(a)       \
    = (SII_CCCONFIG_UI16)(v))
#define SII_CCCONFIG_POKE_32_NE(a,v) \
    (*(SII_CCCONFIG_UI32 *)(a)       \
    = (SII_CCCONFIG_UI32)(v))

#ifdef SII_CCCONFIG_BIGENDIAN
#define SII_CCCONFIG_PEEK_16_RE(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_32_RE(a) SII_CCCONFIG_PEEK_32_LE((a))
#else
#define SII_CCCONFIG_PEEK_16_RE(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_32_RE(a) SII_CCCONFIG_PEEK_32_BE((a))
#endif /* SII_CCCONFIG_BIGENDIAN */


#define SII_CCCONFIG_POKE_16_RE(a,v)           \
    (*(SII_CCCONFIG_UI16 *)(a)                  \
    = (SII_CCCONFIG_UI16)((((v) >> 8) & 0x00FF) \
                          | (((v) << 8) & 0xFF00)))
#define SII_CCCONFIG_POKE_32_RE(a,v)                \
    (*(SII_CCCONFIG_UI32 *)(a)                       \
    = (SII_CCCONFIG_UI32)((((v) >> 24) & 0x000000FF) \
                          | (((v) >>  8) & 0x0000FF00) \
                          | (((v) <<  8) & 0x00FF0000) \
                          | (((v) << 24) & 0xFF000000)))

/*
    SII_CCCONFIG_PEEK_nn_en_al(addr)
    SII_CCCONFIG_POKE_nn_en_al(addr,value)
  
    nn ... 16 | 32
    en ... NE | RE | LE | BE
    al ... AL | UA

    NE: native endian
    RE: reverse endian
    LE: little endian
    BE: big endian

    AL: address is assumed to be aligned at (nn / 8).
    UA: address is not assumed to be aligned at (nn / 8).
*/

#ifdef SII_CCCONFIG_BIGENDIAN
#ifdef SII_CCCONFIG_ALLOW_UNALIGNED

#define SII_CCCONFIG_PEEK_16_NE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_NE_UA(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_RE_AL(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_RE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_LE_AL(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_LE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_BE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_BE_UA(a) SII_CCCONFIG_PEEK_16_NE((a))

#define SII_CCCONFIG_PEEK_32_NE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_NE_UA(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_RE_AL(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_RE_UA(a)   SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_LE_AL(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_LE_UA(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_BE_AL(a)   SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_BE_UA(a)   SII_CCCONFIG_PEEK_32_NE((a))

#define SII_CCCONFIG_POKE_16_NE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_NE_UA(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_AL(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_AL(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_UA(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))

#define SII_CCCONFIG_POKE_32_NE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_NE_UA(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_AL(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_AL(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_UA(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))

#else /* !defined(SII_CCCONFIG_ALLOW_UNALIGNED) */

#define SII_CCCONFIG_PEEK_16_NE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_NE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_16_RE_AL(a) SII_CCCONFIG_PEEK_16_RE((a))
#define SII_CCCONFIG_PEEK_16_RE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_LE_AL(a) SII_CCCONFIG_PEEK_16_RE((a))
#define SII_CCCONFIG_PEEK_16_LE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_BE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_BE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))

#define SII_CCCONFIG_PEEK_32_NE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_NE_UA(a) SII_CCCONFIG_PEEK_32_BE((a))
#define SII_CCCONFIG_PEEK_32_RE_AL(a) SII_CCCONFIG_PEEK_32_RE((a))
#define SII_CCCONFIG_PEEK_32_RE_UA(a)   SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_LE_AL(a) SII_CCCONFIG_PEEK_32_RE((a))
#define SII_CCCONFIG_PEEK_32_LE_UA(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_BE_AL(a)   SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_BE_UA(a) SII_CCCONFIG_PEEK_32_BE((a))

#define SII_CCCONFIG_POKE_16_NE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_NE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_AL(a,v) SII_CCCONFIG_POKE_16_RE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_AL(a,v) SII_CCCONFIG_POKE_16_RE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))

#define SII_CCCONFIG_POKE_32_NE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_NE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_AL(a,v) SII_CCCONFIG_POKE_32_RE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_AL(a,v) SII_CCCONFIG_POKE_32_RE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))

#endif /* SII_CCCONFIG_ALLOW_UNALIGNED */
#else /* !defined(SII_CCCONFIG_BIGENDIAN) */
#ifdef SII_CCCONFIG_ALLOW_UNALIGNED

#define SII_CCCONFIG_PEEK_16_NE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_NE_UA(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_RE_AL(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_16_RE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_16_LE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_LE_UA(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_BE_AL(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_16_BE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))

#define SII_CCCONFIG_PEEK_32_NE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_NE_UA(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_RE_AL(a) SII_CCCONFIG_PEEK_32_BE((a))
#define SII_CCCONFIG_PEEK_32_RE_UA(a)   SII_CCCONFIG_PEEK_32_BE((a))
#define SII_CCCONFIG_PEEK_32_LE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_LE_UA(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_BE_AL(a)   SII_CCCONFIG_PEEK_32_BE((a))
#define SII_CCCONFIG_PEEK_32_BE_UA(a)   SII_CCCONFIG_PEEK_32_BE((a))

#define SII_CCCONFIG_POKE_16_NE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_NE_UA(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_AL(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_UA(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_AL(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))

#define SII_CCCONFIG_POKE_32_NE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_NE_UA(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_AL(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_UA(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_AL(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))

#else /* !defined(SII_CCCONFIG_ALLOW_UNALIGNED) */

#define SII_CCCONFIG_PEEK_16_NE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_NE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_RE_AL(a) SII_CCCONFIG_PEEK_16_RE((a))
#define SII_CCCONFIG_PEEK_16_RE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))
#define SII_CCCONFIG_PEEK_16_LE_AL(a) SII_CCCONFIG_PEEK_16_NE((a))
#define SII_CCCONFIG_PEEK_16_LE_UA(a) SII_CCCONFIG_PEEK_16_LE((a))
#define SII_CCCONFIG_PEEK_16_BE_AL(a) SII_CCCONFIG_PEEK_16_RE((a))
#define SII_CCCONFIG_PEEK_16_BE_UA(a) SII_CCCONFIG_PEEK_16_BE((a))

#define SII_CCCONFIG_PEEK_32_NE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_NE_UA(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_RE_AL(a) SII_CCCONFIG_PEEK_32_RE((a))
#define SII_CCCONFIG_PEEK_32_RE_UA(a)   SII_CCCONFIG_PEEK_32_BE((a))
#define SII_CCCONFIG_PEEK_32_LE_AL(a) SII_CCCONFIG_PEEK_32_NE((a))
#define SII_CCCONFIG_PEEK_32_LE_UA(a) SII_CCCONFIG_PEEK_32_LE((a))
#define SII_CCCONFIG_PEEK_32_BE_AL(a) SII_CCCONFIG_PEEK_32_RE((a))
#define SII_CCCONFIG_PEEK_32_BE_UA(a) SII_CCCONFIG_PEEK_32_BE((a))

#define SII_CCCONFIG_POKE_16_NE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_NE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_AL(a,v) SII_CCCONFIG_POKE_16_RE((a),(v))
#define SII_CCCONFIG_POKE_16_RE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_AL(a,v) SII_CCCONFIG_POKE_16_NE((a),(v))
#define SII_CCCONFIG_POKE_16_LE_UA(a,v) SII_CCCONFIG_POKE_16_LE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_AL(a,v) SII_CCCONFIG_POKE_16_RE((a),(v))
#define SII_CCCONFIG_POKE_16_BE_UA(a,v) SII_CCCONFIG_POKE_16_BE((a),(v))

#define SII_CCCONFIG_POKE_32_NE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_NE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_AL(a,v) SII_CCCONFIG_POKE_32_RE((a),(v))
#define SII_CCCONFIG_POKE_32_RE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_AL(a,v) SII_CCCONFIG_POKE_32_NE((a),(v))
#define SII_CCCONFIG_POKE_32_LE_UA(a,v) SII_CCCONFIG_POKE_32_LE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_AL(a,v) SII_CCCONFIG_POKE_32_RE((a),(v))
#define SII_CCCONFIG_POKE_32_BE_UA(a,v) SII_CCCONFIG_POKE_32_BE((a),(v))

#endif /* SII_CCCONFIG_ALLOW_ALIGN */
#endif /* SII_CCCONFIG_LITTLEENDIAN */

#endif
