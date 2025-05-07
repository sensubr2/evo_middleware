/*****************************************************************************
 *
 *  tsbidi90.c - Implements bidirectional algorithm and bidi-releated properties
 *                  as per Unicode 9.0 specfication
 *
 *  Copyright (C) 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsbidi.h"

#ifndef TS_NO_BIDIRECTIONAL
#ifdef TS_NO_BIDIRECTIONAL_6_2

#include "tsunicde.h"
#include "tsbiddat90.h"


#ifndef TS_IS_ODD
#define TS_IS_ODD(x) ((x & 0x01) != 0)
#endif

#ifndef TS_IS_EVEN
#define TS_IS_EVEN(x) ((x & 0x01) == 0)
#endif

#define TS_BIDI_MAX_EMBEDDING_LEVEL 125

#define TS_BIDI_BRACKET_MAX_STACK_DEPTH 63

/* #define TS_BIDI_DEBUG */
/* #define TS_BIDI_USE_FAKE_PROPERTIES */

#ifdef TS_BIDI_DEBUG
#define TS_BIDI_DEBUG_MSG(x) TS_PRINTF_DEBUG(x)
#define TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex) \
        TS_BIDI_DEBUG_printLevels(textObj, startIndex, endIndex); \
        TS_BIDI_DEBUG_printTypes(textObj, startIndex, endIndex); \
        TS_BIDI_DEBUG_printDirs(textObj, startIndex, endIndex);
#else
#define TS_BIDI_DEBUG_MSG(x)
#define TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex)
#endif /* TS_BIDI_DEBUG */


#ifdef TS_BIDI_USE_FAKE_PROPERTIES
#define GET_BIDI_CHAR_TYPE(c) TS_BIDI_DEBUG_getBidiCharType(c)
#define IS_MIRRORED(c) TS_BIDI_DEBUG_isMirrored(c)
#else
#define GET_BIDI_CHAR_TYPE(c) TsUnicode_getBidiCharType(c)
#define IS_MIRRORED(c) TsUnicode_isMirrored(c)
#endif /* TS_BIDI_USE_FAKE_PROPERTIES */

#ifdef TS_BIDI_USE_FAKE_PROPERTIES
static TsBool
TS_BIDI_DEBUG_isMirrored(TsUInt32 c)
{
    TsBool isMirrored;

    /* This routine is intended for use only during the debugging process. */

    /* This routine is a fake version of the routine to determine if a unicode
       character is mirrored. It is intended to allow the code to mimic the
       behavior of UniBook's "Bidi Algorithm Sample". */

    switch(c)
    {
        case '(':
        case ')':
        case '<':
        case '>':
            isMirrored = TRUE;
            break;
        default:
            isMirrored = FALSE;
            break;
    }

    return isMirrored;
}

static TsBidiCharClass
TS_BIDI_DEBUG_getBidiCharType(TsUInt32 c)
{
    TsBidiCharClass charClass;

    /* This routine is intended for use only during the debugging process. */

    /* This routine is a fake version of the routine to determine a Unicode
       character's bidi class. It is intended to allow the code to mimic the
       behavior of UniBook's "Bidi Algorithm Sample". */

    if(((c >= 'a') && (c <= 'z')) || (c == 0x0004))
    {
        charClass = TS_BIDI_L;
    } else if(((c >= 'G') && (c <= 'J')) || (c == 0x0005))
    {
        charClass = TS_BIDI_R;
    } else if((c >= '0') && (c <= '5'))
    {
        charClass = TS_BIDI_EN;
    } else if(c == '/')
    {
        charClass = TS_BIDI_ES;
    } else if((c == '#') || (c == '$') || (c == '%') || (c == '+') || (c == '-'))
    {
        charClass = TS_BIDI_ET;
    } else if((c >= '6') && (c <= '9'))
    {
        charClass = TS_BIDI_AN;
    } else if ((c ==',') || (c == '.') || (c == ':'))
    {
        charClass = TS_BIDI_CS;
    } else if (c == '|')
    {
        charClass = TS_BIDI_B;
    } else if (c == '_')
    {
        charClass = TS_BIDI_S;
    } else if ((c == 0x0C /* FORM FEED */) || (c == 0x15 /* NAK */) || (c == ' '))
    {
        charClass = TS_BIDI_WS;
    } else if ((c == '!') || (c == '"') || (c == '&') || (c == '\'') || (c == '(') || (c == ')') ||
        (c == '*') || (c == ';') || (c == '<') || (c == '>') || (c == '=') || (c == '?') || (c == '@') ||
        (c == '\\') || (c == 0x7F /* DELETE */))
    {
        charClass = TS_BIDI_ON;
    } else if (c == '[')
    {
        charClass = TS_BIDI_LRE;
    } else if (c == '{')
    {
        charClass = TS_BIDI_LRO;
    } else if ((c >= 'A') && (c <= 'F'))
    {
        charClass = TS_BIDI_AL;
    } else if (c == ']')
    {
        charClass = TS_BIDI_RLE;
    } else if (c == '}')
    {
        charClass = TS_BIDI_RLO;
    } else if ((c == 0x12 /* DEVICE CONTROL 2 */) || (c == '^'))
    {
        charClass = TS_BIDI_PDF;
    } else if (c == '`')
    {
        charClass = TS_BIDI_NSM;
    } else if (c == '~')
    {
        charClass = TS_BIDI_BN;
    } else if (c >= 'K' && c <= 'N')
    {
        charClass = TS_BIDI_RLI;
    }else if (c >= 'O' && c <= 'R')
    {
        charClass = TS_BIDI_LRI;
    }else if (c >= 'S' && c <= 'V')
    {
        charClass = TS_BIDI_FSI;
    }else if (c >= 'W' && c <= 'Z')
    {
        charClass = TS_BIDI_PDI;
    }else
    {
        /* TS_BIDI_DEBUG_MSG("Error: unable to correctly assign a class to: U+%04lx\n", c)); */
        charClass = TS_BIDI_WS;
    }

    return charClass;
}
#endif

#ifdef TS_BIDI_DEBUG
static TsVoid TS_BIDI_DEBUG_printType(TsBidiCharClass bidiType)
{
    /* This routine is intended for use only during the debugging process. */

    switch(bidiType)
    {
        case TS_BIDI_L:
            TS_BIDI_DEBUG_MSG(("L   "));
            break;
        case TS_BIDI_R:
            TS_BIDI_DEBUG_MSG(("R   "));
            break;
        case TS_BIDI_EN:
            TS_BIDI_DEBUG_MSG(("EN  "));
            break;
        case TS_BIDI_ES:
            TS_BIDI_DEBUG_MSG(("ES  "));
            break;
        case TS_BIDI_ET:
            TS_BIDI_DEBUG_MSG(("ET  "));
            break;
        case TS_BIDI_AN:
            TS_BIDI_DEBUG_MSG(("AN  "));
            break;
        case TS_BIDI_CS:
            TS_BIDI_DEBUG_MSG(("CS  "));
            break;
        case TS_BIDI_B:
            TS_BIDI_DEBUG_MSG(("B   "));
            break;
        case TS_BIDI_S:
            TS_BIDI_DEBUG_MSG(("S   "));
            break;
        case TS_BIDI_WS:
            TS_BIDI_DEBUG_MSG(("WS  "));
            break;
        case TS_BIDI_ON:
            TS_BIDI_DEBUG_MSG(("ON  "));
            break;
        case TS_BIDI_LRE:
            TS_BIDI_DEBUG_MSG(("LRE "));
            break;
        case TS_BIDI_LRO:
            TS_BIDI_DEBUG_MSG(("LRO "));
            break;
        case TS_BIDI_AL:
            TS_BIDI_DEBUG_MSG(("AL  "));
            break;
        case TS_BIDI_RLE:
            TS_BIDI_DEBUG_MSG(("RLE "));
            break;
        case TS_BIDI_RLO:
            TS_BIDI_DEBUG_MSG(("RLO "));
            break;
        case TS_BIDI_PDF:
            TS_BIDI_DEBUG_MSG(("PDF "));
            break;
        case TS_BIDI_NSM:
            TS_BIDI_DEBUG_MSG(("NSM "));
            break;
        case TS_BIDI_BN:
            TS_BIDI_DEBUG_MSG(("BN  "));
            break;
        case TS_BIDI_LRI:
            TS_BIDI_DEBUG_MSG(("LRI  "));
            break;
        case TS_BIDI_RLI:
            TS_BIDI_DEBUG_MSG(("RLI  "));
            break;
        case TS_BIDI_FSI:
            TS_BIDI_DEBUG_MSG(("FSI  "));
            break;
        case TS_BIDI_PDI:
            TS_BIDI_DEBUG_MSG(("PDI  "));
            break;
        default:
            TS_PRINTF_DEBUG(("ERROR: encountered unexpected sentinel value.\n"));
            TS_ASSERT(0);
            break;
    }
    return;
}

static TsVoid TS_BIDI_DEBUG_printDir(TsBidiCharClass bidiType)
{
    /* This routine is intended for use only during the debugging process. */

    switch(bidiType)
    {
        case TS_BIDI_R:
        case TS_BIDI_AL:
            TS_BIDI_DEBUG_MSG(("<"));
            break;

        case TS_BIDI_L:
            TS_BIDI_DEBUG_MSG((">"));
            break;
        default:
            TS_BIDI_DEBUG_MSG(("-"));
            break;
    }
    return;
}

static TsVoid TS_BIDI_DEBUG_printTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 index;

    /* This routine is intended for use only during the debugging process. */

    TS_BIDI_DEBUG_MSG(("Types:     "));
    for(index = startIndex; index <= endIndex; index++)
    {
        TS_BIDI_DEBUG_printType((TsBidiCharClass)textObj->getType(textObj, index));
    }
    TS_BIDI_DEBUG_MSG(("\n"));
    return;
}

static TsVoid TS_BIDI_DEBUG_printDirs(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 index;

    /* This routine is intended for use only during the debugging process. */

    TS_BIDI_DEBUG_MSG(("Dirs:      "));
    for(index = startIndex; index <= endIndex; index++)
    {
        TS_BIDI_DEBUG_printDir((TsBidiCharClass)textObj->getType(textObj, index));
    }
    TS_BIDI_DEBUG_MSG(("\n"));
    return;
}

static TsVoid TS_BIDI_DEBUG_printLevels(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 i;
    TsUInt8  level;
    TsUInt8  maxLevel;

    /* This routine is intended for use only during the debugging process. */

    maxLevel = 0;
    for(i = startIndex; i <= endIndex; i++)
    {
        level = textObj->getLevel(textObj, i);
        if(level > maxLevel)
            maxLevel = level;
    }

    TS_BIDI_DEBUG_MSG(("Levels:    "));
    for(i = startIndex; i <= endIndex; i++)
    {
        level = textObj->getLevel(textObj, i);
        if(maxLevel > 0x0F)
        {
            TS_BIDI_DEBUG_MSG(("%02X ", level));
        }
        else
        {
            TS_BIDI_DEBUG_MSG(("%01X", level));
        }
    }
    TS_BIDI_DEBUG_MSG(("\n"));
    return;
}

#endif /* TS_BIDI_DEBUG */

