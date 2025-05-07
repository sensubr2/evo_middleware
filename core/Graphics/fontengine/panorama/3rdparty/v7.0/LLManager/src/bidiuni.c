/*
 * bidiuni.c
 * $Header: /home/archive/Panorama/layout/LLManager/src/bidiuni.c,v 1.39 2012/02/09 14:21:47 manish Exp $
 * Font Fusion Copyright (c) 2005-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Lokesh
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */

#ifndef LLM_LLCONFIG_HEADER
#include "LLConfig.h"
#else
#include LLM_LLCONFIG_HEADER
#endif 
#include LLM_OTFCOMMON_HEADER
#include LLM_LLMLIST_HEADER
#include LLM_LLMANAGERPRVT_HEADER

#ifdef __cplusplus
extern "C" {
#endif  

#if !defined(ENABLE_UDB_SUPPORT) || defined(ENABLE_BIDIR)
uint8 getUniDataValue (LLMUnicode unicode);
#endif 

#ifdef ENABLE_BIDIR
LLM_DECL_FORMATBIDIRLINE;
LLM_DECL_FORMATBIDIRPARA;
#endif 

const uint8 * LLM_getUniData();

void getUniDataValues (UniListNode * pStart, UniListNode * pEnd INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv));
#ifdef ENABLE_BIDI_MIRRORING
LLMUnicode Decl_LLM_Get_Mirror_Unicode;
#endif 
	
#ifdef __cplusplus
}
#endif  




enum
{
    
    ON = 0,  
    L,       
    R,       
    AN,      
    EN,      
    AL,      
    NSM,     
    CS,      
    ES,      
    ET,      

	
    BN,      

	
    S,       
    WS,      
    B,       

	
    RLO,	
    RLE,	
    LRO,	
    LRE,	
    PDF,	

	
    N = ON   
};


#include LLM_UDB_HEADER



enum
{
    
    nL = L,         
    En = 3 << 4,    
    Rn = R << 4,    
    Ln = L << 4,    
    In = (1<<8),    
    LnL = (1<<4)+L, 
};


#ifdef ENABLE_BIDIR



#define LLM_Odd(x) ((x) & 1)

static const int LRM = 4;
static const int RLM = 5;
static const int LS = 0x13;


static const int NTypes[] =
{
		N,      
		L,      
		R,      
		AN,     
		EN,     
		AL,     
		NSM,    
		CS,     
		ES,     
		ET,     
		BN,     
		N,      
		N,      
		B,      
		RLO,    
		RLE,    
		LRO,    
		LRE,    
		PDF,    
		ON,		
};

#ifdef ENABLE_REAL_UDB_DATA

#define ClassFromChN(__ch)  (uint8)NTypes[__ch]
#define ClassFromChWS(__ch)  __ch

#else

static uint8
ClassFromChN(uint8 ch INCLUDE_ARG_GRACEFULLY(llmEnv))
{
    LLM_CLIENT_ASSERT(((ch >= 0) && (ch < 0x7f)), LLM_ERR_INTERNAL_BIDIR, llmEnv);
    return (uint8)NTypes[ch];
}


static uint8
ClassFromChWS(uint8 ch INCLUDE_ARG_GRACEFULLY(llmEnv))
{
    LLM_CLIENT_ASSERT(((ch >= 0) && (ch < 0x7f)), LLM_ERR_INTERNAL_BIDIR, llmEnv);
    return ch;
}

#endif 



