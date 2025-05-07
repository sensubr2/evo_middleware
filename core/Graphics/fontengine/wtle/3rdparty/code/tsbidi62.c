/*****************************************************************************
 *
 *  tsbidi62.c - Implements bidirectional algorithm and bidi-releated properties
 *                  as per Unicode 6.2 specfication
 *
 *  Copyright (C) 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsbidi.h"

#ifndef TS_NO_BIDIRECTIONAL
#ifndef TS_NO_BIDIRECTIONAL_6_2

#include "tsunicde.h"
#include "tsbiddat62.h"

#ifndef TS_IS_ODD
#define TS_IS_ODD(x) ((x & 0x01) != 0)
#endif

#ifndef TS_IS_EVEN
#define TS_IS_EVEN(x) ((x & 0x01) == 0)
#endif

#define TS_BIDI_MAX_EMBEDDING_LEVEL 61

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
    } else if(((c >= 'G') && (c <= 'Z')) || (c == 0x0005))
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
    } else
    {
        /* TS_BIDI_DEBUG_MSG("Error: unable to correctly assign a class to: U+%04lx\n", c)); */
        charClass = TS_BIDI_WS;
    }

    return charClass;
}
#endif


#ifdef TS_BIDI_DEBUG
static void TS_BIDI_DEBUG_printType(TsBidiCharClass bidiType)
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
        default:
            TS_PRINTF_DEBUG(("ERROR: encountered unexpected sentinel value.\n"));
            TS_ASSERT(0);
            break;
    }
}


static void TS_BIDI_DEBUG_printDir(TsBidiCharClass bidiType)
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
}


static void TS_BIDI_DEBUG_printTypes(
    TsBidiTextObj * textObj,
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
}


static void TS_BIDI_DEBUG_printDirs(
    TsBidiTextObj * textObj,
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
}


static void TS_BIDI_DEBUG_printLevels(
    TsBidiTextObj * textObj,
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
}

#endif /* TS_BIDI_DEBUG */

static TsBool
isEmbeddingOrOverrideCode(TsBidiCharClass bidiType)
{
    /* This routine returns TRUE if the bidi type is directional embedding code,
       a directional override code, a directional format pop, or a boundary
       neutral code. */

    if ((bidiType == TS_BIDI_RLE) ||
        (bidiType == TS_BIDI_LRE) ||
        (bidiType == TS_BIDI_RLO) ||
        (bidiType == TS_BIDI_LRO) ||
        (bidiType == TS_BIDI_PDF) ||
        (bidiType == TS_BIDI_BN))
    {
        return TRUE;
    }

    return FALSE;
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
        case TS_BIDI_R:
        case TS_BIDI_RLE:
        case TS_BIDI_RLO:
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
    TsUInt8 prevLevel, currLevel, nextLevel;

    localIndex = index + 1;
    prevLevel = textObj->getLevel(textObj, localIndex);
    nextLevel = paragraphEmbeddingLevel; /* tentative value */
    while(localIndex <= endOfParaIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, localIndex);
        currLevel = textObj->getLevel(textObj, localIndex);
        if(currLevel != prevLevel)
            break;
        if(!isEmbeddingOrOverrideCode(currType))
        {
            nextLevel = currLevel;
            break;
        }
        localIndex++;
    }

    return nextLevel;
}