static TsBool
isEmbeddingOrOverrideCode(TsBidiCharClass bidiType)
{
    /* This routine returns TRUE if the bidi type is directional embedding code,
       a directional override code, a directional format pop, or a boundary
       neutral code. */
    
    TsBool isEmbeddingOrOverride;
    switch(bidiType)
    {
        case TS_BIDI_RLE:
        case TS_BIDI_LRE:
        case TS_BIDI_RLO:
        case TS_BIDI_LRO:
        case TS_BIDI_PDF:
        case TS_BIDI_BN:
            isEmbeddingOrOverride = TRUE;
            break;
        default:
            isEmbeddingOrOverride = FALSE;
            break;
    }
    return isEmbeddingOrOverride;
}

static TsBool
isIsolateCode(TsBidiCharClass bidiType)
{
    /* This routine returns TRUE if the bidi type is directional isolate code. */
    TsBool isIsolate;
    switch(bidiType)
    {
        case TS_BIDI_RLI:
        case TS_BIDI_LRI:
        case TS_BIDI_FSI:
        case TS_BIDI_PDI:
            isIsolate = TRUE;
            break;
        default:
            isIsolate = FALSE;
            break;
    }
    return isIsolate;
}


static TsBool
isIsolateInitiator(TsBidiCharClass bidiType)
{
    /* This routine returns TRUE if the bidi type is isolate code except isolate pop PDI */
    TsBool isIsolateInit;
    switch(bidiType)
    {
        case TS_BIDI_RLI:
        case TS_BIDI_LRI:
        case TS_BIDI_FSI:
            isIsolateInit = TRUE;
            break;
        default:
            isIsolateInit = FALSE;
            break;
    }
    return isIsolateInit;
}

static TsBool
isStrongRTLType(TsBidiCharClass bidiType)
{
    TsBool isStrongRTL;

    /* This routine returns TRUE if the bidi type is a strong right-to-left
       type (but NOT an override type!), and FALSE otherwise. */

    switch(bidiType)
    {
        case TS_BIDI_R:
        case TS_BIDI_AL:
            isStrongRTL = TRUE;
            break;
        default:
            isStrongRTL = FALSE;
            break;
    }
    return isStrongRTL;
}

static TsBool
affectsBidiLevels(TsBidiCharClass bidiType)
{
    /* This routine returns TRUE if the bidi type will affect bidi levels. */

    TsBool affectsLevels;
    switch(bidiType)
    {
        case TS_BIDI_AL:
        case TS_BIDI_AN:
        case TS_BIDI_LRE:
        case TS_BIDI_LRO:
        case TS_BIDI_LRI:
        case TS_BIDI_R:
        case TS_BIDI_RLE:
        case TS_BIDI_RLO:
        case TS_BIDI_RLI:
        case TS_BIDI_FSI:
            affectsLevels = TRUE;
            break;
        default:
            affectsLevels = FALSE;
            break;
    }
    return affectsLevels;
}

static TsBool
isStrongLTRType(TsBidiCharClass bidiType)
{
    TsBool isStrongLTR;

    /* This routine returns TRUE if the bidi type is a strong right-to-left
       type (but NOT an override type!), and FALSE otherwise. */

    switch(bidiType)
    {
        case TS_BIDI_L:
            isStrongLTR = TRUE;
            break;
        default:
            isStrongLTR = FALSE;
            break;
    }
    return isStrongLTR;
}

static TsBool
isStrongType(TsBidiCharClass bidiType)
{
    TsBool isStrong;

    /* This routine returns TRUE if the bidi type is a strong directional
       type (but NOT an override type!), and FALSE otherwise. */

    switch(bidiType)
    {
        case TS_BIDI_R:
        case TS_BIDI_AL:
        case TS_BIDI_L:
            isStrong = TRUE;
            break;
        default:
            isStrong = FALSE;
            break;
    }

    return isStrong;
}

static TsBool
isNeutralType(TsBidiCharClass bidiType)
{
    TsBool isNeutral;

    /* This routine returns TRUE if the bidi type is neutral with respect to
       direction, FALSE otherwise. */

    switch(bidiType)
    {
        case TS_BIDI_B:
        case TS_BIDI_S:
        case TS_BIDI_WS:
        case TS_BIDI_ON:
        case TS_BIDI_LRI:
        case TS_BIDI_RLI:
        case TS_BIDI_PDI:
        case TS_BIDI_FSI:
            isNeutral = TRUE;
            break;
        default:
            isNeutral = FALSE;
    }
    return isNeutral;
}

static TsBidiCharClass
getDirectionFromType(TsBidiCharClass bidiType)
{
    TsBidiCharClass directionType;

    switch(bidiType)
    {
        case TS_BIDI_L:
        case TS_BIDI_LRE:
        case TS_BIDI_LRO:
            directionType = TS_BIDI_L;
            break;

        case TS_BIDI_R:
        case TS_BIDI_AL:
        case TS_BIDI_RLE:
        case TS_BIDI_RLO:
        case TS_BIDI_EN:
        case TS_BIDI_AN:
            directionType = TS_BIDI_R;
            break;
        case TS_BIDI_ES:
        case TS_BIDI_ET:
        case TS_BIDI_CS:
        case TS_BIDI_B:
        case TS_BIDI_S:
        case TS_BIDI_WS:
        case TS_BIDI_ON:
        case TS_BIDI_PDF:
        case TS_BIDI_NSM:
        case TS_BIDI_BN:
        case TS_BIDI_LRI:
        case TS_BIDI_RLI:
        case TS_BIDI_PDI:
        case TS_BIDI_FSI:
        default:
            directionType = TS_BIDI_ON;
            TS_PRINTF_DEBUG(("ERROR: unexpected neutral type: "));
#ifdef TS_BIDI_DEBUG
            TS_BIDI_DEBUG_printType(bidiType);
#else
            TS_PRINTF_DEBUG(("%ud\n", bidiType));
#endif /* TS_BIDI_DEBUG */
            TS_PRINTF_DEBUG(("\n"));
            TS_ASSERT(0);
            break;
    }
    return directionType;
}

static TsBool
assignDirectionalTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 i;
    TsUInt32 currChar;
    TsBool affectsLevels;

    TsBidiCharClass currType;

    /* This routine assigns the bidi directional types associated with the text.

       It returns TRUE if an character that would affect bidi levels is encountered,
       FALSE otherwise.

       If the return value is FALSE, it should be safe to skip the rest of the
       bidi process, since the text is all left-to-right. */

    affectsLevels = FALSE;

    /* assigns directional types */
    for(i=startIndex; i <= endIndex; i++)
    {
        currChar = textObj->getChar(textObj, i);
        currType = GET_BIDI_CHAR_TYPE(currChar);
        textObj->setType(textObj, i, (TsUInt8)currType);
        if((affectsBidiLevels(currType)) ||
            (textObj->getOverride(textObj, i) == TS_RTL_DIRECTION))
        {
            affectsLevels = TRUE;
        }
    }
    return affectsLevels;
}

static TsUInt32
findEndOfLevelRun(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 endIndex,
    TsInt32 startOfRunIndex
)
{
    TsInt32 index;
    TsInt32 endOfRunIndex;
    TsUInt8  currLevel;
    TsUInt8  runLevel;
    TsBidiCharClass currType;

    /* This routine finds the end of the current run of text with the same level. */

    index = startOfRunIndex;
    runLevel = textObj->getLevel(textObj, index);
    endOfRunIndex = endIndex; /* tentative value */
    do
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
        if(!isEmbeddingOrOverrideCode(currType))
        {
            currLevel = textObj->getLevel(textObj, index);
            if(currLevel != runLevel)
            {
                endOfRunIndex = index - 1;
                break;
            }
        }
        index++;
    } while (index <= endIndex);

    return endOfRunIndex;
}

static TsUInt8 getNextLevel(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 index,
    TsInt32 endOfParaIndex,
    TsUInt8 paragraphEmbeddingLevel
)
{
    TsBidiCharClass currType;
    TsInt32 localIndex;
    TsUInt8 currLevel, nextLevel;

    localIndex = index;
    nextLevel = paragraphEmbeddingLevel; /* tentative value */
    while(localIndex <= endOfParaIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, localIndex);
        currLevel = textObj->getLevel(textObj, localIndex);
        if(!isEmbeddingOrOverrideCode(currType))
        {
            nextLevel = currLevel;
            break;
        }
        localIndex++;
    }

    return nextLevel;
}

static TsUInt8 findParagraphImplicitEmbeddingLevel(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 index;
    TsBidiCharClass currType;
    TsInt8 isolateCount = 0;
    TsUInt8  level;

    /* Implements rules P2 & P3 */

    /*
    P2. In each paragraph, find the first character of type L, AL, or R while skipping over any characters between an 
        isolate initiator and its matching PDI or, if it has no matching PDI, the end of the paragraph.

        Note that:

            1. Because paragraph separators delimit text in this algorithm, the character found by this rule will generally 
                be the first strong character after a paragraph separator or at the very beginning of the text.
            2. The characters between an isolate initiator and its matching PDI are ignored by this rule because a directional 
                isolate is supposed to have the same effect on the ordering of the surrounding text as a neutral character, and
                the rule ignores neutral characters.
            3. The characters between an isolate initiator and its matching PDI are ignored by this rule even if the depth 
                limit (as defined in rules X5a through X5c below) prevents the isolate initiator from raising the embedding 
                level. This is meant to make the rule easier to implement.
            4. Embedding initiators (but not the characters within the embedding) are ignored in this rule.
    P3. If a character is found in P2 and it is of type AL or R, then set the paragraph embedding level to one; 
        otherwise, set it to zero.

    Note that when a higher-level protocol specifies the paragraph level, it is
    not necessary to apply rules P2 and P3.
    */

    level = 0;
    for(index = startIndex; index <= endIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
        
        if (isIsolateInitiator(currType))
        {
            isolateCount++;
            continue;
        }
        else if ((isolateCount > 0) && (currType == TS_BIDI_PDI))
        {
            isolateCount--;
        }

        if (isolateCount <= 0)
        {
            if(isStrongRTLType(currType))
            {
                level = 1;
                break;
            } else if(isStrongLTRType(currType))
            {
                level = 0;
                break;
            }
        }
    }
    return level;
}


static TsUInt8 leastGreaterOddEmbeddingLevel(TsUInt8 currLevel)
{
    TsUInt8 newLevel;

    /* This routine returns the next odd level that is greater than the level
       that was passed to it. */

    if(TS_IS_ODD(currLevel))
    {
        newLevel = currLevel + 2;
    } else /* TS_IS_EVEN() */
    {
        newLevel = currLevel + 1;
    }

    return newLevel;
}


static TsUInt8 leastGreaterEvenEmbeddingLevel(TsUInt8 currLevel)
{
    TsUInt8 newLevel;

    /* This routine returns the next even level that is greater than the level
       that was passed to it. */

    if(TS_IS_ODD(currLevel))
    {
        newLevel = currLevel + 1;
    } else /* TS_IS_EVEN() */
    {
        newLevel = currLevel + 2;
    }

    return newLevel;
}