static void
runReverse(RunListNode * runFirst , RunListNode * runLast, 
		   RunListNode ** runStart, RunListNode ** runEnd,
		   RunListNode ** runHead , RunListNode ** runTail 
		   INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	RunListNode * rNode = runFirst;
	GidListNode * cNode1;
	GidListNode * cNode2;
	RunListNode * rNode1 = runLast;
	register GidListNode * tmp;
	

	UNUSED(runTail);
	UNUSED(runHead);
	
	if((runFirst) != (runLast))
	{
		register RunListNode * tmpRun;
		RunListNode * rNode2;
		
		rNode1 = runFirst;
		rNode2 = runLast;
		
		do
		{
			LLM_CLIENT_ASSERT((rNode1 != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);
			LLM_CLIENT_ASSERT((rNode2 != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);
			
			tmpRun = rNode1->data.dNext;
			rNode1->data.dNext = rNode2->data.dNext;
			rNode2->data.dNext = tmpRun;
			
			if(rNode1->data.dNext != NULL)
			{
				rNode1->data.dNext->data.dPrev = rNode1;
			}
			
			if(rNode2->data.dNext != NULL)
			{
				rNode2->data.dNext->data.dPrev = rNode2;
			}
			
			tmpRun = rNode1->data.dPrev;
			rNode1->data.dPrev = rNode2->data.dPrev;
			rNode2->data.dPrev = tmpRun;
			
			if(rNode1->data.dPrev != NULL)
			{
				rNode1->data.dPrev->data.dNext = rNode1;
			}
			
			if(rNode2->data.dPrev != NULL)
			{
				rNode2->data.dPrev->data.dNext = rNode2;
			}		
			
			
			
			cNode1 = rNode1->data.dgStart->data.dPrev;
			cNode2 = rNode2->data.dgStart->data.dPrev;
			rNode1->data.dgStart->data.dPrev = cNode2;
			rNode2->data.dgStart->data.dPrev = cNode1;
			
			if(cNode1 != NULL)
			{
				cNode1->data.dNext = rNode2->data.dgStart;
			}

			if(cNode2 != NULL)
			{
				cNode2->data.dNext = rNode1->data.dgStart;
			}

			
			cNode1 = rNode1->data.dgEnd->data.dNext;
			cNode2 = rNode2->data.dgEnd->data.dNext;
			rNode1->data.dgEnd->data.dNext = cNode2;
			rNode2->data.dgEnd->data.dNext = cNode1;
			
			if(cNode1 != NULL)
			{
				cNode1->data.dPrev = rNode2->data.dgEnd;
			}
			
			if(cNode2 != NULL)
			{
				cNode2->data.dPrev = rNode1->data.dgEnd;
			}
			
			
			if(rNode1 == *runStart)
			{
				*runStart = rNode2;
			}
			
			if(rNode2 == *runEnd)
			{
				*runEnd = rNode1;
			}
			
			
			tmpRun = rNode1;
			rNode1 = rNode2->data.dNext;
			rNode2 = tmpRun->data.dPrev;
			
		}while((rNode1 != rNode2) && (rNode1->data.dPrev != rNode2));
		
		
		rNode = runLast;
		rNode1 = runFirst;
		
	}
	
	
	do
	{
		cNode1 = rNode->data.dgStart;
		cNode2 = rNode->data.dgEnd;
		
		if(cNode1 != cNode2)
		{
			
			do
			{
				LLM_CLIENT_ASSERT((cNode1 != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);
				LLM_CLIENT_ASSERT((cNode2 != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);
				
				tmp = cNode1->data.dNext;
				cNode1->data.dNext = cNode2->data.dNext;
				cNode2->data.dNext = tmp;
				
				if(cNode1->data.dNext != NULL)
				{
					cNode1->data.dNext->data.dPrev = cNode1;
				}
				
				if(cNode2->data.dNext != NULL)
				{
					cNode2->data.dNext->data.dPrev = cNode2;
				}
				
				tmp = cNode1->data.dPrev;
				cNode1->data.dPrev = cNode2->data.dPrev;
				cNode2->data.dPrev = tmp;
				
				if(cNode1->data.dPrev != NULL)
				{
					cNode1->data.dPrev->data.dNext = cNode1;
				}
				
				if(cNode2->data.dPrev != NULL)
				{
					cNode2->data.dPrev->data.dNext = cNode2;
				}
				
				tmp = cNode1;
				cNode1 = cNode2->data.dNext;
				cNode2 = tmp->data.dPrev;
				
			}while((cNode1 != cNode2) && (cNode1->data.dPrev != cNode2));
			
			tmp = rNode->data.dgStart;
			rNode->data.dgStart =  rNode->data.dgEnd;
			rNode->data.dgEnd = tmp;
			
		}

		
		if(rNode == rNode->data.line->data.dRunStart)
		{
			rNode->data.dgStart->data.dPrev = NULL;
		}

		if(rNode == rNode->data.line->data.dRunEnd)
		{
			rNode->data.dgEnd->data.dNext = NULL;
		}
		
		if(rNode->data.dPrev != NULL)
		{
			rNode->data.dgStart->data.dPrev = rNode->data.dPrev->data.dgEnd;
			rNode->data.dPrev->data.dgEnd->data.dNext = rNode->data.dgStart;
		}

		rNode = rNode->data.dNext;
		
		
		
		
	}while(rNode != rNode1->data.dNext);
	
}



static void
setDeferredRun(GidListNode * pStart, int cval, int iStart, uint8 nval)
{
	register int i;
	GidListNode * cNode = pStart;

	UNUSED(iStart);

	for (i = 0; i < cval; i++)
    {
		cNode = cNode->prev;

		cNode->data.bType = nval;
    }

}



#ifndef ENABLE_FORCE_LTR_DIRECTION
static uint8
baseLevel(GidListNode *pStart, GidListNode *pEnd
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
		  , LLMBidiControl bCtrl
#endif 
		  INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv)
)
{
	register GidListNode * cNode = pStart;
	register GidListNode * cEnd =  pEnd->next;

#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	LLM_CLIENT_ASSERT((bCtrl != LLMNoBidi), LLM_ERR_INTERNAL_BIDIR, llmEnv);
	
	if(LLMDefaultBidi == bCtrl)
#endif 
	{
		
		do
		{
			switch (cNode->data.bType )
			{
					
#ifndef ENABLE_FORCE_RTL_DIRECTION
					
				case L:
					return (uint8)0;
#endif 
					
					
				case R:
				case AL:
					return (uint8)1;
			}
			
			cNode = cNode->next;
			
		}while(cNode != cEnd);
	}
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	else if(LLMForceRtoL == bCtrl)
	{
		do
		{
			switch (cNode->data.bType )
			{					
					
				case R:
				case AL:
					return (uint8)1;
			}
			
			cNode = cNode->next;
			
		}while(cNode != cEnd);		
	}
	else
	{
		
		do
		{
			if(L == cNode->data.bType )
			{
				
				return (uint8)0;
			}
			
			cNode = cNode->next;
			
		}while(cNode != cEnd);
		
		return 1;
		
	}
#endif 

    return (uint8)0;

}
#else
#define baseLevel(__pStart, __pEnd) 0
#endif 


#define LLM_GreaterEven(__i) (uint8)(LLM_Odd(__i) ? (__i + 1) : (__i + 2))


#define LLM_GreaterOdd(__i) (uint8)(LLM_Odd(__i) ? (__i + 2) : (__i + 1))


#define LLM_EmbeddingDirection(__level) (uint8)(LLM_Odd(__level) ? R : L)


static const int STACK_MAX_LEVEL = 61; 



static GidListNode *
resolveExplicit(GidListNode * pStart, GidListNode *pEnd, uint8 level, uint8 dir, int nNest INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
    
    int nLastValid = nNest;
	register uint8 cls;
	register GidListNode * cNode = pStart;
	register GidListNode * lastNode = pEnd->next;


    
	
    LLM_CLIENT_ASSERT((nNest >= 0  && level <= STACK_MAX_LEVEL), LLM_ERR_INTERNAL_BIDIR, llmEnv);

    
	do
    {
		cls = cNode->data.bType;

		switch (cls)
        {
        case LRO:
        case LRE:
            nNest++;
			if((LLM_GreaterEven(level) <= STACK_MAX_LEVEL) && (cNode != pEnd))
            {
				cNode->data.bLevel = LLM_GreaterEven(level);
				cNode->data.bType = BN;
				cNode =  resolveExplicit(cNode->next, pEnd, cNode->data.bLevel, (uint8)(cls == LRE ? N : L), nNest INCLUDE_ARG_GRACEFULLY(llmEnv));
                nNest--;
                continue;
            }

			cls = cNode->data.bType = BN;
            break;

        case RLO:
        case RLE:
            nNest++;
            if((LLM_GreaterOdd(level) <= STACK_MAX_LEVEL) && (cNode != pEnd))
            {
				cNode->data.bLevel = LLM_GreaterOdd(level);
				cNode->data.bType = BN;
#ifdef ENABLE_STRONG_UNICODE_CHECK
				cNode = resolveExplicit(cNode->next, pEnd, cNode->data.bLevel, (uint8)(cls == RLE ? N : R), nNest INCLUDE_ARG_GRACEFULLY(llmEnv));
#endif 
                nNest--;
				goto LABEL_CONTINUE;
            }

			cls = cNode->data.bType = BN;
            break;

        case PDF:
			cls = cNode->data.bType = BN;

            if (nNest)
            {
                if (nLastValid < nNest)
                {
                    nNest--;
                }
                else
                {
					
					lastNode = cNode->next;
					break;
                }
            }
        }

        
        if (dir != N)
        {
            cls = dir;
        }

		cNode->data.bLevel = level;

		if (cNode->data.bType != BN)
		{
			cNode->data.bType = cls;
		}

LABEL_CONTINUE:
		cNode = cNode->next;

    }while(cNode != lastNode);

	return cNode->prev;
	
}







enum
{
	xa,		
	xr,		
	xl,		

	ao,		
	ro,		
	lo,		

	rt,		
	lt,		

	cn,		
	ra,		
	re,		
	la,		
	le,		

	ac,		
	rc,		
	rs,		
	lc,		
	ls,		

	ret,	
	let 	
} ;


static const int stateWeak[][10] =
{
    
	  { ao, xl, xr, cn, cn, xa, xa, ao, ao, ao }, 
	  { ro, xl, xr, ra, re, xa, xr, ro, ro, rt }, 
	  { lo, xl, xr, la, le, xa, xl, lo, lo, lt }, 

	  { ao, xl, xr, cn, cn, xa, ao, ao, ao, ao }, 
	  { ro, xl, xr, ra, re, xa, ro, ro, ro, rt }, 
	  { lo, xl, xr, la, le, xa, lo, lo, lo, lt }, 

	  { ro, xl, xr, ra, re, xa, rt, ro, ro, rt }, 
	  { lo, xl, xr, la, le, xa, lt, lo, lo, lt }, 

	  { ao, xl, xr, cn, cn, xa, cn, ac, ao, ao }, 
	  { ro, xl, xr, ra, re, xa, ra, rc, ro, rt }, 
	  { ro, xl, xr, ra, re, xa, re, rs, rs,ret }, 
	  { lo, xl, xr, la, le, xa, la, lc, lo, lt }, 
	  { lo, xl, xr, la, le, xa, le, ls, ls,let }, 

	  { ao, xl, xr, cn, cn, xa, ao, ao, ao, ao }, 
	  { ro, xl, xr, ra, re, xa, ro, ro, ro, rt }, 
	  { ro, xl, xr, ra, re, xa, ro, ro, ro, rt }, 
	  { lo, xl, xr, la, le, xa, lo, lo, lo, lt }, 
	  { lo, xl, xr, la, le, xa, lo, lo, lo, lt }, 

	 { ro, xl, xr, ra, re, xa,ret, ro, ro,ret }, 
	 { lo, xl, xr, la, le, xa,let, lo, lo,let }, 

};


enum
{
	
    IX = 0x100,					
    XX = 0xF,					

	
    xxx = (XX << 4) + XX,		
    xIx = IX + xxx,				
    xxN = (XX << 4) + ON,		
    xxE = (XX << 4) + EN,		
    xxA = (XX << 4) + AN,		
    xxR = (XX << 4) + R,		
    xxL = (XX << 4) + L,		
    Nxx = (ON << 4) + 0xF,		
    Axx = (AN << 4) + 0xF,		
    ExE = (EN << 4) + EN,		
    NIx = (ON << 4) + 0xF + IX, 
    NxN = (ON << 4) + ON,		
    NxR = (ON << 4) + R,		
    NxE = (ON << 4) + EN,		

    AxA = (AN << 4) + AN,		
    NxL = (ON << 4) + L,		
    LxL = (L << 4) + L			
}  ;


static const int actionWeak[][10] =
{
    
	 { xxx, xxx, xxx, xxx, xxA, xxR, xxR, xxN, xxN, xxN }, 
	 { xxx, xxx, xxx, xxx, xxE, xxR, xxR, xxN, xxN, xIx }, 
	 { xxx, xxx, xxx, xxx, xxL, xxR, xxL, xxN, xxN, xIx }, 

	 { xxx, xxx, xxx, xxx, xxA, xxR, xxN, xxN, xxN, xxN }, 
	 { xxx, xxx, xxx, xxx, xxE, xxR, xxN, xxN, xxN, xIx }, 
	 { xxx, xxx, xxx, xxx, xxL, xxR, xxN, xxN, xxN, xIx }, 

	 { Nxx, Nxx, Nxx, Nxx, ExE, NxR, xIx, NxN, NxN, xIx }, 
	 { Nxx, Nxx, Nxx, Nxx, LxL, NxR, xIx, NxN, NxN, xIx }, 

	 { xxx, xxx, xxx, xxx, xxA, xxR, xxA, xIx, xxN, xxN }, 
	 { xxx, xxx, xxx, xxx, xxE, xxR, xxA, xIx, xxN, xIx }, 
	 { xxx, xxx, xxx, xxx, xxE, xxR, xxE, xIx, xIx, xxE }, 
	 { xxx, xxx, xxx, xxx, xxL, xxR, xxA, xIx, xxN, xIx }, 
	 { xxx, xxx, xxx, xxx, xxL, xxR, xxL, xIx, xIx, xxL }, 

	 { Nxx, Nxx, Nxx, Axx, AxA, NxR, NxN, NxN, NxN, NxN }, 
	 { Nxx, Nxx, Nxx, Axx, NxE, NxR, NxN, NxN, NxN, NIx }, 
	 { Nxx, Nxx, Nxx, Nxx, ExE, NxR, NxN, NxN, NxN, NIx }, 
	 { Nxx, Nxx, Nxx, Axx, NxL, NxR, NxN, NxN, NxN, NIx }, 
	 { Nxx, Nxx, Nxx, Nxx, LxL, NxR, NxN, NxN, NxN, NIx }, 

	{ xxx, xxx, xxx, xxx, xxE, xxR, xxE, xxN, xxN, xxE }, 
	{ xxx, xxx, xxx, xxx, xxL, xxR, xxL, xxN, xxN, xxL }, 
};

#define LLM_GetDeferredType( __action) (uint8)((__action >> 4) & 0xF)

#define LLM_GetResolvedType(__action) (uint8)(__action & 0xF)



static void
resolveWeak(GidListNode *pStart, GidListNode *pEnd, uint8 baselevel INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
    int state = LLM_Odd(baselevel) ? xr : xl;
    int cls;

	uint8 level = baselevel;

    int cchRun = 0;
	int ich = 0;
	int action;
	uint8 clsRun;
	uint8 clsNew;
	GidListNode * cNode = pStart;

	do
    {
		
		
		if (cNode->data.bType == BN)
		{
			
		    
			cNode->data.bLevel = level;

			
			
			if (cNode == pEnd && level != baselevel)
			{
				
				cNode->data.bType = LLM_EmbeddingDirection(level);
			}
			
			else if ((cNode != pEnd) && (level != cNode->next->data.bLevel) && 
				     (cNode->next->data.bType != BN))
			{
				
				uint8 newlevel = cNode->next->data.bLevel;
				
				if (level > newlevel) 
				{
					newlevel = level;
				}
				
				cNode->data.bLevel = newlevel;

				
				cNode->data.bType = LLM_EmbeddingDirection(newlevel);
				level = cNode->next->data.bLevel;
			}
			else
			{
				
				if (cchRun)
				{
					cchRun++;
				}

				goto LABEL_CONTINUE;
			}
		}

		LLM_CLIENT_ASSERT((cNode->data.bType <= BN), LLM_ERR_INTERNAL_BIDIR, llmEnv);
		cls = cNode->data.bType;

        action = actionWeak[state][cls];

        
        clsRun = LLM_GetDeferredType(action);

        if (clsRun != XX)
        {
            setDeferredRun(cNode, cchRun, ich, clsRun);
            cchRun = 0;
        }

        
        clsNew = LLM_GetResolvedType(action);

        if (clsNew != XX)
		{
			cNode->data.bType = clsNew;
		}

		
        if (IX & action)
		{
            cchRun++;
		}

        state = stateWeak[state][cls];

		ich ++;

LABEL_CONTINUE:
		cNode = cNode->next;
    
	} while(cNode != pEnd->next);

    
	cls = LLM_EmbeddingDirection(level);

    
    clsRun = LLM_GetDeferredType(actionWeak[state][cls]);

    if (clsRun != XX)
	{
		setDeferredRun(cNode, cchRun, ich, clsRun);
	}
}





static const int actionNeutrals[][5] =
{

                      
	{ In,  0,  0,  0,  0 }, 
	{ In,  0,  0,  0,  L }, 
#ifdef ENABLE_STRONG_UNICODE_CHECK
	{ In, En, Rn, Rn, Rn }, 
	{ In, Ln, En, En, LnL},
#else
	{ In, Ln, Rn, Rn, Rn }, 
	{ In, Ln, Ln, En, LnL},
#endif 
	{ In,  0,  0,  0,  L }, 
	{ In, En, Rn, Rn, En }, 
} ;

static const int stateNeutrals[][5] =
{

                        
	{ 2, 1,  0,  0,  0 },   
	{ 3, 1,  0,  4,  1 },   

    { 2, 1,  0,  0,  0 },   
	{ 3, 1,  0,  4,  1 },   

	{ 5, 1,  0,  4,  1 },   
	{ 5, 1,  0,  4,  1 },   
} ;




static void
resolveNeutrals(GidListNode * pStart, GidListNode * pEnd, int baselevel INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
    
    int state = LLM_Odd(baselevel) ? 0  : 1 ;
    int cls;

    int cchRun = 0;
    int level = baselevel;
	int ich = 0;
	int action;
	uint8 clsRun;
	uint8 clsNew;
	GidListNode * cNode = pStart;

	do
    {
		
		if (cNode->data.bType == BN)
		{
			
			if (cchRun)
			{
				cchRun++;
			}

			
			goto LABEL_CONTINUE;
		}

		LLM_CLIENT_ASSERT((cNode->data.bType < 5), LLM_ERR_INTERNAL_BIDIR, llmEnv); 
		cls = cNode->data.bType;

        action = actionNeutrals[state][cls];

        
        
		clsRun = (uint8)((((action >> 4) & 0xF) == (En >> 4)) ? LLM_EmbeddingDirection(level) : ((action >> 4) & 0xF));

        if (clsRun != N)
        {
			setDeferredRun(cNode, cchRun, ich, clsRun);
            cchRun = 0;
        }

        
        
		clsNew = (uint8)(((action & 0xF) == In) ? 0 : (action & 0xF));

        if (clsNew != N)
		{
			cNode->data.bType = clsNew;
		}

        if (In & action)
		{
            cchRun++;
		}

        state = stateNeutrals[state][cls];
		level = cNode->data.bLevel;

		ich ++;

LABEL_CONTINUE:
		cNode = cNode->next;

    } while(cNode != pEnd->next);

    
    cls = LLM_EmbeddingDirection(level);    

    
    
	action = (actionNeutrals[state][cls] >> 4) & 0xF;
	clsRun = (uint8)((action == (En >> 4)) ? LLM_EmbeddingDirection(level): action);

    if (clsRun != N)
	{
        setDeferredRun(cNode, cchRun, ich, clsRun);
	}

} 






static const int addLevel[][4] =
{
    
                               
	  { 0,  1,  2,  2 },
	  { 1,  0,  1,  1 },

};




static void
resolveImplicit(GidListNode * pStart, GidListNode * pEnd INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	GidListNode * cNode = pStart;

	do
    {

		
		if (cNode->data.bType != BN)
		{

		    LLM_CLIENT_ASSERT((cNode->data.bType > 0), LLM_ERR_INTERNAL_BIDIR, llmEnv); 
	        LLM_CLIENT_ASSERT((cNode->data.bType < 5), LLM_ERR_INTERNAL_BIDIR, llmEnv); 
			cNode->data.bLevel = (uint8)(cNode->data.bLevel + addLevel[LLM_Odd(cNode->data.bLevel)][cNode->data.bType - 1]);
		}

		cNode = cNode->next;
    } while(cNode != pEnd->next);
}




static void
resolveWhitespace(GidListNode * pStart, GidListNode * pEnd, uint8 baselevel)
{
    int clevel = 0;
    uint8 oldlevel = baselevel;
	int ich = 0;
	GidListNode * cNode = pStart;

	do
    {
        switch(cNode->data.bType )
        {
        default:
            clevel = 0; 
            break;
        case WS:
			clevel++;
			break;

		case RLE:
		case LRE:
		case LRO:
		case RLO:
		case PDF:
		case BN:
			cNode->data.bLevel = oldlevel;
            clevel++;
            break;

        case S:
        case B:
            
            setDeferredRun(cNode, clevel, ich, baselevel);
            clevel = 0;
			cNode->data.bLevel = baselevel;
            break;
        }

		oldlevel = cNode->data.bLevel;
		
		ich ++;

		cNode = cNode->next;
    } while(cNode != pEnd->next);

    
    setDeferredRun(cNode, clevel, ich, baselevel);
}





static RunListNode *
reorderLevel(RunListNode *  runNode, 
			 RunListNode ** runStart, RunListNode ** runEnd , 
			 RunListNode ** runHead , RunListNode ** runTail,
			 uint8 level, uint8 fReverse
			 INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	RunListNode * rNode = runNode;
	RunListNode * rEnd = (*runEnd)->data.dNext;

	RunData * runDataPtr;

    
    fReverse = (uint8)(fReverse || LLM_Odd(level));

	do
    {
		runDataPtr = &(RUN_DATA(rNode));

		if(runDataPtr->bLevel < level)
        {
            break;
        }
		else if (runDataPtr->bLevel > level)
        {
			rNode = reorderLevel(rNode, runStart, runEnd, runHead, runTail, (uint8)(level + 1), fReverse INCLUDE_ARG_GRACEFULLY(llmEnv));
        }
		else
		{
			rNode = rNode->data.dNext;
		}

    }while(rNode != rEnd);

	
	if (fReverse)
    {
		if(rNode != NULL)
		{
			rNode = rNode->data.dPrev;
		}
		else
		{
			rNode = *runEnd;
		}

        runReverse(runNode, rNode, runStart, runEnd, runHead, runTail INCLUDE_ARG_GRACEFULLY(llmEnv));
		rNode = runNode->data.dNext;
    }

    return rNode;
	
}

#ifdef ENABLE_BIDI_MIRRORING


static const uint8 __mirrorData_1[256] = 
{

	0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
	0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,
	0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0X29,0X28,0x2a,0x2b,0x2c,0x2d,0x2e,0x2f,
	0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0x3b,0X3E,0x3d,0X3C,0x3f,
	0x40,0x41,0x42,0x43,0x44,0x45,0x46,0x47,0x48,0x49,0x4a,0x4b,0x4c,0x4d,0x4e,0x4f,
	0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57,0x58,0x59,0x5a,0X5D,0x5c,0X5B,0x5e,0x5f,
	0x60,0x61,0x62,0x63,0x64,0x65,0x66,0x67,0x68,0x69,0x6a,0x6b,0x6c,0x6d,0x6e,0x6f,
	0x70,0x71,0x72,0x73,0x74,0x75,0x76,0x77,0x78,0x79,0x7a,0X7D,0x7c,0X7B,0x7e,0x7f,
	0x80,0x81,0x82,0x83,0x84,0x85,0x86,0x87,0x88,0x89,0x8a,0x8b,0x8c,0x8d,0x8e,0x8f,
	0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x98,0x99,0x9a,0x9b,0x9c,0x9d,0x9e,0x9f,
	0xa0,0xa1,0xa2,0xa3,0xa4,0xa5,0xa6,0xa7,0xa8,0xa9,0xaa,0XBB,0xac,0xad,0xae,0xaf,
	0xb0,0xb1,0xb2,0xb3,0xb4,0xb5,0xb6,0xb7,0xb8,0xb9,0xba,0XAB,0xbc,0xbd,0xbe,0xbf,
	0xc0,0xc1,0xc2,0xc3,0xc4,0xc5,0xc6,0xc7,0xc8,0xc9,0xca,0xcb,0xcc,0xcd,0xce,0xcf,
	0xd0,0xd1,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xdb,0xdc,0xdd,0xde,0xdf,
	0xe0,0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xe9,0xea,0xeb,0xec,0xed,0xee,0xef,
	0xf0,0xf1,0xf2,0xf3,0xf4,0xf5,0xf6,0xf7,0xf8,0xf9,0xfa,0xfb,0xfc,0xfd,0xfe,0xff
};


#ifdef ENABLE_EXTENDED_MIRROR_SUPPORT

static LLMUnicode getMirrorUnicodeFromHash(LLMUnicode unicode INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	const BidiMirrorHashNode * hashNode = bidiMirrorHashArray[((unicode >> 8) & 0xFF) - 1];
	
	LLM_CLIENT_ASSERT((unicode > 0xFF), LLM_ERR_INTERNAL_BIDIR, llmEnv);
	
	if(hashNode != NULL)
	{
		const BidiMirrorNode * array = hashNode->node;
		uint16 max =  (uint16)hashNode->length;
		uint16 min = 0;
		uint16 mid;
		uint16 value;
		
		while(max > min)
		{
			mid = (uint16)((max + min) >> 1);
			
			value = array[mid].unicode;
			
			if(value == unicode)
			{
				return array[mid].mirrorUnicode;
			}
			else if(unicode < value)
			{
				max = mid;
			}
			else
			{
				min = (uint16)(mid + 1);
			}
		}
	}
	
	return unicode;
	
}
#endif 

#if 0

static void 
applyMirroringRange(GidListNode * pStart, GidListNode *pEnd)
{
	uint16 unicode;
	
	CLIENT_ASSERT(pStart != NULL);
	CLIENT_ASSERT(pEnd != NULL);
	
	pEnd = pEnd->next;
	
	do
	{
		if (LLM_Odd(pStart->data.bLevel))
		{	
			unicode = pStart->data.uLink->data.unicode;
			
			if(unicode < 0xFF)
			{
				pStart->data.uLink->data.unicode = __mirrorData_1[unicode];
			}
#ifdef ENABLE_EXTENDED_MIRROR_SUPPORT
			else
			{
				pStart->data.uLink->data.unicode = getMirrorUnicodeFromHash(unicode);
			}
#endif 
		}
		
		pStart = pStart->next;
		
	}while(pStart != pEnd);
	
}
#endif 



LLMUnicode 
LLM_getMirrorUnicode(UniListNode * uNode, GidListNode * glyphNode INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	LLMUnicode unicode;
	GidListNode * gNode = glyphNode;
	
	LLM_CLIENT_ASSERT((uNode != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);

#ifdef ENABLE_NATIVE_OTF
	if(gNode)
	{
		unicode = gNode->data.gid;
	}
	else
#endif 
	{
		gNode = uNode->data.gLink;
		LLM_CLIENT_ASSERT((gNode != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);
		unicode = uNode->data.unicode;
	}

	
	if((LLM_Odd(gNode->data.bLevel)) || ( (gNode->data.bType == (uint8)R) || (gNode->data.bType == (uint8)AL) ) )
	{
		if(unicode < 0xFF)
		{
			return __mirrorData_1[unicode];
		}
#ifdef ENABLE_EXTENDED_MIRROR_SUPPORT
		else
		{
			return getMirrorUnicodeFromHash(unicode INCLUDE_ARG_GRACEFULLY(llmEnv));
		}
#endif 
	}
	
	return unicode;
	
}

#endif 


void
formatBidirLine(RunListNode ** runStart, RunListNode ** runEnd, 
				RunListNode ** runHead, RunListNode ** runTail, uint8 paraLevel
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
				,LLMBidiControl bidiControl
#endif 				
				INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv)
)
{
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	if(LLMNoBidi != bidiControl)
#endif 
	{
		register RunListNode * rNode = *runStart;
		register RunListNode * rEnd = (*runEnd)->data.dNext;
		
		rNode = *runStart;
		
		do
		{
			rNode = reorderLevel(rNode, runStart, runEnd, runHead, runTail, paraLevel, 0 INCLUDE_ARG_GRACEFULLY(llmEnv));
		}while(rNode != rEnd);
	}
}



uint8
formatBidirPara(GidListNode * pStart, GidListNode *pEnd
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
				,LLMBidiControl bidiControl
#endif 
				INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv)
)
{
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	if(bidiControl != LLMNoBidi)
#endif 
	{
		uint8 bLevel;
		register GidListNode * cNode = pStart;
		register GidListNode * cEnd = pEnd->next;
		
		LLM_CLIENT_ASSERT(((pStart != NULL) && (pEnd != NULL)), LLM_ERR_INTERNAL_BIDIR, llmEnv);
		
		do
		{
#ifdef ENABLE_REAL_UDB_DATA
			cNode->data.bType = ClassFromChN(cNode->data.unidata);
#else
			
			cNode->data.bType = ClassFromChN(cNode->data.unidata INCLUDE_ARG_GRACEFULLY(llmEnv));
#endif 
			cNode = cNode->next;
		} while(cNode != cEnd);
		
		
#ifndef ENABLE_FORCE_LTR_DIRECTION
		bLevel = baseLevel(pStart, pEnd 
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
							, bidiControl
#endif 						
							INCLUDE_ARG_GRACEFULLY(llmEnv)
							);
#else
		bLevel = baseLevel(pStart, pEnd);
#endif 
		
		
		resolveExplicit(pStart, pEnd, bLevel, N, 0 INCLUDE_ARG_GRACEFULLY(llmEnv));
		
		
		resolveWeak(pStart, pEnd, bLevel INCLUDE_ARG_GRACEFULLY(llmEnv));
		
		
		resolveNeutrals(pStart, pEnd, bLevel INCLUDE_ARG_GRACEFULLY(llmEnv));
		
		
		resolveImplicit(pStart, pEnd INCLUDE_ARG_GRACEFULLY(llmEnv));
		
		
		cNode = pStart;
		
		do
		{
#ifdef ENABLE_REAL_UDB_DATA
			cNode->data.bType = ClassFromChWS(cNode->data.unidata);
#else
			
			cNode->data.bType = ClassFromChWS(cNode->data.unidata INCLUDE_ARG_GRACEFULLY(llmEnv));
#endif 
			cNode = cNode->next;
		} while(cNode != cEnd);
		
		
		resolveWhitespace(pStart, pEnd, bLevel);
		
		
		return bLevel;
	}
#ifdef ENABLE_DYNAMIC_BIDI_CONTROL
	else
	{
		return 0;
	}
#endif 
}




void
getUniDataValues (UniListNode * pStart, UniListNode * pEnd INCLUDE_ARG_GRACEFULLY(LLMEnv * llmEnv))
{
	register UniListNode * cNode = pStart;
	register UniListNode * cEnd = pEnd->next;

	LLM_CLIENT_ASSERT((cNode != NULL), LLM_ERR_INTERNAL_BIDIR, llmEnv);

	while(cNode != cEnd)
	{
		
#ifdef ENABLE_REAL_UDB_DATA
		cNode->data.gLink->data.unidata = LLM_GET_UNIDATA(cNode->data.unicode);

#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
		if(cNode->data.gLink->data.unidata == 14)
		{
			LLM_CLIENT_ASSERT(((cNode->data.unicode >= 0x202a) && (cNode->data.unicode <= 0x202e)), LLM_ERR_INTERNAL_BIDIR, llmEnv);
			
			cNode->data.gLink->data.unidata = uniDataException[cNode->data.unicode - 0x202a];
		}
#endif 		
#else
		cNode->data.gLink->data.unidata = (uint8)(uniData[cNode->data.unicode]);
#endif 

		cNode = cNode->next;
	}

}

#endif 


#if !defined(ENABLE_UDB_SUPPORT) || defined(ENABLE_BIDIR)
uint8
getUniDataValue (LLMUnicode unicode)
{
	uint8 value;
	
#ifdef ENABLE_REAL_UDB_DATA
#ifdef ENABLE_UDB_SUPPORT
	value = LLM_GET_UNIDATA(unicode);
#ifdef ENABLE_FORMATTING_UNICODE_SUPPORT
	if(value == 14)
	{
		CLIENT_ASSERT((unicode >= 0x202a) && (unicode <= 0x202e));
		
		value = uniDataException[unicode - 0x202a];
	}
#endif 	
#else
	if(unicode < 256)
	{
		value = LLM_GET_UNIDATA_REAL(unicode);
	}
	else
	{
		value = 1 ;
	}
#endif 
#else
	value = (uint8)(uniData[unicode]);
#endif 
	
	return value;

}
#endif


const uint8* LLM_getUniData()
{
	return &uniData[0];
}