static TsUInt8
get_SOR_And_EOR_And_Run_Types(
    TS_CONST TsBidiTextObj * textObj,
    TsUInt8 paragraphEmbeddingLevel,
    TsUInt8 prevExplicitLevel,
    TsInt32 endOfParaIndex,
    TsInt32 startOfRunIndex,
    TsInt32 endOfRunIndex,
    TsBidiCharClass * SOR_type,
    TsBidiCharClass * EOR_type,
    TsBidiCharClass * Run_type
)
{
    TsUInt8 adjacentLevel;
    TsUInt8 currentLevel;
    TsInt32 index;
    TsBidiCharClass currType;

    /*

    X10. The remaining rules are applied to each run of characters at
    the same level. For each run, determine the start-of-level-run (sor)
    and end-of-level-run (eor) type, either L or R. This depends on the
    higher of the two levels on either side of the boundary (at the
    start or end of the paragraph, the level of the 'other' run is the
    base embedding level). If the higher level is odd, the type is R,
    otherwise it is L.

    For example:

    Levels:  0   0   0   1   1   1   2

    Runs:   <--- 1 ---> <--- 2 ---> <3>

    Run 1 is at level 0, sor is L, eor is R.
    Run 2 is at level 1, sor is R, eor is L.
    Run 3 is at level 2, sor is L, eor is L.

    For two adjacent runs, the eor of the first run is the same as the sor of the second.

    */
    currentLevel = textObj->getLevel(textObj, startOfRunIndex);

    if(TS_IS_ODD(currentLevel))
    {
        *Run_type = TS_BIDI_R;
    } else
    {
        *Run_type = TS_BIDI_L;
    }

    adjacentLevel = prevExplicitLevel;
    if(TS_IS_ODD(MAX(adjacentLevel, currentLevel)))
    {
        *SOR_type = TS_BIDI_R;
    } else
    {
        *SOR_type = TS_BIDI_L;
    }

    if(endOfRunIndex == endOfParaIndex)
    {
        adjacentLevel = paragraphEmbeddingLevel;
    } else
    {
        adjacentLevel = getNextLevel(textObj, endOfRunIndex, endOfParaIndex, paragraphEmbeddingLevel);
    }
    if(TS_IS_ODD(MAX(currentLevel, adjacentLevel)))
    {
        *EOR_type = TS_BIDI_R;
    } else
    {
        *EOR_type = TS_BIDI_L;
    }
    for(index = startOfRunIndex; index <= endOfRunIndex; index++)
    {
        /* if there is a strong types in this run, then update the prevExplictLevel to the currentLevel */
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
        if(!isEmbeddingOrOverrideCode(currType))
            return currentLevel;
    }

    /* if there were no strong types in this run, don't update the prevExplictLevel */
    return prevExplicitLevel;
}