static TsVoid pushLevelAndOverrideAndIsolate(
    TS_CONST TsBidiStackObj * stackObj,
    TsUInt8 level,
    TsUInt8 override,
    TsUInt8 isolate
)
{
    TsBool successfullPush;
    TsUInt8 temp;

    /* This routine pushes a triplet of values (level, override, isolate) onto the stack.
       If only partial values can be pushed on the stack due to stack overflow,
       it pops the partiasl values that were pushed so that the stack will remain in sync
       with respect to the pair-wise pop sequence. */

    successfullPush = stackObj->push(stackObj, level);

    if(successfullPush)
    {
        successfullPush = stackObj->push(stackObj, override);
        if (successfullPush)
        {
            successfullPush = stackObj->push(stackObj, isolate);
            if(successfullPush == FALSE)
            {
                /* If we failed to push remaining values, pop the pushed values
                so the stack does not have only partial values of triplet on it. */
                (void)stackObj->pop(stackObj, &temp);
                (void)stackObj->pop(stackObj, &temp);
            }
        }
        else
        {
            /* If we failed to push remaining values, pop the pushed values
            so the stack does not have only partial values of triplet on it. */
            (void)stackObj->pop(stackObj, &temp);
        }
    }
    return;
}

static TsVoid popLevelAndOverrideAndIsolate(
    TS_CONST TsBidiStackObj * stackObj,
    TsUInt8 *level,
    TsUInt8 *theOverride,
    TsUInt8 *theIsolate
)
{
    TsUInt8 tempLevel, tempOverride, tempIsolate;
    TsBool successfulPop;

    /* This routine pops a triplet of values (level, override, isolate) off the stack.
       If either of the two pops were unsuccessful, it leaves (level, override) unchanged */

    successfulPop = stackObj->pop(stackObj, &tempIsolate);
    if(successfulPop)
    {
        successfulPop = stackObj->pop(stackObj, &tempOverride);
        if (successfulPop)
        {
            successfulPop = stackObj->pop(stackObj, &tempLevel);
            if(successfulPop)
            {
                *level = (TsUInt8)tempLevel;
                *theOverride = tempOverride;
                *theIsolate = tempIsolate;
            }
        }
    }
    return;
}

static TsVoid clearLevelAndOverrideStack(
    TS_CONST TsBidiStackObj * stackObj
)
{
    /* This routine clears the stack by popping until the stack is empty. */

    TsUInt8 item;
    TsBool  successfulPop;

    do
    {
        successfulPop = stackObj->pop(stackObj, &item);
    } while(successfulPop);
    return;
}