static TsUInt8 findParagraphImplicitEmbeddingLevel(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsUInt8  level;
    TsInt32 index;
    TsBidiCharClass currType;

    /* Implements rules P2 & P3 */

    /*
    P2. In each paragraph, find the first character of type L, AL, or R.

    Because paragraph separators delimit text in this algorithm, this will
    generally be the first strong character after a paragraph separator or at
    the very beginning of the text. Note that the characters of type LRE, LRO,
    RLE, RLO are ignored in this rule. This is because typically they are used
    to indicate that the embedded text is the opposite direction than the
    paragraph level.
    */

    /*
    P3. If a character is found in P2 and it is of type AL or R, then set the
        paragraph embedding level to one; otherwise, set it to zero.

    Note that when a higher-level protocol specifies the paragraph level, it is
    not necessary to apply rules P2 and P3.
    */

    level = 0;
    for(index = startIndex; index <= endIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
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


static void pushLevelAndOverride(
    TS_CONST TsBidiStackObj * stackObj,
    TsUInt8 level,
    TsUInt8 override
)
{
    TsBool successfullPush;
    TsUInt8 temp;

    /* This routine pushes a pair of values (level, override) onto the stack.
       If only half the values can be pushed on the stack due to stack overflow,
       it pops the half that was pushed so that the stack will remain in sync
       with respect to the pair-wise pop sequence. */

    successfullPush = stackObj->push(stackObj, level);

    if(successfullPush)
    {
        successfullPush = stackObj->push(stackObj, override);
        if(successfullPush == FALSE)
        {
            /* If we failed to push the 2nd half of the pair, pop the first half
            so the stack does not have only half of a pair of values on it. */
            (void)stackObj->pop(stackObj, &temp);
        }
    }
}


static void popLevelAndOverride(
    TS_CONST TsBidiStackObj * stackObj,
    TsUInt8 *level,
    TsUInt8 *theOverride
)
{
    TsUInt8 tempLevel, tempOverride;
    TsBool successfulPop;

    /* This routine pops a pair of values (level, override) off the stack.
       If either of the two pops were unsuccessful, it leaves (level, override) unchanged */

    successfulPop = stackObj->pop(stackObj, &tempOverride);
    if(successfulPop)
    {
        successfulPop = stackObj->pop(stackObj, &tempLevel);
        if(successfulPop)
        {
            *level = (TsUInt8)tempLevel;
            *theOverride = tempOverride;
        }
    }
}


static void clearLevelAndOverrideStack(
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
}


static void processExplicitTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex,
    TsUInt8  paragraphEmbeddingLevel,
    TS_CONST TsBidiStackObj * stackObj
)
{
    TsInt32 index;
    TsUInt8  currEmbeddingLevel;
    TsUInt8  newEmbeddingLevel;
    TsUInt8  higherLevelProtocolDirectionalOverride;
    TsUInt8  directionalOverride;
    TsUInt16 currType;

    /* Implements rules X1-X9 */
    TS_BIDI_DEBUG_MSG(("processExplicitTypes()\n"));
    /*

    X1. Begin by setting the current embedding level to the paragraph embedding
    level. Set the directional override status to neutral. Process each
    character iteratively, applying rules X2 through X9. Only embedding levels
    from 0 to 61 are valid in this phase.

    In the resolution of levels in rules I1 and I2, the maximum embedding level
    of 62 can be reached.

    */
    currEmbeddingLevel = paragraphEmbeddingLevel;
    directionalOverride = TS_NEUTRAL_DIRECTION;

    for(index=startIndex; index <= endIndex; index++)
    {
        currType = textObj->getType(textObj, index);
        higherLevelProtocolDirectionalOverride = textObj->getOverride(textObj, index);

        newEmbeddingLevel = currEmbeddingLevel;
        switch(currType)
        {
            /*

            X2. With each RLE, compute the least greater odd embedding level.

                a. If this new level would be valid, then this embedding code is
                valid. Remember (push) the current embedding level and override
                status. Reset the current level to this new level, and reset the
                override status to neutral.

                b. If the new level would not be valid, then this code is
                invalid. Don't change the current level or override status.

                For example, level 0 => 1; levels 1, 2 => 3; levels 3, 4 => 5;
                ...59,60 => 61; above 60, no change (don't change levels with
                RLE if the new level would be invalid).

            */
            case TS_BIDI_RLE:
                newEmbeddingLevel = leastGreaterOddEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL)
                {
                    pushLevelAndOverride(stackObj, currEmbeddingLevel, directionalOverride);
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                }
                break;
            /*

            X3. With each LRE, compute the least greater even embedding level.

                a. If this new level would be valid, then this embedding code is
                valid. Remember (push) the current embedding level and override
                status. Reset the current level to this new level, and reset the
                override status to neutral.

                b. If the new level would not be valid, then this code is
                invalid. Don't change the current level or override status.

                For example, levels 0, 1 => 2; levels 2, 3 => 4; levels 4, 5 => 6;
                ...58, 59 => 60; above 59, no change (don't change levels with LRE
                if the new level would be invalid).

            */
            case TS_BIDI_LRE:
                newEmbeddingLevel = leastGreaterEvenEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL)
                {
                    pushLevelAndOverride(stackObj, currEmbeddingLevel, directionalOverride);
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_NEUTRAL_DIRECTION;
                }
                break;
            /*

            Explicit Overrides

                An explicit directional override sets the embedding level in the
                same way the explicit embedding codes do, but also changes the
                directional character type of affected characters to the
                override direction.

            */

            /*

            X4. With each RLO, compute the least greater odd embedding level.

                a. If this new level would be valid, then this embedding code is
                valid. Remember (push) the current embedding level and override
                status. Reset the current level to this new level, and reset the
                override status to right-to-left.

                b. If the new level would not be valid, then this code is invalid.
                Don't change the current level or override status.

            */

            case TS_BIDI_RLO:
                newEmbeddingLevel = leastGreaterOddEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL)
                {
                    pushLevelAndOverride(stackObj, currEmbeddingLevel, directionalOverride);
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_RTL_DIRECTION;
                }
                break;
            /*

            X5. With each LRO, compute the least greater even embedding
            level.

                a. If this new level would be valid, then this embedding
                code is valid. Remember (push) the current embedding level
                and override status. Reset the current level to this new
                level, and reset the override status to left-to-right.

                b. If the new level would not be valid, then this code is
                invalid. Don't change the current level or override status.

            */
            case TS_BIDI_LRO:
                newEmbeddingLevel = leastGreaterEvenEmbeddingLevel(currEmbeddingLevel);
                if(newEmbeddingLevel <= TS_BIDI_MAX_EMBEDDING_LEVEL)
                {
                    pushLevelAndOverride(stackObj, currEmbeddingLevel, directionalOverride);
                    currEmbeddingLevel = newEmbeddingLevel;
                    directionalOverride = TS_LTR_DIRECTION;
                }
                break;
            /*
            X6. For all types besides RLE, LRE, RLO, LRO, and PDF:

                a. Set the level of the current character to the current
                embedding level.

                b. Whenever the directional override status is not neutral,
                reset the current character type to the directional override
                status.

                If the directional override status is neutral, then characters
                retain their normal types: Arabic characters stay AL, Latin
                characters stay L, neutrals stay N, and so on. If the
                directional override status is R, then characters become R. If
                the directional override status is L, then characters become L.

            */
            case TS_BIDI_BN: /* except BN, apparently */
                break;
            default:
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

            Terminating Embeddings and Overrides

                There is a single code to terminate the scope of the current
                explicit code, whether an embedding or a directional override. All
                codes and pushed states are completely popped at the end of
                paragraphs.

            */

            /*

            X7. With each PDF, determine the matching embedding or override
                code. If there was a valid matching code, restore (pop) the last
                remembered (pushed) embedding level and directional override.

            */
            case TS_BIDI_PDF:
                popLevelAndOverride(stackObj, &newEmbeddingLevel, &directionalOverride);
                break;
            /*

            X8. All explicit directional embeddings and overrides are completely
                terminated at the end of each paragraph. Paragraph separators
                are not included in the embedding.

            */
            case TS_BIDI_B:
                clearLevelAndOverrideStack(stackObj);
                currEmbeddingLevel = paragraphEmbeddingLevel;
                directionalOverride = TS_NEUTRAL_DIRECTION;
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
        if(currType == TS_BIDI_PDF)
        {
            currEmbeddingLevel = newEmbeddingLevel;
        }
    } /* end of for() */

    /* Make sure stack got cleared. */
    clearLevelAndOverrideStack(stackObj);
}


static TsBool is_EN_AtEndOf_ET_Run(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startIndex,
    TsInt32 endIndex
)
{
    TsInt32 index;
    TsBool isEN_AtEnd;
    TsBidiCharClass currType;

    isEN_AtEnd = FALSE;
    for(index = startIndex; index <= endIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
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
    TsInt32 endOfRunIndex,
    TsBidiCharClass EOR_type
)
{
    TsBidiCharClass nextCharType, currType;
    TsInt32 localIndex;

    localIndex = index + 1;

    nextCharType = EOR_type; /* tentative value */
    while(localIndex <= endOfRunIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, localIndex);
        if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            nextCharType = currType;
            break;
        }
        localIndex++;
    }

    return nextCharType;
}

static void processWeakTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startOfRunIndex,
    TsInt32 endOfRunIndex,
    TsBidiCharClass SOR_type,
    TsBidiCharClass EOR_type
)
{
    TsBidiCharClass prevType, currType, nextType, newType;
    TsBidiCharClass prevStrongType, prevNonET_Type;
    TsInt32 index;
    TsBool prevWasEN;

    /* Implements rules W1-W7 */
    TS_BIDI_DEBUG_MSG(("processWeakTypes()\n"));

    prevWasEN = FALSE;
    prevType = SOR_type;
    prevStrongType = SOR_type;
    prevNonET_Type = SOR_type;
    for(index = startOfRunIndex; index <= endOfRunIndex; index++)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);

        /* Skip over RLE, RLO, LRE, LRO, PDF, and BN codes per rule X9.*/
        if(isEmbeddingOrOverrideCode(currType)) /* X9 */
            continue;

        newType = currType; /* tentative value */
        switch(currType)
        {
            /*

            W1. Examine each non-spacing mark (NSM) in the level run, and change
            the type of the NSM to the type of the previous character. If the
            NSM is at the start of the level run, it will get the type of sor.

            Assume in this example that sor is R:

            AL  NSM NSM => AL  AL  AL

            sor NSM     => sor R
            */
            case TS_BIDI_NSM:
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
                nextType = getNextCharType(textObj, index, endOfRunIndex, EOR_type);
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
                nextType = getNextCharType(textObj, index, endOfRunIndex, EOR_type);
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
                } else if(is_EN_AtEndOf_ET_Run(textObj, index, endOfRunIndex)  &&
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

        /*

        W2. Search backwards from each instance of a European number until the first
        strong type (R, L, AL, or sor) is found. If an AL is found, change the type
        of the European number to Arabic number.

        AL EN    => AL AN

        AL N EN  => AL N AN

        sor N EN => sor N EN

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
        the first strong type (R, L, or sor) is found. If an L is found,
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
            textObj->setType(textObj, index, (TsUInt8)newType);
        }
        prevType = newType;
        if(isStrongType(currType))
        {
            prevStrongType = currType;
        }
    } /* for() */
}