static TsVoid processExplicitTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TS_CONST TsBidiStackObj * stackObj,
    TsUInt8  paragraphEmbeddingLevel
)
{
    TsUInt8  currEmbeddingLevel;
    TsUInt8  newEmbeddingLevel;
    TsUInt8  higherLevelProtocolDirectionalOverride;
    TsInt32 index;
    TsBidiCharClass currType;
    TsUInt16 overflowIsolateCounter = 0;
    TsUInt16 overflowEmbeddingCounter = 0;
    TsUInt16 validIsolateCounter = 0;
    TsUInt8  numStackEntries = 0;
    TsUInt8  directionalOverride;
    TsUInt8  directionalIsolate;

    /* Implements rules X1-X9 */
    TS_BIDI_DEBUG_MSG(("processExplicitTypes()\n"));
    /*

X1. At the beginning of a paragraph, perform the following steps:

    1. Set the stack to empty.
    2. Push onto the stack an entry consisting of the paragraph embedding level, a neutral directional override status, 
       and a false directional isolate status.
    3. Set the overflow isolate count to zero.
    4. Set the overflow embedding count to zero.
    5. Set the valid isolate count to zero.
    6. Process each character iteratively, applying rules X2 through X8. 
    7. Only embedding levels from 0 through 125 are valid in this phase. 
    
    (Note that in the resolution of levels in rules I1 and I2, the maximum embedding level of 126 can be reached.)

    */
    currEmbeddingLevel = paragraphEmbeddingLevel;
    directionalOverride = TS_NEUTRAL_DIRECTION;
    directionalIsolate = 0;

    pushLevelAndOverrideAndIsolate(stackObj, currEmbeddingLevel, directionalOverride, directionalIsolate);
    numStackEntries++;

    /*lint -e{850}*/
    for(index=startIndex; index <= endIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
        higherLevelProtocolDirectionalOverride = textObj->getOverride(textObj, index);

        newEmbeddingLevel = currEmbeddingLevel;
        switch(currType)
        {
            /*

            X2. With each RLE, perform the following steps:

                1. Compute the least odd embedding level greater than the embedding level of the last entry on the 
                   directional status stack.
                2. If this new level would be valid, and the overflow isolate count and overflow embedding count 
                   are both zero, then this RLE is valid. Push an entry consisting of the new embedding level, 
                   neutral directional override status, and false directional isolate status onto the directional status 
                   stack.
                3. Otherwise, this is an overflow RLE. If the overflow isolate count is zero, increment the overflow 
                   embedding count by one. Leave all other variables unchanged.
                
                For example, assuming the overflow counts are both zero, level 0 ? 1; levels 1, 2 ? 3; levels 3, 4 ? 5; 
                    and so on. At max_depth or if either overflow count is non-zero, the level remains the same 
                    (overflow RLE).

            */
            case TS_BIDI_RLE:
                newEmbeddingLevel = leastGreaterOddEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL && overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                    directionalIsolate = 0;
                    pushLevelAndOverrideAndIsolate(stackObj, currEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                }
                else if (overflowIsolateCounter == 0)
                        overflowEmbeddingCounter++;
                break;
            /*

            X3. With each LRE, perform the following steps:

                1. Compute the least even embedding level greater than the embedding level of the last entry 
                   on the directional status stack.
                2. If this new level would be valid, and the overflow isolate count and overflow embedding 
                   count are both zero, then this LRE is valid. Push an entry consisting of the new embedding 
                   level, neutral directional override status, and false directional isolate status onto the 
                   directional status stack.
                3. Otherwise, this is an overflow LRE. If the overflow isolate count is zero, increment the 
                   overflow embedding count by one. Leave all other variables unchanged.
                
                For example, assuming the overflow counts are both zero, levels 0, 1 ? 2; levels 2, 3 ? 4; 
                levels 4, 5 ? 6; and so on. At max_depth or max_depth-1 (which, being even, would have to
                go to max_depth+1) or if either overflow count is non-zero, the level remains the same (overflow LRE).

            */
            case TS_BIDI_LRE:
                newEmbeddingLevel = leastGreaterEvenEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL && overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                    directionalIsolate = 0;
                    pushLevelAndOverrideAndIsolate(stackObj, currEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                }
                else if (overflowIsolateCounter == 0)
                        overflowEmbeddingCounter++;
                break;
            /*

            Explicit Overrides

                An explicit directional override sets the embedding level in the same way the explicit 
                embedding formatting characters do, but also changes the bidirectional character type 
                of affected characters to the override direction.

            */

            /*

            X4. With each RLO, perform the following steps:

                1. Compute the least odd embedding level greater than the embedding level of the last entry 
                   on the directional status stack.
                2. If this new level would be valid, and the overflow isolate count and overflow embedding 
                   count are both zero, then this RLO is valid. Push an entry consisting of the new embedding 
                   level, right-to-left directional override status, and false directional isolate status onto 
                   the directional status stack.
                3. Otherwise, this is an overflow RLO. If the overflow isolate count is zero, increment the 
                   overflow embedding count by one. Leave all other variables unchanged.

            */

            case TS_BIDI_RLO:
                newEmbeddingLevel = leastGreaterOddEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL && overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_RTL_DIRECTION;
                    directionalIsolate = 0;
                    pushLevelAndOverrideAndIsolate(stackObj, currEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                }
                else if (overflowIsolateCounter == 0)
                        overflowEmbeddingCounter++;
                break;
            /*

            X5. With each LRO, perform the following steps:

                1. Compute the least even embedding level greater than the embedding level of the last entry 
                   on the directional status stack.
                2. If this new level would be valid, and the overflow isolate count and overflow embedding 
                   count are both zero, then this LRO is valid. Push an entry consisting of the new embedding 
                   level, left-to-right directional override status, and false directional isolate status 
                   onto the directional status stack.
                3. Otherwise, this is an overflow LRO. If the overflow isolate count is zero, increment the 
                   overflow embedding count by one. Leave all other variables unchanged.

            */
            case TS_BIDI_LRO:
                newEmbeddingLevel = leastGreaterEvenEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL&& overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_LTR_DIRECTION;
                    directionalIsolate = 0;
                    pushLevelAndOverrideAndIsolate(stackObj, currEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                }
                else if (overflowIsolateCounter == 0)
                        overflowEmbeddingCounter++;
                break;
             /* 
                
                Isolates
             
             */   
             /* 
             
             X5a. With each RLI, perform the following steps:

                1. Set the RLI's embedding level to the embedding level of the last entry on the 
                   directional status stack.
                2. If the directional override status of the last entry on the directional status 
                   stack is not neutral, reset the current character type from RLI to L if the override 
                   status is left-to-right, and to R if the override status is right-to-left.
                3. Compute the least odd embedding level greater than the embedding level of the last 
                   entry on the directional status stack.
                4. If this new level would be valid and the overflow isolate count and the overflow 
                   embedding count are both zero, then this RLI is valid. Increment the valid isolate 
                   count by one, and push an entry consisting of the new embedding level, neutral 
                   directional override status, and true directional isolate status onto the directional status stack.
                5. Otherwise, this is an overflow RLI. Increment the overflow isolate count by one, and leave all 
                   other variables unchanged.
             */
             
            case TS_BIDI_RLI:
                if (directionalOverride == TS_LTR_DIRECTION)
                    textObj->setType(textObj, index, TS_BIDI_L);
                else if(directionalOverride == TS_RTL_DIRECTION)
                    textObj->setType(textObj, index, TS_BIDI_R);
                
                newEmbeddingLevel = leastGreaterOddEmbeddingLevel(currEmbeddingLevel);
                
                /* RLI and LRI get the embedding level of text before them not new embedding levels */
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL&& overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                    directionalIsolate = 1;
                    pushLevelAndOverrideAndIsolate(stackObj, newEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                    validIsolateCounter++;
                }
                else
                {
                    overflowIsolateCounter++;
                }
                break;
                
              /* 
             
             X5b. With each LRI, perform the following steps:

                1. Set the LRI's embedding level to the embedding level of the last entry on 
                   the directional status stack.
                2. If the directional override status of the last entry on the directional status 
                   stack is not neutral, reset the current character type from LRI to L if the override 
                   status is left-to-right, and to R if the override status is right-to-left.
                3. Compute the least even embedding level greater than the embedding level of the last 
                   entry on the directional status stack.
                4. If this new level would be valid and the overflow isolate count and the overflow embedding 
                   count are both zero, then this LRI is valid. Increment the valid isolate count by one, and
                   push an entry consisting of the new embedding level, neutral directional override status, 
                   and true directional isolate status onto the directional status stack.
                5. Otherwise, this is an overflow LRI. Increment the overflow isolate count by one, and leave 
                   all other variables unchanged.X5a. With each RLI, perform the following steps:
             */
             
            case TS_BIDI_LRI:             
                if (directionalOverride == TS_LTR_DIRECTION)
                    textObj->setType(textObj, index, TS_BIDI_L);
                else if(directionalOverride == TS_RTL_DIRECTION)
                    textObj->setType(textObj, index, TS_BIDI_R);
                
                newEmbeddingLevel = leastGreaterEvenEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL&& overflowIsolateCounter == 0 && overflowEmbeddingCounter == 0)
                {
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                    directionalIsolate = 1;
                    pushLevelAndOverrideAndIsolate(stackObj, newEmbeddingLevel, directionalOverride, directionalIsolate);
                    numStackEntries++;
                    validIsolateCounter++;
                }
                else
                {
                    overflowIsolateCounter++;
                }
                break;
                
              /*
              X5c. With each FSI, apply rules P2 and P3 to the sequence of characters between the FSI and 
                   its matching PDI, or if there is no matching PDI, the end of the paragraph, as if this 
                   sequence of characters were a paragraph. If these rules decide on paragraph embedding level 
                   1, treat the FSI as an RLI in rule X5a. Otherwise, treat it as an LRI in rule X5b.

                    Note that the new embedding level is not set to the paragraph embedding level determined 
                    by P2 and P3. It goes up by one or two levels, as it would for an LRI or RLI.
              */
              
            case TS_BIDI_FSI:
            {
                TsUInt8 level = 0;
                TsInt32 i, isolateCount=0;
                for(i = index; i <= endIndex; i++)
                {
                    TsBidiCharClass type = (TsBidiCharClass)textObj->getType(textObj, i);
                    if (isIsolateInitiator(type))
                        isolateCount++;
                    else if (type == TS_BIDI_PDI)
                        isolateCount--;
                    
                    if (isolateCount == 1)
                    {
                        if(isStrongRTLType(type))
                        {
                            level = 1;
                            break;
                        } else if(isStrongLTRType(type))
                        {
                            level = 0;
                            break;
                        }
                    }else if (isolateCount==0)
                        break;
                }

                if (level == 1)
                    textObj->setType(textObj, index, TS_BIDI_RLI);
                else
                    textObj->setType(textObj, index, TS_BIDI_LRI);

                index--;
                continue;
            }
            /*
            X6. For all types besides B, BN, RLE, LRE, RLO, LRO, PDF, RLI, LRI, FSI, and PDI:

                1. Set the current character's embedding level to the embedding level of the last 
                   entry on the directional status stack.
                2. Whenever the directional override status of the last entry on the directional 
                   status stack is not neutral, reset the current character type according to the 
                   directional override status of the last entry on the directional status stack.
                
                In other words, if the directional override status of the last entry on the directional 
                status stack is neutral, then characters retain their normal types: Arabic characters stay 
                AL, Latin characters stay L, spaces stay WS, and so on. If the directional override status 
                is right-to-left, then characters become R. If the directional override status is left-to-right, 
                then characters become L.

                Note that the current embedding level is not changed by this rule.

            */
            case TS_BIDI_BN: /* except BN, apparently */
                break;
            default:
                if (numStackEntries>=1)
                {
                    popLevelAndOverrideAndIsolate(stackObj, &newEmbeddingLevel, &directionalOverride, &directionalIsolate);
                    pushLevelAndOverrideAndIsolate(stackObj, newEmbeddingLevel, directionalOverride, directionalIsolate);
                    currEmbeddingLevel = newEmbeddingLevel;
                }
                /* Note: setting level of char is done outside of the switch */
                switch(higherLevelProtocolDirectionalOverride)
                {
                    case TS_LTR_DIRECTION:
                        textObj->setType(textObj, index, TS_BIDI_L);
                        break;
                    case TS_RTL_DIRECTION:
                        textObj->setType(textObj, index, TS_BIDI_R);
                        break;
                    case TS_NEUTRAL_DIRECTION:
                        /* deliberate fall-through */
                    default:
                        switch(directionalOverride)
                        {
                            case TS_LTR_DIRECTION:
                                textObj->setType(textObj, index, TS_BIDI_L);
                                break;
                            case TS_RTL_DIRECTION:
                                textObj->setType(textObj, index, TS_BIDI_R);
                                break;
                            case TS_NEUTRAL_DIRECTION:
                            default:
                                break;

                        }
                        break;
                }
                break;

            /*
            X6a. With each PDI, perform the following steps:
                
                1. If the overflow isolate count is greater than zero, this PDI matches an overflow isolate 
                   initiator. Decrement the overflow isolate count by one.
                2. Otherwise, if the valid isolate count is zero, this PDI does not match any isolate initiator, 
                   valid or overflow. Do nothing.
                3. Otherwise, this PDI matches a valid isolate initiator. Perform the following steps:
                        a. Reset the overflow embedding count to zero. (This terminates the scope of 
                           those overflow embedding initiators within the scope of the matched isolate 
                           initiator whose scopes have not been terminated by a matching PDF, and which 
                           thus lack a matching PDF.)
                        b. While the directional isolate status of the last entry on the stack is false, 
                           pop the last entry from the directional status stack. (This terminates the scope 
                           of those valid embedding initiators within the scope of the matched isolate initiator 
                           whose scopes have not been terminated by a matching PDF, and which thus lack a 
                           matching PDF. Given that the valid isolate count is non-zero, the directional status 
                           stack before this step is executed must contain an entry with directional isolate status 
                           true, and thus after this step is executed the last entry on the stack will indeed have 
                           a true directional isolate status, i.e. represent the scope of the matched isolate 
                           initiator. This cannot be the stack's first entry, which always belongs to the paragraph 
                           level and has a false directional status, so there is at least one more entry below it 
                           on the stack.)
                        c. Pop the last entry from the directional status stack and decrement the valid isolate count 
                           by one. (This terminates the scope of the matched isolate initiator. Since the preceding step 
                           left the stack with at least two entries, this pop does not leave the stack empty.)
                4. In all cases, look up the last entry on the directional status stack left after the steps above and:
                        a. Set the PDI's level to the entry's embedding level.
                        b. If the entry's directional override status is not neutral, reset the current character 
                           type from PDI to L if the override status is left-to-right, and to R if the override 
                           status is right-to-left.

            Note that the level assigned to an isolate initiator is always the same as that assigned to the matching PDI.
            */
            case TS_BIDI_PDI:
                if (overflowIsolateCounter > 0)
                    overflowIsolateCounter--;
                else if (validIsolateCounter == 0)
                {
                    /* do nothing */
                }
                else
                {
                    overflowEmbeddingCounter = 0;
                    
                    do
                    {
                        popLevelAndOverrideAndIsolate(stackObj, &newEmbeddingLevel, &directionalOverride, &directionalIsolate);
                        numStackEntries--;
                    }while (directionalIsolate == 0 && numStackEntries>=2);

                    currEmbeddingLevel = newEmbeddingLevel;
                    validIsolateCounter--;
                }
                if (numStackEntries>=1)
                {
                    popLevelAndOverrideAndIsolate(stackObj, &newEmbeddingLevel, &directionalOverride, &directionalIsolate);
                    pushLevelAndOverrideAndIsolate(stackObj, newEmbeddingLevel, directionalOverride, directionalIsolate);
                    currEmbeddingLevel = newEmbeddingLevel;

                    if (directionalOverride == TS_LTR_DIRECTION)
                        textObj->setType(textObj, index, TS_BIDI_L);
                    else if(directionalOverride == TS_RTL_DIRECTION)
                        textObj->setType(textObj, index, TS_BIDI_R);
                }
                break;
            /*
            Terminating Embeddings and Overrides
                A PDF terminates the scope of the embedding initiator it matches. 
                If it does not match any embedding initiator, it is ignored.
            */

            /*

            X7. With each PDF, perform the following steps:

                1. If the overflow isolate count is greater than zero, do nothing. (This PDF is within 
                   the scope of an overflow isolate initiator. It either matches and terminates the scope 
                   of an overflow embedding initiator within that overflow isolate, or does not match any 
                   embedding initiator.)
                2. Otherwise, if the overflow embedding count is greater than zero, decrement it by one. 
                   (This PDF matches and terminates the scope of an overflow embedding initiator that is 
                   not within the scope of an overflow isolate initiator.)
                3. Otherwise, if the directional isolate status of the last entry on the directional status 
                   stack is false, and the directional status stack contains at least two entries, pop the 
                   last entry from the directional status stack. (This PDF matches and terminates the scope 
                   of a valid embedding initiator. Since the stack has at least two entries, this pop does 
                   not leave the stack empty.)
                4. Otherwise, do nothing. (This PDF does not match any embedding initiator.)

            */
            case TS_BIDI_PDF:
                if (overflowEmbeddingCounter > 0)
                {
                    overflowEmbeddingCounter--;
                }
                else if (overflowIsolateCounter != 0)
                { /* do nothing */
                }
                else
                {
                    if (numStackEntries >= 2 && directionalIsolate == 0)
                        {
                            popLevelAndOverrideAndIsolate(stackObj, &newEmbeddingLevel, &directionalOverride, &directionalIsolate);
                            numStackEntries--;
                            
                            popLevelAndOverrideAndIsolate(stackObj, &newEmbeddingLevel, &directionalOverride, &directionalIsolate);
                            pushLevelAndOverrideAndIsolate(stackObj, newEmbeddingLevel, directionalOverride, directionalIsolate);
                        }
                }
                break;

            /*
            X8. All explicit directional embeddings, overrides and isolates are completely 
                terminated at the end of each paragraph. Paragraph separators are not included 
                in any embedding, override or isolate, and are thus assigned the paragraph embedding level.
            */
            case TS_BIDI_B:
                currEmbeddingLevel = paragraphEmbeddingLevel;
                break;
            /*

            X9. Remove all RLE, LRE, RLO, LRO, PDF, and BN codes.

                * Note that an implementation does not have to actually remove
                the codes, it just has to behave as though the codes were not
                present for the remainder of the algorithm. Conformance does not
                require any particular placement of these codes as long as all
                other characters are ordered correctly.

                See 5. Implementation Notes for information on implementing
                the algorithm without removing the formatting codes.
                  
                * The Zero Width Joiner and Non Joiner affect the shaping of the
                adjacent characters; those that are adjacent in the original
                backing-store order, even though those characters may end up
                being rearranged to be non-adjacent by the BIDI algorithm. For
                more information, see Joiners.

            */
            /* Note: this is being handled by ignoring the chars, not removing them.
                     Look for "X9" comments throughout the code. */

        } /* end of switch() */
        
        textObj->setLevel(textObj, index, currEmbeddingLevel); 
        
        /* PDF causes level to change *after* the PDF's level has been set */
        if((currType == TS_BIDI_PDF || isIsolateCode(currType)) && newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL)
        {
            currEmbeddingLevel = newEmbeddingLevel;
        }
    } /* end of for() */

    /* Make sure stack got cleared. */
    clearLevelAndOverrideStack(stackObj);
    return;
}