static TsInt32 findEndOfNeutralsRun(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startOfNeutralsIndex,
    TsInt32 endOfRunIndex
)
{
    TsInt32 index;
    TsBidiCharClass currType;

    /* This routine is used to identify the end of a run of neutrals for use in
       implementing rule N1. */

    index = startOfNeutralsIndex + 1;
    while(index <= endOfRunIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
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


static void processNeutralTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startOfRunIndex,
    TsInt32 endOfRunIndex,
    TsBidiCharClass SOR_type,
    TsBidiCharClass EOR_type,
    TsBidiCharClass runEmbeddingType
)
{
    TsBidiCharClass currType, newType;
    TsBidiCharClass nextNonNeutralType;
    TsBidiCharClass prevDirectionType, nextDirectionType;

    TsInt32 index;
    TsInt32 neutralsIndex, startOfNeutralsIndex, endOfNeutralsIndex;

    /* Implements rules N1 and N2 */
    TS_BIDI_DEBUG_MSG(("processNeutralTypes()\n"));
    /*

    N1. A sequence of neutrals takes the direction of the surrounding strong
    text if the text on both sides has the same direction. European and Arabic
    numbers act as if they were R in terms of their influence on neutrals.
    Start-of-level-run (sor) and end-of-level-run (eor) are used at level run
    boundaries.

    R  N  R  => R  R  R
    L  N  L  => L  L  L
    R  N  AN => R  R  AN
    AN N  R  => AN R  R
    R  N  EN => R  R  EN
    EN N  R  => EN R  R
    */
    /*
    N2. Any remaining neutrals take the embedding direction.

    N => e

    Assume in this example that eor is L, and sor is R:

    L   N eor => L   L eor
    R   N eor => R   e eor
    sor N L   => sor e L
    sor N R   => sor R R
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
    prevDirectionType = SOR_type;
    TS_BIDI_DEBUG_MSG(("SOR_type: %d\n", SOR_type));
    TS_BIDI_DEBUG_MSG(("Run_Embedding_Type: %d\n", runEmbeddingType));

    index = startOfRunIndex;
    while(index <= endOfRunIndex)
    {
        currType = (TsBidiCharClass)textObj->getType(textObj, index);
        if(!isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            if(isNeutralType(currType))
            {
                startOfNeutralsIndex = index;
                endOfNeutralsIndex = findEndOfNeutralsRun(textObj, startOfNeutralsIndex, endOfRunIndex);
                nextNonNeutralType = getNextCharType(textObj, endOfNeutralsIndex, endOfRunIndex, EOR_type);
                nextDirectionType = getDirectionFromType(nextNonNeutralType);
                if(prevDirectionType == nextDirectionType)
                {
                    newType = prevDirectionType;
                } else
                {
                    newType = runEmbeddingType;
                }

                for(neutralsIndex = startOfNeutralsIndex; neutralsIndex <= endOfNeutralsIndex; neutralsIndex++)
                {
                    textObj->setType(textObj, neutralsIndex, (TsUInt8)newType);
                }

                index = endOfNeutralsIndex;
            } else
            {
                prevDirectionType = getDirectionFromType(currType);
            }
        }
        index++;
    }
}


static TsUInt8 processImplicitTypes(
    TS_CONST TsBidiTextObj * textObj,
    TsInt32 startOfRunIndex,
    TsInt32 endOfRunIndex,
    TsUInt8  prevImplicitLevel
)
{
    TsInt32 index;
    TsUInt8  currLevel;
    TsUInt8  newLevel;
    TsUInt8  prevLevel;
    TsBidiCharClass currType;

    /* Implements rules I1 and I2 */
    TS_BIDI_DEBUG_MSG(("processImplicitTypes()\n"));

    /*

    In the final phase, the embedding level of text may be increased, based upon
    the resolved character type. Right-to-left text will always end up with an
    odd level, and left-to-right and numeric text will always end up with an
    even level. In addition, numeric text will always end up with a higher level
    than the paragraph level. (Note that it is possible for text to end up at
    levels higher than 61 as a result of this process.) This results in the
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
    prevLevel = prevImplicitLevel;
    for(index = startOfRunIndex; index <= endOfRunIndex; index++)
    {
        currLevel = textObj->getLevel(textObj, index);
        currType = (TsBidiCharClass)textObj->getType(textObj, index);

        if(isEmbeddingOrOverrideCode(currType)) /* X9 */
        {
            newLevel = prevLevel;
        } else
        {
            if(TS_IS_EVEN(currLevel))
            {
                switch(currType)
                {
                    case TS_BIDI_R:
                        newLevel = currLevel+1;
                        break;
                    case TS_BIDI_AN:
                    case TS_BIDI_EN:
                        newLevel = currLevel+2;
                        break;
                    case TS_BIDI_L:
                    default:
                        newLevel = currLevel;
                        break;
                }
            } else
            {
                switch(currType)
                {
                    case TS_BIDI_L:
                    case TS_BIDI_AN:
                    case TS_BIDI_EN:
                        newLevel = currLevel+1;
                        break;
                    case TS_BIDI_R:
                    default:
                        newLevel = currLevel;
                        break;
                }
            }
        }
        textObj->setLevel(textObj, index, newLevel);
        prevLevel = newLevel;
    }
    return prevLevel;
}