static TsBool is_EN_AtEndOf_ET_Run(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TS_CONST TsIsolateSequence *isolateSequence
)
{
    TsInt32 index;
    TsBool isEN_AtEnd;
    TsBidiCharClass currType;

    isEN_AtEnd = FALSE;
    for(index = startIndex; index <= endIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);
        if((currType != TS_BIDI_ET) && (currType != TS_BIDI_NSM) && (!isEmbeddingOrOverrideCode(currType)))
        {
            if(currType == TS_BIDI_EN)
            {
                isEN_AtEnd = TRUE;
            }
            break;
        }
    }
    return isEN_AtEnd;
}

static TsBidiCharClass getNextCharType(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 index,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsUInt32 startOfSequenceIndex,
    TsUInt32 endOfSequenceIndex
)
{
    TsBidiCharClass nextCharType, currType;
    TsUInt32 localIndex;

    localIndex = index + 1;

    nextCharType = (TsBidiCharClass)isolateSequence[startOfSequenceIndex].EOS_type; /* tentative value */
    while(localIndex <= endOfSequenceIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[localIndex].index);
        if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            nextCharType = currType;
            break;
        }
        localIndex++;
    }

    return nextCharType;
}

static TsVoid processWeakTypes(
    TS_CONST TsBidiTextObj *textObj,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsUInt32 startOfSequenceIndex,
    TsUInt32 endOfSequenceIndex
)
{
    TsBidiCharClass prevType, currType, nextType, newType;
    TsBidiCharClass prevStrongType, prevNonET_Type;
    TsUInt32 index;
    TsBool prevWasEN, prevWasIsolate;

    /* Implements rules W1-W7 */
    TS_BIDI_DEBUG_MSG(("processWeakTypes()\n"));

    prevWasEN = FALSE;
    prevWasIsolate = FALSE;
    prevType = (TsBidiCharClass)isolateSequence[startOfSequenceIndex].SOS_type;
    prevStrongType = (TsBidiCharClass)isolateSequence[startOfSequenceIndex].SOS_type;
    prevNonET_Type = (TsBidiCharClass)isolateSequence[startOfSequenceIndex].SOS_type;

    for (index=startOfSequenceIndex; index<=endOfSequenceIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);

        /* Skip over RLE, RLO, LRE, LRO, PDF, and BN codes per rule X9.*/
        if(isEmbeddingOrOverrideCode(currType)) /* X9 */
            continue;

        newType = currType; /* tentative value */
        switch(currType)
        {
            /*

            W1. Examine each nonspacing mark (NSM) in the isolating run sequence, and change 
                the type of the NSM to Other Neutral if the previous character is an isolate 
                initiator or PDI, and to the type of the previous character otherwise. If the 
                NSM is at the start of the isolating run sequence, it will get the type of sos. 
                (Note that in an isolating run sequence, an isolate initiator followed by an NSM 
                or any type other than PDI must be an overflow isolate initiator.)

            Assume in this example that sor is R:

            AL  NSM NSM => AL  AL  AL

            sos NSM     => sos R

            LRI NSM     => LRI ON

            PDI NSM     => PDI ON
            */
            case TS_BIDI_NSM:
                if(prevWasIsolate)
                    newType = TS_BIDI_ON;
                else
                    newType = prevType;
                break;
            /*

            The text is next parsed for numbers. This pass will change the
            directional types European Number Separator, European Number
            Terminator, and Common Number Separator to be European Number text,
            Arabic Number text, or Other Neutral text. The text to be scanned
            may have already had its type altered by directional overrides. If
            so, then it will not parse as numeric.

            */

            /*
            W3. Change all ALs to R.
            */
            case TS_BIDI_AL:
                newType = TS_BIDI_R;
                break;

            /*

            W4. A single European separator between two European numbers changes
            to a European number. A single common separator between two numbers
            of the same type changes to that type:

            EN ES EN => EN EN EN

            EN CS EN => EN EN EN

            AN CS AN => AN AN AN
            */
            case TS_BIDI_ES:
                nextType = getNextCharType(textObj, index, isolateSequence, startOfSequenceIndex, endOfSequenceIndex);
                if((prevWasEN) && (nextType == TS_BIDI_EN) &&
                    (prevStrongType != TS_BIDI_AL))
                {
                    newType = TS_BIDI_EN;
                } else
                {
                    newType = TS_BIDI_ON; /* see rule W6. */
                }
                break;
            case TS_BIDI_CS:
                nextType = getNextCharType(textObj, index, isolateSequence, startOfSequenceIndex, endOfSequenceIndex);
                if((prevWasEN) && (nextType == TS_BIDI_EN))
                {
                    newType = TS_BIDI_EN;
                } else if((prevType == TS_BIDI_AN) && ((nextType == TS_BIDI_AN)
                    || ((nextType == TS_BIDI_EN) && (prevStrongType == TS_BIDI_AL)))) /* W2 */
                {
                    newType = TS_BIDI_AN;
                } else
                {
                    newType = TS_BIDI_ON; /* see rule W6. */
                }
                break;
            /*

            W5. A sequence of European terminators adjacent to European numbers
            changes to all European numbers:

            ET ET EN => EN EN EN

            EN ET ET => EN EN EN

            AN ET EN => AN EN EN

            W6. Otherwise, separators and terminators change to Other Neutral:

            AN ET    => AN ON

            L  ES EN => L  ON EN

            EN CS AN => EN ON AN

            ET AN    => ON AN
            */
            case TS_BIDI_ET:
                if((prevNonET_Type == TS_BIDI_EN) &&
                    (prevStrongType != TS_BIDI_AL))
                {
                    newType = TS_BIDI_EN;
                } else if(is_EN_AtEndOf_ET_Run(textObj, index, endOfSequenceIndex, isolateSequence)  &&
                    (prevStrongType != TS_BIDI_AL))
                {
                    newType = TS_BIDI_EN;
                } else
                {
                    newType = TS_BIDI_ON;
                }
                break;
            default:
                break;
        } /* switch() */

        if((currType != TS_BIDI_ET) && (currType != TS_BIDI_NSM))
        {
            prevNonET_Type = currType;
        }

        if(currType == TS_BIDI_EN)
            prevWasEN = TRUE;
        else if(currType != TS_BIDI_NSM)
            prevWasEN = FALSE;

        if (isIsolateCode(currType))
            prevWasIsolate = TRUE;
        else
            prevWasIsolate = FALSE;

        /*
        W2. Search backwards from each instance of a European number until the first
        strong type (R, L, AL, or sor) is found. If an AL is found, change the type
        of the European number to Arabic number.

        AL EN    => AL AN

        AL N EN  => AL N AN

        sos N EN => sos N EN

        L N EN   => L N EN

        R N EN   => R N EN

        */
        if((newType == TS_BIDI_EN) && (prevStrongType == TS_BIDI_AL))
        {
            newType = TS_BIDI_AN;
            prevWasEN = FALSE;
        }
        /*

        W7. Search backwards from each instance of a European number until
        the first strong type (R, L, or sos) is found. If an L is found,
        then change the type of the European number to L.

        L  N EN => L  N  L

        R  N EN => R  N  EN

        */
        if((newType == TS_BIDI_EN) && (prevStrongType == TS_BIDI_L))
        {
            newType = TS_BIDI_L;
        }

        if(newType != currType)
        {
            textObj->setType(textObj, isolateSequence[index].index, (TsUInt8)newType);
        }

        prevType = newType;
        if(isStrongType(currType))
        {
            prevStrongType = currType;
        }
    }
    return;
}

static TsInt32 findEndOfNeutralsRun(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startOfNeutralsIndex,
    TsInt32 endOfSequenceIndex,
    TS_CONST TsIsolateSequence *isolateSequence
)
{
    TsInt32 index;
    TsBidiCharClass currType;

    /* This routine is used to identify the end of a run of neutrals for use in
       implementing rule N1. */

    index = startOfNeutralsIndex + 1;
    while(index <= endOfSequenceIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);
        if(isNeutralType(currType) || isEmbeddingOrOverrideCode(currType) /* X9 */)
        {
            index++;
        } else
        {
            break;
        }
    }
    index--;
    return index;
}

static TsVoid processNeutralTypes(
    TS_CONST TsBidiTextObj * textObj,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsUInt32 startOfSequenceIndex,
    TsUInt32 endOfSequenceIndex
)
{
    TsBidiCharClass currType, newType;
    TsBidiCharClass nextNonNeutralType;
    TsBidiCharClass prevDirectionType, nextDirectionType;

    TsUInt32 index;
    TsInt32 neutralsIndex, startOfNeutralsIndex, endOfNeutralsIndex;

    /* Implements rules N1 and N2 */
    TS_BIDI_DEBUG_MSG(("processNeutralTypes()\n"));
    /*

    N1. A sequence of NIs takes the direction of the surrounding strong text if the text 
        on both sides has the same direction. European and Arabic numbers act as if they 
        were R in terms of their influence on NIs. 
        
        The start-of-sequence (sos) and end-of-sequence (eos) types are used at isolating 
        run sequence boundaries.


        L  NI   L   =>   L  L   L
        R  NI   R   =>   R  R   R
        R  NI  AN   =>   R  R  AN
        R  NI  EN   =>   R  R  EN
        AN  NI   R  =>  AN  R   R
        AN  NI  AN  =>  AN  R  AN
        AN  NI  EN  =>  AN  R  EN
        EN  NI   R  =>  EN  R   R
        EN  NI  AN  =>  EN  R  AN
        EN  NI  EN  =>  EN  R  EN
    */
    /*
    N2. Any remaining neutrals take the embedding direction.

    N => e

    Assume in this example that eor is L, and sor is R:

    L   N eos => L   L eos
    R   N eos => R   e eos
    sos N L   => sos e L
    sos N R   => sos R R
    */
    /*
    Examples.

    A list of numbers separated by neutrals and embedded in a directional run
    will come out in the run's order.

    Storage:    he said "THE VALUES ARE 123, 456, 789, OK".
    Display:    he said "KO ,789 ,456 ,123 ERA SEULAV EHT".

    In this case, both the comma and the space between the numbers take on the
    direction of the surrounding text (uppercase = right-to-left), ignoring the
    numbers. The commas are not considered part of the number since they are not
    surrounded on both sides (see number parsing). However, if there is an
    adjacent left-to-right sequence, then European numbers will adopt that
    direction:

    Storage:    he said "IT IS A bmw 500, OK."
    Display:    he said ".KO ,bmw 500 A SI TI"
    */
    prevDirectionType = (TsBidiCharClass)isolateSequence[startOfSequenceIndex].SOS_type;
    TS_BIDI_DEBUG_MSG(("SOS_type: %d\n", isolateSequence[startOfSequenceIndex].SOS_type));
    TS_BIDI_DEBUG_MSG(("Run_Embedding_Type: %d\n", isolateSequence[startOfSequenceIndex].runEmbeddingType));

    index = startOfSequenceIndex;
    while (index <= endOfSequenceIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);
        if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            if(isNeutralType(currType))
            {
                startOfNeutralsIndex = index;
                endOfNeutralsIndex = findEndOfNeutralsRun(textObj, startOfNeutralsIndex, endOfSequenceIndex, isolateSequence);

                nextNonNeutralType = getNextCharType(textObj, endOfNeutralsIndex, isolateSequence, startOfSequenceIndex, endOfSequenceIndex);

                nextDirectionType = getDirectionFromType(nextNonNeutralType);
                newType = (prevDirectionType == nextDirectionType) ? prevDirectionType : (TsBidiCharClass)isolateSequence[startOfSequenceIndex].runEmbeddingType;

                for(neutralsIndex = startOfNeutralsIndex; neutralsIndex <= endOfNeutralsIndex; neutralsIndex++)
                {
                    textObj->setType(textObj, isolateSequence[neutralsIndex].index, (TsUInt8)newType);
                }

                index = endOfNeutralsIndex;

            } else
            {
                prevDirectionType = getDirectionFromType(currType);
            }
        }
        index++;
    }
    return;
}

static TsUInt8 processImplicitTypes(
    TS_CONST TsBidiTextObj * textObj,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsUInt32 startOfSequenceIndex,
    TsUInt32 endOfSequenceIndex
)
{
    TsUInt32 index;
    TsUInt8  currLevel = 0;
    TsBidiCharClass  currType;

    /* Implements rules I1 and I2 */
    TS_BIDI_DEBUG_MSG(("processImplicitTypes()\n"));

    /*
    In the final phase, the embedding level of text may be increased, based upon
    the resolved character type. Right-to-left text will always end up with an
    odd level, and left-to-right and numeric text will always end up with an
    even level. In addition, numeric text will always end up with a higher level
    than the paragraph level. (Note that it is possible for text to end up at
    levels higher than 125 as a result of this process.) This results in the
    following rules:

    I1. For all characters with an even (left-to-right) embedding direction,
    those of type R go up one level and those of type AN or EN go up two levels.

    I2. For all characters with an odd (right-to-left) embedding direction,
    those of type L, EN or AN go up one level.

    Table 3-10 summarizes the results of the implicit algorithm.

    Table 3-10. Resolving Implicit Levels Type
        Embedding Level
        Even    Odd
    L   EL      EL+1
    R   EL+1    EL
    AN  EL+2    EL+1
    EN  EL+2    EL+1

    */
    for (index=startOfSequenceIndex; index<= endOfSequenceIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);

        if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            currLevel = textObj->getLevel(textObj, isolateSequence[index].index);
            if(TS_IS_EVEN(currLevel))
            {
                switch(currType)
                {
                    case TS_BIDI_R:
                        currLevel += 1;
                        break;
                    case TS_BIDI_AN:
                    case TS_BIDI_EN:
                        currLevel += 2;
                        break;
                    case TS_BIDI_L:
                    default:
                        break;
                }
            } else
            {
                switch(currType)
                {
                    case TS_BIDI_L:
                    case TS_BIDI_AN:
                    case TS_BIDI_EN:
                        currLevel += 1;
                        break;
                    case TS_BIDI_R:
                    default:
                        break;
                }
            }
        }
        textObj->setLevel(textObj, isolateSequence[index].index, currLevel);
    }
    return currLevel;
}

TsBool isPreviousContextL(TS_CONST TsBidiTextObj * textObj,
    TsInt32 endIndex,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsInt32 startOfSequenceIndex
)
{
    TsInt32 index;

    if (endIndex == startOfSequenceIndex)
    {
        return (isolateSequence[startOfSequenceIndex].SOS_type == TS_BIDI_L) ? TRUE : FALSE;
    }
    for (index=endIndex-1; index>=startOfSequenceIndex; index--)
    {
        TsBidiCharClass currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);
        if (currType == TS_BIDI_L)
        {
            return TRUE;
        }
        else if (!isEmbeddingOrOverrideCode(currType) && !isNeutralType(currType))
        {
            return FALSE;
        }
    }
    return (isolateSequence[startOfSequenceIndex].SOS_type == TS_BIDI_L) ? TRUE : FALSE;
}

TsBool isRENANType(TsBidiCharClass bidiType)
{
    TsBool isRENAN;
    switch(bidiType)
    {
        case TS_BIDI_R:
        case TS_BIDI_AN:
        case TS_BIDI_EN:
            isRENAN = TRUE;
            break;
        default:
            isRENAN = FALSE;
            break;
    }
    return isRENAN;
}

TsBool isPreviousContextRANEN(TS_CONST TsBidiTextObj * textObj,
    TsInt32 endIndexToCheck,
    TS_CONST TsIsolateSequence *isolateSequence, 
    TsInt32 startOfSequenceIndex
)
{
    TsInt32 index;

    if (endIndexToCheck == startOfSequenceIndex)
    {
        return (isolateSequence[startOfSequenceIndex].SOS_type == TS_BIDI_R ? TRUE : FALSE);
    }
    for (index=endIndexToCheck-1; index>= startOfSequenceIndex; index--)
    {
        TsBidiCharClass currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[index].index);
        if (isRENANType(currType))
        {
            return TRUE;
        }
        else if (!isEmbeddingOrOverrideCode(currType) && !isNeutralType(currType))
        {
            return FALSE;
        }

    }
    return (isolateSequence[startOfSequenceIndex].SOS_type == TS_BIDI_R) ? TRUE : FALSE;
}

static TsVoid setBracketPairType(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 openingBracketIndex,
    TsBidiCharClass bidiType,
    TS_CONST TsIsolateSequence *isolateSequence,
    TsInt32 endOfSequenceIndex
)
{
    TsInt32 i, closingBracketIndex = isolateSequence[openingBracketIndex].closingIndex;

    textObj->setType(textObj, isolateSequence[openingBracketIndex].index, bidiType);
    textObj->setType(textObj, isolateSequence[closingBracketIndex].index, bidiType);

    for (i=openingBracketIndex+1; i<=closingBracketIndex-1; i++)
    {
        if (TsUnicode_getBidiCharType(textObj->getChar(textObj, isolateSequence[i].index)) == TS_BIDI_NSM)
            textObj->setType(textObj, isolateSequence[i].index, bidiType);
        else
            break;
    }

    for (i=closingBracketIndex+1; i<= endOfSequenceIndex; i++)
    {
        if (TsUnicode_getBidiCharType(textObj->getChar(textObj, isolateSequence[i].index)) == TS_BIDI_NSM)
            textObj->setType(textObj, isolateSequence[i].index, bidiType);
        else
            break;
    }
    return;
}

/* To account for the canonical equivalences for U+2329 (9001) and Unicode U+232A (9002) 
    which are U+3008 (12296) and U+3009 (12297) respectively1*/
TsBool isCanonicalEquivalent(TsUInt32 openingBracket, TsUInt32 closingBracket)
{  
    return  (((openingBracket == 9001) && (closingBracket == 12296)) ||
        ((openingBracket == 12296) && (closingBracket == 9001)));
}

static TsVoid processBracketPairs(
    TS_CONST TsBidiTextObj * textObj,
    TsIsolateSequence *isolateSequence,
    TsUInt32 startOfSequenceIndex,
    TsUInt32 endOfSequenceIndex
)
{
    TsUInt32 index, i;
    TsUInt32 pairedBracketStack[TS_BIDI_BRACKET_MAX_STACK_DEPTH*2] = {0};
    TsUInt32 top=0;

    TsBidiCharClass embeddingDirection, oppositeDirection;

    /* Implements rules N0*/
    TS_BIDI_DEBUG_MSG(("processBracketPairs()\n"));
    /* 
        N0. Process bracket pairs in an isolating run sequence sequentially in the logical order of the text 
            positions of the opening paired brackets using the logic given below. Within this scope, bidirectional
            types EN and AN are treated as R.

            1. Identify the bracket pairs in the current isolating run sequence according to BD16.
            2. For each bracket-pair element in the list of pairs of text positions
                a. Inspect the bidirectional types of the characters enclosed within the bracket pair.
                b. If any strong type (either L or R) matching the embedding direction is found, set 
                   the type for both brackets in the pair to match the embedding direction.
                    
                    o [ e ] o ? o e e e o
                    o [ o e ] ? o e o e e
                    o [ NI e ] ? o e NI e e 
            
                c. Otherwise, if there is a strong type it must be opposite the embedding direction. 
                   Therefore, test for an established context with a preceding strong type by checking 
                   backwards before the opening paired bracket until the first strong type (L, R, or sos) is found.
                        
                        1. If the preceding strong type is also opposite the embedding direction, context is 
                           established, so set the type for both brackets in the pair to that direction.
                                
                                o [ o ] e ? o o o o e
                                o [ o NI ] o ? o o o NI o o
                                
                        2. Otherwise set the type for both brackets in the pair to the embedding direction.
                                
                                e [ o ] o ? e e o e o
                                e [ o ] e ? e e o e e
                
                d. Otherwise, there are no strong types within the bracket pair. Therefore, do not set the type 
                   for that bracket pair.
        
                    e ( NI ) o ? e ( NI ) o
    
                Note that if the enclosed text contains no strong types the bracket pairs will both resolve to the 
                same level when resolved individually using rules N1 and N2.
            
            3. Any number of characters that had original bidirectional character type NSM prior to the application 
               of W1 that immediately follow a paired bracket which changed to L or R under N0 should change to match
               the type of their preceding bracket.
    */

    /* create matching bracket pairs */
    for (index = startOfSequenceIndex; index <= endOfSequenceIndex; index++)
    {
        TsUInt32 unicode = textObj->getChar(textObj, isolateSequence[index].index);
        TsBidiBracketClass bracketClass = TsUnicode_getBracketType(unicode);
        if ((textObj->getType(textObj, isolateSequence[index].index) == TS_BIDI_ON) && (bracketClass != TS_BDB_None))
        {
            if (bracketClass == TS_BDB_O)
            {
                if(top<=124)
                {
                    pairedBracketStack[top++] = unicode;
                    pairedBracketStack[top++] = index;
                }
                else
                    return;
            }
            else if (bracketClass == TS_BDB_C)
            {
                TsUInt32 tempTop = top;
                while(tempTop>0)
                {
                    TsUInt32 mirror = TsUnicode_getCharMirror(unicode);

                    /*
                        we need to check for canonical equevalent as well. 2329 and 232A have canonical equivalent 
                        3008 and 3009 respectively
                        These are only canonical pairs added as of now.
                    */

                    if ((tempTop>1) && ((mirror == pairedBracketStack[tempTop-2]) || isCanonicalEquivalent(pairedBracketStack[tempTop-2], mirror)))
                    {
                        isolateSequence[pairedBracketStack[tempTop-1]].flags |= TS_HAVE_OPENING_BRACKET;
                        isolateSequence[pairedBracketStack[tempTop-1]].closingIndex = index;
                        tempTop-=2;
                        top = tempTop;
                        break;
                    }
                    else if (tempTop > 2)
                    {
                        tempTop-=2;
                    }
                    else
                        break;
                }
            }
        }
    }

    /* Now resolve each pair bracket individually */
    for (index=startOfSequenceIndex; index<= endOfSequenceIndex; index++)
    {
        TsBool strongTypeFound = FALSE;

        if((isolateSequence[index].flags & TS_HAVE_OPENING_BRACKET) == 0)
            continue;

        embeddingDirection = TS_IS_ODD(textObj->getLevel(textObj, isolateSequence[index].index)) ? TS_BIDI_R : TS_BIDI_L;
        oppositeDirection = (embeddingDirection == TS_BIDI_R) ? TS_BIDI_L : TS_BIDI_R;

        for (i = index+1; i < isolateSequence[index].closingIndex; i++)
        {
            TsBidiCharClass currType = (TsBidiCharClass)textObj->getType(textObj, isolateSequence[i].index);
            if (isRENANType(currType) || currType == TS_BIDI_L)
            {
                if ((currType ==  embeddingDirection) || (isRENANType(currType) && embeddingDirection == TS_BIDI_R))
                {
                    setBracketPairType(textObj, index, embeddingDirection, isolateSequence, endOfSequenceIndex);
                    strongTypeFound = FALSE;
                    break;
                }
                else
                {
                    strongTypeFound = TRUE;
                }
            }
        }

        if (strongTypeFound)
        {
            TsBidiCharClass direction = embeddingDirection;
            if ((oppositeDirection == TS_BIDI_L && isPreviousContextL(textObj, index, isolateSequence, startOfSequenceIndex)) ||
                (oppositeDirection == TS_BIDI_R && isPreviousContextRANEN(textObj, index, isolateSequence, startOfSequenceIndex)))
            {
                direction = oppositeDirection;
            }
            setBracketPairType(textObj, index, direction, isolateSequence, endOfSequenceIndex);
        }
        /* else no strong type found. Dont do anything */
    }
    return;
}