static void processWhitespace(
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
    3. any sequence of whitespace characters preceding a segment
    separator or paragraph separator, and
    4. any sequence of white space characters at the end of the line.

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
            if(currType == TS_BIDI_WS)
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
}


void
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
}


static void reorderLevel(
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
}


static int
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


/* public */
void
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
    TsUInt8  paragraphEmbeddingLevel;
    TsUInt8  prevImplicitLevel;
    TsUInt8  prevExplicitLevel;
    TsInt32 startOfParaIndex;
    TsInt32 endOfParaIndex;
    TsInt32 startOfRunIndex;
    TsInt32 endOfRunIndex;
    TsInt32 index;

    TsBidiCharClass runEmbeddingType;
    TsBidiCharClass SOR_type;
    TsBidiCharClass EOR_type;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(textObj);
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


    EOR_type = TS_BIDI_L;

    if(hasExplicitParagraphEmbeddingLevel)
    {
        paragraphEmbeddingLevel = explicitParagraphEmbeddingLevel;
    } else
    {
        paragraphEmbeddingLevel = 0; /* tentative value */
    }

    startOfParaIndex = startIndex;

    /* Note: assignDirectionalTypes() returns TRUE only a character that would affect bidi levels is found */
    if((assignDirectionalTypes(textObj, startIndex, endIndex)) || hasExplicitParagraphEmbeddingLevel)
    {
        if(bidiNeeded != NULL)
            *bidiNeeded = TRUE;
        endOfParaIndex = endIndex;
        TS_BIDI_DEBUG_MSG(("Para: %lu, %lu\n", startOfParaIndex, endOfParaIndex));
        if(hasExplicitParagraphEmbeddingLevel == FALSE)
        {
            paragraphEmbeddingLevel = findParagraphImplicitEmbeddingLevel(textObj, startOfParaIndex, endOfParaIndex);
        }

        processExplicitTypes( /* X1 - X9 */
            textObj, startOfParaIndex, endOfParaIndex, paragraphEmbeddingLevel,
            stackObj);
        TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

        /*

        X10. The remaining rules are applied to each run of characters at
        the same level. For each run, determine the start-of-level-run (sor)
        and end-of-level-run (eor) type, either L or R. This depends on the
        higher of the two levels on either side of the boundary (at the
        start or end of the paragraph, the level of the 'other' run is the
        base embedding level). If the higher level is odd, the type is R,
        otherwise it is L.

        For example:

        Levels:  0   0   0   1   1   1   2

        Runs:   <--- 1 ---> <--- 2 ---> <3>

        Run 1 is at level 0, sor is L, eor is R.
        Run 2 is at level 1, sor is R, eor is L.
        Run 3 is at level 2, sor is L, eor is L.

        For two adjacent runs, the eor of the first run is the same as the sor of the second.

        */
        startOfRunIndex = startOfParaIndex;
        prevImplicitLevel = 0;
        prevExplicitLevel = paragraphEmbeddingLevel;
        do
        {
            TS_BIDI_DEBUG_MSG(("----------------------------------------\n"));
            endOfRunIndex = findEndOfLevelRun(textObj, endOfParaIndex, startOfRunIndex);
            prevExplicitLevel = get_SOR_And_EOR_And_Run_Types(textObj, paragraphEmbeddingLevel, prevExplicitLevel, endOfParaIndex, startOfRunIndex, endOfRunIndex, &SOR_type, &EOR_type, &runEmbeddingType);
            TS_BIDI_DEBUG_MSG(("startOfRunIndex: %lu, endOfRunIndex: %lu\n", startOfRunIndex, endOfRunIndex));
            TS_BIDI_DEBUG_MSG(("SOR: %d, EOR: %d\n", SOR_type, EOR_type));


            /* W1 - W7 */
            processWeakTypes(textObj, startOfRunIndex, endOfRunIndex, SOR_type, EOR_type);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);


            /* N1 - N2 */
            processNeutralTypes(textObj, startOfRunIndex, endOfRunIndex, SOR_type,  EOR_type, runEmbeddingType);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            /* I1 - I2 */
            prevImplicitLevel = processImplicitTypes(textObj, startOfRunIndex, endOfRunIndex, prevImplicitLevel);
            TS_BIDI_DEBUG_INFO(textObj, startIndex, endIndex);

            startOfRunIndex = endOfRunIndex + 1;
        } while (startOfRunIndex <= endOfParaIndex);
    } else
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
}


/* public */
void TsBidi_reorderByLevels(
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
    See Section 5.14, Rendering Non-Spacing Marks of [Unicode] for more
    information.
    */

    /* Note: L3 is implemented in tsshp_ar.c in the function reorderArabicDiacritics() */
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

#endif /* TS_NO_BIDIRECTIONAL_6_2 */
#endif /* TS_NO_BIDIRECTIONAL */

/*lint -fpn */ /* turn off checking for NULL pointer issues */