static TsVoid processWhitespace(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TsUInt8  paragraphEmbeddingLevel
)
{
    /* Implements rule L1 */

    /*
    L1. On each line, reset the embedding level of the following
    characters to the paragraph embedding level:

    1. segment separators,
    2. paragraph separators,
    3. Any sequence of whitespace characters and/or isolate formatting characters 
       (FSI, LRI, RLI, and PDI) preceding a segment separator or paragraph separator, and
    4. Any sequence of whitespace characters and/or isolate formatting characters 
       (FSI, LRI, RLI, and PDI) at the end of the line.

    * The types of characters used here are the original types, not
    those modified by the previous phase.

    * Since a Paragraph Separator breaks lines, there will be at
    most one per line, at the end of that line.

    In combination with the following rule [L2], this means that
    trailing white space will appear at the visual end of the line
    (in the paragraph direction). Tabulation will always have a
    consistent direction within a paragraph.
    */

    TsBool inSequence;
    TsInt32 index;
    TsUInt32 currChar;
    TsBidiCharClass currType;

    TS_BIDI_DEBUG_MSG(("processWhitespace()\n"));

    inSequence = TRUE;
    index = (endIndex + 1);
    do
    {
        index--;
        currChar = textObj->getChar(textObj, index);
        currType = GET_BIDI_CHAR_TYPE(currChar);

        if(isEmbeddingOrOverrideCode(currType)) /* X9 */
            continue;

        if(inSequence)
        {
            if(currType == TS_BIDI_WS || isIsolateCode(currType))
            {
                textObj->setLevel(textObj, index, paragraphEmbeddingLevel);
            } else
            {
                inSequence = FALSE;
            }
        }
        if((currType == TS_BIDI_S) || (currType == TS_BIDI_B))
        {
            textObj->setLevel(textObj, index, paragraphEmbeddingLevel);
            inSequence = TRUE;
        }
    } while (index > startIndex);
    return;
}

TsVoid
TsBidi_processMirroredChars(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    /* Implements rule L4 */
    /*
       L4. A character that possesses the mirrored property as specified
           by Section 4.7, Mirrored, must be depicted by a mirrored
           glyph if the resolved directionality of that character is R.
    */

    TsInt32 i;
    TsUInt32 currChar;
    TsBidiCharClass currType;

    TS_BIDI_DEBUG_MSG(("processMirroredChars()\n"));

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(textObj);

    /* Mirror all characters that are in odd levels and have mirrors. */
    for(i = startIndex; i <= endIndex; i++)
    {
        if(TS_IS_ODD(textObj->getLevel(textObj, i)))
        {
            currType = (TsBidiCharClass)textObj->getType(textObj, i);
            if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
            {
                currChar = textObj->getChar(textObj, i);
                /* check if the char is supposed to have a mirror */
                if(IS_MIRRORED(currChar))
                {
                    /* if so, mirror it */
                    textObj->mirrorChar(textObj, i);
                }
            }
        }
    }
    return;
}

static TsVoid reorderLevel(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 start,
    TsInt32 end
)
{
    TsInt32 i;
    TsInt32 midPoint;

    TS_BIDI_DEBUG_MSG(("reorderLevel(): start = %lu, end = %lu\n", start, end));

    /* Implements rule L2 [here and in TsBidi_reorderByLevels()] */

    /*
    L2. From the highest level found in the text to the lowest odd level on each
        line, including intermediate levels not actually present in the text,
        reverse any contiguous sequence of characters that are at that level or
        higher.
    */

    midPoint = (TsUInt32)((1 + end - start)) >> 1;

    for(i = 0; i < midPoint; i++)
    {
        textObj->swapChars(textObj, (start + i), (end - i));
    }
    return;
}

static TsUInt8
getBidiPropsIndex(TsUInt32 c)
{
    if (c <= 0xFF)
        return (tsBidiLut[c]);
    else
    {
        TsUInt32 A, B, C, D;

        if (c > TS_UNICODE_MAX_VALUE)
            c = 0xFFFF;

        A = (c & TS_BIDI_INDEX_MASK_A) >> TS_BIDI_INDEX_SHIFT_A;
        B = (c & TS_BIDI_INDEX_MASK_B) >> TS_BIDI_INDEX_SHIFT_B;
        C = (c & TS_BIDI_INDEX_MASK_C) >> TS_BIDI_INDEX_SHIFT_C;
        D = (c & TS_BIDI_INDEX_MASK_D) >> TS_BIDI_INDEX_SHIFT_D;

        return (tsBidiLut[tsBidiIndex[tsBidiIndex[tsBidiIndex[A] + B] + C] + D]);
    }
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */
/* public */
TsInt32 TsBidi_findEndOfParagraph(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 endIndex,
    TsInt32 startOfParaIndex
)
{
    TsInt32 index;
    TsUInt32 currChar;
    TsUInt16 currType;
    TsInt32 endOfParaIndex;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(textObj, 0);

    if ((endIndex < 0) || (startOfParaIndex < 0))
    {
        TS_ASSERT(0);
        return 0;
    }

    /* Used to implement Rule P1 */

    /*
    P1. Split the text into separate paragraphs. A paragraph separator is kept
        with the previous paragraph. Within each paragraph, apply all the other
        rules of this algorithm.
    */

    index = startOfParaIndex;
    endOfParaIndex = endIndex; /* tentative value */
    do {
        currChar = textObj->getChar(textObj, index);
        currType = GET_BIDI_CHAR_TYPE(currChar);

        if(currType == TS_BIDI_B)
        {
            endOfParaIndex = index;
            break;
        }
        index++;
    } while (index <= endIndex);

    /* accumulate any consecutive separators (incl. CR/LF pairs) into this paragraph */
    if(index < endIndex)
    {
        while((currType ==  TS_BIDI_B)
        && (index < endIndex))
        {
            index++;
            currChar = textObj->getChar(textObj, index);
            currType = GET_BIDI_CHAR_TYPE(currChar);
            if(currType == TS_BIDI_B)
            {
                endOfParaIndex = index;
            }
        }
    }

    return endOfParaIndex;
}

static TsInt32 findEndOfSequences(
    TS_CONST TsIsolateSequence *isolateSequences,
    TsInt32 endIndex,
    TsInt32 startOfSequencesIndex
)
{
    TsInt32 i;
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(isolateSequences, 0);

    if ((endIndex < 0) || (startOfSequencesIndex < 0))
    {
        TS_ASSERT(0);
        return 0;
    }

    for(i = startOfSequencesIndex ; i < endIndex; i++){
        if((isolateSequences[i].flags & TS_END_OF_SEQUENCE) != 0)
            return i;
    }
    return i;
}

static TsBool isAlreadyProcessed(
   TS_CONST TsBidiTextObj * textObj,
   TsUInt32 startIndex,
   TsUInt32 endIndex,
   TsUInt8 bidiLevel)
{
    TsUInt8 localBidiLevel;
    TsUInt32 localEnd, j;

    if(textObj==NULL)
        return FALSE;

    for(j=startIndex; j < endIndex;)
    {
        localEnd = findEndOfLevelRun(textObj, endIndex, j);
        localBidiLevel = textObj->getLevel(textObj, j);
        if(localBidiLevel == bidiLevel){
            return TRUE;
        }
        j = localEnd + 1;
    }
    return FALSE;
}

/* public */
TsVoid
TsBidi_determineLevels(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TS_CONST TsBidiStackObj * stackObj,
    TsBool   hasExplicitParagraphEmbeddingLevel,
    TsUInt8  explicitParagraphEmbeddingLevel,
    TsUInt8  *implicitParagraphEmbeddingLevel,
    TsBool   *bidiNeeded
)
{
    TsUInt8  paragraphEmbeddingLevel = 0; /* tentative value */
    TsInt32  index;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(textObj);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(textObj->isolateSequences);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(stackObj);

    if ((startIndex < 0) || (endIndex < 0))
    {
        TS_ASSERT(0);
        return;
    }

    if(startIndex > endIndex)
    {
        TS_PRINTF_DEBUG(("Warning: TsBidi_determineLevels: startIndex > endIndex\n"));
        return;
    }

    if(hasExplicitParagraphEmbeddingLevel)
    {
        paragraphEmbeddingLevel = explicitParagraphEmbeddingLevel;
    }

    /* Note: assignDirectionalTypes() returns TRUE only a character that would affect bidi levels is found */
    if((assignDirectionalTypes(textObj, startIndex, endIndex)) || hasExplicitParagraphEmbeddingLevel)
    {
        TsIsolateSequence * isolateSequences = textObj->isolateSequences;

        TsUInt32 paraLength;
        TsInt32  i, j, numSequence=0;

        if(bidiNeeded != NULL)
            *bidiNeeded = TRUE;

        TS_BIDI_DEBUG_MSG(("Para: %lu, %lu\n", startIndex, endIndex));
        if(hasExplicitParagraphEmbeddingLevel == FALSE)
        {
            paragraphEmbeddingLevel = findParagraphImplicitEmbeddingLevel(textObj, startIndex, endIndex);
        }

        processExplicitTypes( /* X1 - X9 */
            textObj, startIndex, endIndex,
            stackObj, paragraphEmbeddingLevel);
        TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

        /*
        X10.Compute the set of isolating run sequences as specified by BD13, based on the bidirectional types of the characters and 
            the embedding levels assigned by the rules above (X1-X9)

            Determine the start-of-sequence (sos) and end-of-sequence (eos) types, either L or R, for each isolating run sequence.
            These depend on the higher of the two levels on either side of the sequence boundary:
                1. For sos, compare the level of the first character in the sequence with the level of the 
                    character preceding it in the paragraph (not counting characters removed by X9), and if there is none, 
                    with the paragraph embedding level.
                2. For eos, compare the level of the last character in the sequence with the level of the 
                    character following it in the paragraph (not counting characters removed by X9), and if there is none
                    or the last character of the sequence is an isolate initiator (lacking a matching PDI), with the 
                    paragraph embedding level.
                3. If the higher level is odd, the sos or eos is R; otherwise, it is L.
                4. Note that these computations must use the embedding levels assigned by the rules above, before any 
                    changes are made to them in the steps below.
            
            Apply rules W1-W7, N0-N2, and I1-I2, in the order in which they appear below, to each of the isolating run sequences, 
            applying one rule to all the characters in the sequence in the order in which they occur in the sequence before 
            applying another rule to any part of the sequence. The order that one isolating run sequence is treated relative to 
            another does not matter. When applying a rule to an isolating run sequence, the last character of each level run in 
            the isolating run sequence is treated as if it were immediately followed by the first character in the next level run 
            in the sequence, if any.
            
            Example: text1 RLE text2 LRE text3 PDF text4 PDF RLE text5 PDF text6
            Isolating Run Sequence  Embedding Level sos eos
            text1                   0               L   R
            text2                   1               R   L
            text3                   2               L   L
            text4 text5             1               L   R
            text6                   0               R   L
        */

        paraLength = (endIndex - startIndex + 1);

        {
            TsInt32 k, endOfRunIndex;
            TsUInt32 processOrder = 0;
            TsUInt8 bidiLevel, bidiType, changelevel = 0, adjacentLevel = paragraphEmbeddingLevel;

            for (i = startIndex; i <= endIndex;)
            {
                TS_BIDI_DEBUG_MSG(("----------------------------------------\n"));
                endOfRunIndex = findEndOfLevelRun(textObj, endIndex, i);

                /* we are asuuming here that it is valid PDI. we are handlinig the invalid PDI case later */
                bidiType = textObj->getType(textObj, i);
                bidiLevel = textObj->getLevel(textObj, i);

                if ((bidiType != TS_BIDI_PDI) || /* an open isolate sequence */
                    (numSequence == 0) ||
                    (!isAlreadyProcessed(textObj, startIndex, i, bidiLevel)) /* if a close isolate then whether already processed or not */
                    ) 
                {
                    numSequence++;
                    changelevel = 1;
                }

                if(changelevel != 0) 
                {
                    TsUInt8 nextBidiLevel, hasStrongType = 0;
                    TsInt32 nextEnd;
                    TsUInt32 currentPosition = processOrder, isolateCount =0;
                    TsBidiCharClass type;

                    for (k=i; k<=endOfRunIndex; k++)
                    {
                        type = (TsBidiCharClass)textObj->getType(textObj, k);
                        if (isIsolateInitiator(type))
                            isolateCount++;
                        else if((isolateCount > 0) && (type == TS_BIDI_PDI))
                            isolateCount--;

                        if (!isEmbeddingOrOverrideCode(type))
                            hasStrongType = 1;

                        isolateSequences[processOrder].flags = 0; /* reset the flags */
                        isolateSequences[processOrder++].index = k;
                    }

                    for(k=endOfRunIndex+1; k <= endIndex;)
                    {
                        nextEnd = findEndOfLevelRun(textObj, endIndex, k);
                        nextBidiLevel = textObj->getLevel(textObj, k);
                        type = (TsBidiCharClass)textObj->getType(textObj, k);

                        if((nextBidiLevel == bidiLevel) &&
                            (type == TS_BIDI_PDI) &&
                            (!isAlreadyProcessed(textObj, startIndex, i, bidiLevel)))
                        {
                            for(j = k; j <= nextEnd; j++)
                            {
                                type = (TsBidiCharClass)textObj->getType(textObj, j);

                                if (isIsolateInitiator(type))
                                    isolateCount++;
                                else if((isolateCount > 0) && (type == TS_BIDI_PDI))
                                    isolateCount--;

                                if (!isEmbeddingOrOverrideCode(type))
                                    hasStrongType = 1;

                                isolateSequences[processOrder].flags = 0; /* reset the flags */
                                isolateSequences[processOrder++].index = j;
                            }
                        }
                        k = nextEnd +1;
                    }

                    isolateSequences[processOrder -1].flags |= TS_END_OF_SEQUENCE;

                    isolateSequences[currentPosition].runEmbeddingType = TS_IS_ODD(bidiLevel) ? TS_BIDI_R : TS_BIDI_L;
                    isolateSequences[currentPosition].SOS_type = TS_IS_ODD(MAX(bidiLevel, adjacentLevel)) ? TS_BIDI_R : TS_BIDI_L;

                    /* if end of sequence is also end of paragraph index, then use paragraph embedding level */
                    if(((processOrder-1) == (TsUInt32)endIndex) || (isolateCount > 0))
                    {
                        adjacentLevel = paragraphEmbeddingLevel;
                    } else
                    {
                        adjacentLevel = getNextLevel(textObj, isolateSequences[processOrder - 1].index, endIndex, paragraphEmbeddingLevel);
                    }

                    isolateSequences[currentPosition].EOS_type = TS_IS_ODD(MAX(bidiLevel, adjacentLevel)) ? TS_BIDI_R : TS_BIDI_L;

                    if(hasStrongType != 0)
                        adjacentLevel = bidiLevel;

                    changelevel = 0;
                }

                i = endOfRunIndex + 1;
            }

            if(processOrder != paraLength)
            {
                TS_ASSERT(0);
                return;
            }
        }

        i = 0;
        do
        {
            /* W1 - W7 */
            TsUInt32 endOfSequenceIndex = findEndOfSequences(isolateSequences, endIndex, i);

            processWeakTypes(textObj, isolateSequences, i, endOfSequenceIndex);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            /* N0 */
            processBracketPairs(textObj, isolateSequences, i, endOfSequenceIndex);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            /* N1 - N2 */
            processNeutralTypes(textObj, isolateSequences, i, endOfSequenceIndex);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            /* I1 - I2 */
            processImplicitTypes(textObj, isolateSequences, i, endOfSequenceIndex);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            i = endOfSequenceIndex + 1;
        }while(i<=endIndex);
    }
    else
    {
        if(bidiNeeded != NULL)
            *bidiNeeded = FALSE;
        for(index = startIndex; index <= endIndex; index++)
        {
            textObj->setLevel(textObj, index, paragraphEmbeddingLevel);
        }
    }
    
    if(implicitParagraphEmbeddingLevel != NULL)
        *implicitParagraphEmbeddingLevel = paragraphEmbeddingLevel;

    return;
}

/* public */
TsVoid TsBidi_reorderByLevels(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TsUInt8  paragraphEmbeddingLevel
)
{
    TsUInt8  level;
    TsUInt8  maxLevel;
    TsUInt8  currLevel;
    TsUInt8  minOddLevel;
    TsBool inSequence;
    TsInt32 i;
    TsInt32 start, end;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(textObj);

    if ((startIndex < 0) || (endIndex < 0))
    {
        TS_ASSERT(0);
        return;
    }

    start = 0;
    maxLevel = 0;
    minOddLevel = TS_BIDI_MAX_EMBEDDING_LEVEL;
    inSequence = FALSE;

    TS_BIDI_DEBUG_MSG(("TsBidi_reorderByLevels\n"));

    processWhitespace(textObj, startIndex, endIndex, paragraphEmbeddingLevel);

    TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

    /* Note: ideally processMirroredChars() would happen in TsBidi_reorderByLevels(), but since shaping happens
             before that, we do it after line-breaking but before shaping (see tsshaper.c). */
    /* processMirroredChars(textObj, startIndex, endIndex); */ /* L4 */

    /* Implements rule L2 [here and in reorderLevel()] */
    /*
    L2. From the highest level found in the text to the lowest odd level on each
        line, including intermediate levels not actually present in the text,
        reverse any contiguous sequence of characters that are at that level or
        higher.
    */

    /* First pass: find max. level and min. odd level */
    for(i=startIndex; i <= endIndex; i++)
    {
        level = textObj->getLevel(textObj, i);
        if(TS_IS_ODD(level) && (level < minOddLevel))
        {
            minOddLevel = level;
            TS_BIDI_DEBUG_MSG(("minOddLevel: %d\n", minOddLevel));
        }
        if(level > maxLevel)
        {
            maxLevel = level;
        }
    }

    /* Second pass: start from max level and work down to lowest odd level */
    for(currLevel = maxLevel; currLevel >= minOddLevel; currLevel--)
    {
        for(i=startIndex; i <= endIndex; i++)
        {
            level = textObj->getLevel(textObj, i);
            if ((level >= currLevel) && (inSequence == FALSE))
            {
                start = i;
                inSequence = TRUE;
            }
            if((inSequence) && (level < currLevel))
            {
                end = (i - 1);
                reorderLevel(textObj, start, end);
                inSequence = FALSE;
            }
        }
        if(inSequence)
        {
            end = (i - 1);
            reorderLevel(textObj, start, end);
            inSequence = FALSE;
        }
    }
    /*

    L3. Combining marks applied to a right-to-left base character will at this
        point precede their base character. If the rendering engine expects them
        to follow the base characters in the final display process, then the
        ordering of the marks and the base character must be reversed.

    Many font designers provide default metrics for combining marks that support
    rendering by simple overhang. Because of the reordering for right-to-left
    characters, it is common practice to make the glyphs for most combining
    characters overhang to the left (thus assuming the characters will be
    applied to left-to-right base characters) and make the glyphs for combining
    characters in right-to-left scripts overhang to the right (thus assuming
    that the characters will be applied to right-to-left base characters). With
    such fonts, the display ordering of the marks and base glyphs may need to be
    adjusted when combining marks are applied to "unmatching" base characters.
    */

    /* Note: L3 is implemented in tsshp_ar.c in the function reorderArabicDiacritics() */
    return;
}

/*** Implement Bidi-related character properties functions *************/
TsBidiCharClass
TsUnicode_getBidiCharType(TsUInt32 c)
{
    TsUInt32 props;

    props = tsBidiProps[getBidiPropsIndex(c)];
    return ((TsBidiCharClass)((props & TS_BIDI_CLASS_MASK) >> TS_BIDI_CLASS_SHIFT));
}

TsJoiningType
TsUnicode_getJoiningType(TsUInt32 c)
{
    TsUInt32 props;

    props = tsBidiProps[getBidiPropsIndex(c)];
    return ((TsJoiningType)((props & TS_JOINING_TYPE_MASK) >> TS_JOINING_TYPE_SHIFT));
}

TsBidiBracketClass
TsUnicode_getBracketType(TsUInt32 c)
{
    TsUInt32 props;

    props = tsBidiProps[getBidiPropsIndex(c)];
    return ((TsBidiBracketClass)((props & TS_BIDI_BRACKET_MASK) >> TS_BIDI_BRACKET_SHIFT));
}

TsBool
TsUnicode_isMirrored(TsUInt32 c)
{
    TsUInt32 props;

    props = tsBidiProps[getBidiPropsIndex(c)];
    return ((TsBool)(((props & TS_CHAR_MIRROR_MASK) != 0)  ? 1 : 0));
}

TsUInt32
TsUnicode_getCharMirror(TsUInt32 c)
{
    int index;

    index = getBidiPropsIndex(c);
    return (c + tsMirroringOffset[index]);
}
#endif /* TS_NO_BIDIRECTIONAL_6_2*/
#endif /* TS_NO_BIDIRECTIONAL */
/*lint -fpn */ /* turn off checking for NULL pointer issues */
