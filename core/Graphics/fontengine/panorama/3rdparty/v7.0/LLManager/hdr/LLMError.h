/*
 * LLMError.h
 * $Header: /home/archive/Panorama/layout/LLManager/hdr/LLMError.h,v 1.5 2012/03/01 11:24:47 himanshu Exp $
 * Font Fusion Copyright (c) 1989-2011 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * Author: Manish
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

#ifndef __LLM_ERROR_HEADER__
#define __LLM_ERROR_HEADER__


#define LLM_FF_ERRCODE_ASSERT								LLM_Assert((this->errCode == 0), this->errCode, &this->llmEnv)
#define LLM_ENV_SETJMP										CLIENT_SETJMP(this->llmEnv.jmpBuf)

#define validAssert_Rel( condition )    \
	if(!(condition))                    \
	{                                   \
	    return 0;                       \
	}

#define LLM_Assert( cond, errcode, t )			\
if ( FALSE == (cond) )							\
{												\
	((LLMEnv *)t)->state = T2K_STATE_DEAD;		\
	llm_Error( t, errcode );					\
}

#define LLM_Gen_Assert( cond, errcode, t )		\
if ( FALSE == (cond) )							\
{												\
	llm_Error( t, errcode );					\
}


#ifdef ENABLE_GRACEFUL_HANDLING


#define LLM_ERR_INVALID_INPUT_FONT_ID                     30001		
#define LLM_ERR_INVALID_INPUT_SCRIPT                      30002		
#define LLM_ERR_INVALID_INPUT_FONT_ID_OR_SCRIPT           30003		
#define LLM_ERR_INVALID_INPUT_SUBFONT_ID                  30004		

#define LLM_ERR_INVALID_INPUT_ALGOSTYLE                   30006		
#define LLM_ERR_INVALID_INPUT_OTF_TABLE_TYPE              30007		
#define LLM_ERR_INVALID_INPUT_OTF_FTR_MARK_FLAG           30008		
#define LLM_ERR_INVALID_INPUT_LOGICAL_WIDTH               30009		
#define LLM_ERR_INVALID_INPUT_STRING                      30010		
#define LLM_ERR_INVALID_INPUT_UNICALLBACK_METHOD_UNSET    30011		
#define LLM_ERR_INVALID_INPUT_LCD_ORIENTATION             30012		
#define LLM_ERR_INVALID_INPUT_LINE_EXTENDER_ARG           30013		
#define LLM_ERR_INVALID_INPUT_ORIGIN                      30014		
#define LLM_ERR_INVALID_INPUT_METRICS_MEM_NULL            30015		

#define LLM_ERR_INVALID_INPUT_NULL_MEM                    30017		
#define LLM_ERR_INVALID_INPUT_COLOR_LAYOUT                30018		
#define LLM_ERR_INVALID_INPUT_NO_STRING                   30019		
#define LLM_ERR_INVALID_INPUT_IMAGE_INDEX                 30020		
#define LLM_ERR_INVALID_INPUT_FONT_STYLE_FAMILY           30021		
#define LLM_ERR_INVALID_INPUT_LAST_STATE_ENUM             30022		
#define LLM_ERR_FAULTY_FONT                               30023		

#define LLM_ERR_INTERNAL_GETTING_UNIDATA_ERROR            30024
#define LLM_ERR_INTERNAL_LAYOUTING_ERROR                  30025		
#define LLM_ERR_INTERNAL_RENDERING_ERROR                  30026		
#define LLM_ERR_INTERNAL_GET_STRING                       30027		
#define LLM_ERR_INTERNAL_GET_NUM_UNICODES                 30028		
#define LLM_ERR_INTERNAL_FREE_FONT                        30029		
#define LLM_ERR_INTERNAL_LOAD_FILE_DATA                   30030		
#define LLM_ERR_INTERNAL_EMPTY_STATE                      30031		
#define LLM_ERR_INTERNAL_REFORMAT                         30032		
#define LLM_ERR_INTERNAL_CREATE_LINES                     30033		
#define LLM_ERR_INTERNAL_ALIGN_LINES                      30034		
#define LLM_ERR_INTERNAL_DELETE_REPOS_DATA                30035		
#define LLM_ERR_INTERNAL_SET_FONT                         30036		
#define LLM_ERR_INTERNAL_GET_NEXT_RUN                     30037		
#define LLM_ERR_INTERNAL_ANCHOR_RUN                       30038		
#define LLM_ERR_INTERNAL_GET_TAB_AW                       30039		
#define LLM_ERR_INTERNAL_TERMINATION                      30040		
#define LLM_ERR_INTERNAL_REINDEX_UNODES                   30041		
#define LLM_ERR_INTERNAL_REMOVE_EXTENDER                  30042		
#define LLM_ERR_INTERNAL_RELOCATE_LNODES                  30043		
#define LLM_ERR_INTERNAL_ADD_NODES                        30044		
#define LLM_ERR_INTERNAL_MERGE_REC                        30045		
#define LLM_ERR_INTERNAL_SET_REC_PROPS                    30046		
#define LLM_ERR_INTERNAL_BREAK_REC                        30047		
#define LLM_ERR_INTERNAL_ADD_STRING                       30048		
#define LLM_ERR_INTERNAL_BREAK_RUN                        30049		
#define LLM_ERR_INTERNAL_DELETE_STRING                    30050		
#define LLM_ERR_INTERNAL_UNWRAP_SPACE                     30051		
#define LLM_ERR_INTERNAL_DELETE_NODES                     30052		
#define LLM_ERR_INTERNAL_GET_LANGSYS_REC                  30053		
#define LLM_ERR_INTERNAL_GET_FTR_REC                      30054		
#define LLM_ERR_INTERNAL_OTF_GSUB                         30055		
#define LLM_ERR_INTERNAL_OTF_GPOS                         30056		
#define LLM_ERR_INTERNAL_VAL_GSUB                         30057		
#define LLM_ERR_INTERNAL_VAL_GPOS                         30058		
#define LLM_ERR_INTERNAL_OTF                              30059		
#define LLM_ERR_INTERNAL_SHAPING                          30060		
#define LLM_ERR_INTERNAL_PLACER                           30061		
#define LLM_ERR_INTERNAL_OTF_FTR                          30062		
#define LLM_ERR_INTERNAL_RUN_DATA_CACHE                   30063		
#define LLM_ERR_INTERNAL_LIST                             30064		
#define LLM_ERR_INTERNAL_BIDIR                            30065		
#define LLM_ERR_INTERNAL_WIDGET                           30066		
#define LLM_ERR_INTERNAL_GET_LANGSYS                      30067		
#define LLM_ERR_INTERNAL_OTF_SCRIPT                       30068		
#define LLM_ERR_INTERNAL_RUNITER                          30069		
#define LLM_ERR_INTERNAL_MEMMAN                           30070		
#define LLM_ERR_INTERNAL_FINAL_RENDER                     30071		

#define LLM_ERR_NO_FONT_LEFT                              30072		


#ifdef ENABLE_ALTERNATE_FONT_STREAM
#define INIT_FONT_ALT_FONT_BUFF(fontID)						this->llmFontArray[fontID].altFontBuffer = NULL;
#define INIT_FONT_ALT_IN(fontID)							this->llmFontArray[fontID].altIn = NULL;
#else
#define INIT_FONT_ALT_FONT_BUFF(fontID)
#define INIT_FONT_ALT_IN(fontID)
#endif 

#if defined(ENABLE_FONT_FILE_SUPPORT) || defined(ENABLE_T1)
#define INIT_FONT_FONT_BUFF(fontID)							this->llmFontArray[fontID].fontBuffer = NULL;
#else
#define INIT_FONT_FONT_BUFF(fontID)
#endif 

#ifdef ENABLE_OTF
#define INIT_FONT_OTF(fontID)								this->llmFontArray[fontID].otf = NULL;
#else
#define INIT_FONT_OTF(fontID)
#endif 

#ifdef ENABLE_LLM_EXTENSION
#define INIT_FONT_SIMILAR_FONT_IDS(fontID)					int index = 0x00;                                           \
                                                            for(index = 0x00; index < LLM_MAX_FONT_FOR_FAMILY; index++) \
                                                            {                                                           \
                                                                this->llmFontArray[fontID].similarFontIds[index] = -1;  \
                                                            }
#define INIT_FONT_FONT_FAMILY_NAME(fontID)					this->llmFontArray[fontID].fontFamilyName = NULL;
#else
#define INIT_FONT_SIMILAR_FONT_IDS(fontID)
#define INIT_FONT_FONT_FAMILY_NAME(fontID)
#endif 

#ifdef ENABLE_OTF_PREPROCESSING
#define INIT_FONT_COV_RANGE(fontID)							this->llmFontArray[fontID].covRange = NULL;
#define INIT_FONT_COV_RANGE_FLAG(fontID)					this->llmFontArray[fontID].covRangeSetFlag = 0x00;
#else
#define INIT_FONT_COV_RANGE(fontID)
#define INIT_FONT_COV_RANGE_FLAG(fontID)
#endif 

#ifdef ENABLE_DIRECT_METRICS
#define INIT_FONT_GLYPH_METRICS(fontID)						this->llmFontArray[fontID].fontGlyphMetrics = NULL;
#define INIT_FONT_GLYPH_METRICS_LENGTH(fontID)				this->llmFontArray[fontID].fontGlyphMetricsLength = 0;
#else
#define INIT_FONT_GLYPH_METRICS(fontID)
#define INIT_FONT_GLYPH_METRICS_LENGTH(fontID)
#endif 

#ifdef ENABLE_SMARTSCALE
#define INIT_FONT_SMARTSCALE(fontID)						this->llmFontArray[fontID].isSmartScaleValid = 0x00;
#else
#define INIT_FONT_SMARTSCALE(fontID)
#endif 




#define IS_CRITICAL_FF_ERROR								(this->errCode < T2K_CRITICAL_ERROR_MAX_VAL)

#define FREE_FONTID(fontID)									this->llmFontArray[fontID].font = NULL;									\
																																	\
															this->llmFontArray[fontID].fontType = 0x0000;							\
															this->llmFontArray[fontID].in = NULL;									\
															this->llmFontArray[fontID].isOTF = 0x00;								\
															this->llmFontArray[fontID].mem = NULL;									\
																																	\
															this->llmFontArray[fontID].scaler = NULL;								\
															this->llmFontArray[fontID].sizeRatio = 0x0000;							\
																																	\
															INIT_FONT_ALT_FONT_BUFF(fontID)											\
															INIT_FONT_ALT_IN(fontID)												\
															INIT_FONT_FONT_BUFF(fontID)												\
															INIT_FONT_OTF(fontID)													\
															INIT_FONT_SIMILAR_FONT_IDS(fontID)										\
															INIT_FONT_FONT_FAMILY_NAME(fontID)										\
															INIT_FONT_COV_RANGE(fontID)												\
															INIT_FONT_COV_RANGE_FLAG(fontID)										\
															INIT_FONT_GLYPH_METRICS(fontID)											\
															INIT_FONT_GLYPH_METRICS_LENGTH(fontID)									\
															INIT_FONT_SMARTSCALE(fontID)


#define REMOVE_FAULTY_FONT(fontID)							uint16 xx = 0;															\
															int tempErrCode = this->errCode;										\
															if(IS_CRITICAL_FF_ERROR)												\
															{																		\
																tempErrCode = LLM_ERR_FAULTY_FONT;									\
															}																		\
															else																	\
															{																		\
																this->removeFont(fontID);											\
															}														\
															FREE_FONTID(fontID)														\
															this->removedFontID = fontID;

#define SELECT_ANOTHER_FONT									for(; xx < maxFontNum; xx++)											\
															{																		\
																if(this->llmFontArray[xx].font != NULL)								\
																{																	\
																	this->selectFont(xx);											\
																	break;															\
																}														\
															}															\
															this->errCode = tempErrCode;											\
															if(maxFontNum == xx)													\
															{																		\
																this->errCode = LLM_ERR_NO_FONT_LEFT;								\
															}

#define SELECT_ANOTHER_FONT_OR_CREATE_EMPTYSTATE			SELECT_ANOTHER_FONT														\
															else																	\
															{																		\
																this->createEmptyState();											\
															}

#define LLM_IncNumAPIsInJumpBuf()							this->llmEnv.numAPIs = (uint8)(this->llmEnv.numAPIs + 1);

#define LLM_DecNumAPIsInJumpBuf()							this->llmEnv.numAPIs = (uint8)(this->llmEnv.numAPIs - 1);


#define LLM_CheckAndSetjmp()								if((this->llmEnv.numAPIs) || ((this->errCode = LLM_ENV_SETJMP) == 0))	\
															{

#define LLM_ParentAPISetjmp()								if((this->errCode = LLM_ENV_SETJMP) == 0)	\
															{


#define LLM_AfterLongjmpSimple()							}								\
															else							\
															{								\
																this->resetAllMemMans();	\
															}

#define LLM_AfterLongjmpRetNull()							}								\
															else							\
															{								\
																this->resetAllMemMans();	\
																return NULL;				\
															}

#define LLM_AfterLongjmpRetZero()							}								\
															else							\
															{								\
																this->resetAllMemMans();	\
																return 0;					\
															}

#define LLM_AfterLongjmpRemFont(fontID)						}								\
															else							\
															{								\
																REMOVE_FAULTY_FONT(fontID);	\
																SELECT_ANOTHER_FONT			\
																this->resetAllMemMans();	\
															}

#define LLM_AfterLongjmpEmptyState()						}								\
															else							\
															{								\
																this->resetAllMemMans();	\
																this->createEmptyState();	\
															}

#define LLM_AfterLongjmpDestructor()						}								\
															else							\
															{								\
																this->LLManagerDtor();		\
															}

#define LLM_AfterLongjmpRemFontNEmptyState(fontID)			}													\
															else												\
															{													\
																this->resetAllMemMans();						\
																REMOVE_FAULTY_FONT(fontID);						\
																SELECT_ANOTHER_FONT_OR_CREATE_EMPTYSTATE		\
															}



#ifdef ENABLE_CACHE
#define LLM_IncNumAPIsInJumpBufForCache()					LLM_IncNumAPIsInJumpBuf()
#define LLM_DecNumAPIsInJumpBufForCache()					LLM_DecNumAPIsInJumpBuf()
#define LLM_CheckAndSetjmpForCache()						LLM_CheckAndSetjmp()
#define LLM_ParentAPISetjmpForCache()						LLM_ParentAPISetjmp()
#define LLM_AfterLongjmpSimpleForCache()					LLM_AfterLongjmpSimple()
#define LLM_AssureZeroErrorForCache()						LLM_Gen_Assert((this->errCode == 0), this->errCode, &this->llmEnv)
#else
#define LLM_IncNumAPIsInJumpBufForCache() 
#define LLM_DecNumAPIsInJumpBufForCache() 
#define LLM_CheckAndSetjmpForCache() 
#define LLM_ParentAPISetjmpForCache() 
#define LLM_AfterLongjmpSimpleForCache() 
#define LLM_AssureZeroErrorForCache() 
#endif 


#define LLM_AssureValidInput(__cond, __errCode)				LLM_Gen_Assert( (__cond), __errCode, &this->llmEnv )
#define LLM_AssureInternalState(__cond, __errCode)			LLM_Gen_Assert( (__cond), __errCode, &this->llmEnv )
#define LLM_FillErrCode(__cond, __errCode)					if((__cond) == 0)												\
															{																\
																this->errCode = __errCode;									\
																LLM_DecNumAPIsInJumpBuf()									\
																return;														\
															}
#define LLM_FillErrCodeRetNull(__cond, __errCode)			if((__cond) == 0)												\
															{																\
																this->errCode = __errCode;									\
																LLM_DecNumAPIsInJumpBuf()									\
																return NULL;												\
															}
#define LLM_FillErrCodeRetZero(__cond, __errCode)			if((__cond) == 0)												\
															{																\
																this->errCode = __errCode;									\
																LLM_DecNumAPIsInJumpBuf()									\
																return 0;													\
															}
#define LLM_FillErrCodeRetNeg(__cond, __errCode)			if((__cond) == 0)												\
															{																\
																this->errCode = __errCode;									\
																LLM_DecNumAPIsInJumpBuf()									\
																return -1;													\
															}
#define LLM_ReturnNull(__cond)								if((__cond) == 0)												\
															{																\
																return NULL;												\
															}
#define LLM_Return(__cond)									if((__cond) == 0)												\
															{																\
																return;														\
															}


#define LLM_RemoveAssert(__cond) 


#define RunIterEnvSetjmp()									CLIENT_SETJMP(this->ffManager->llmEnv.jmpBuf)
#define RunIter_AssureInternalState(__cond, __errCode)		LLM_Gen_Assert((__cond), __errCode, &this->ffManager->llmEnv)

#define Runiter_CheckAndSetjmp()							if((this->ffManager->llmEnv.numAPIs) || ((this->ffManager->errCode = RunIterEnvSetjmp()) == 0))	\
															{

#define Runiter_ParentAPISetjmp()							if((this->ffManager->errCode = RunIterEnvSetjmp()) == 0)	\
															{
#define RunIter_AfterLongjmp()								}
#define RunIter_AfterLongjmpRetNull()						}					\
															else				\
															{					\
																return NULL;	\
															}
#define RunIter_AfterLongjmpRetZero()						}					\
															else				\
															{					\
																return 0;		\
															}
#define RunIter_AfterLongjmpRetNeg()						}					\
															else				\
															{					\
																return -1;		\
															}
#define RunIter_ValidateJumpBuf()							this->ffManager->llmEnv.numAPIs = (uint8)(this->ffManager->llmEnv.numAPIs + 1);
#define RunIter_checkAndInvalidateJumpBuf()					this->ffManager->llmEnv.numAPIs = (uint8)(this->ffManager->llmEnv.numAPIs - 1);


#ifdef ENABLE_RUNDATA_CACHE
#define RunIter_ValidateJumpBufForCache()					RunIter_ValidateJumpBuf()
#define RunIter_CheckAndInvalidateJumpBufForCache()			RunIter_checkAndInvalidateJumpBuf()
#define Runiter_CheckAndSetjmpForCache()					Runiter_CheckAndSetjmp()
#define Runiter_ParentAPISetjmpForCache()					Runiter_ParentAPISetjmp()
#define RunIter_AfterLongjmpForCache()						RunIter_AfterLongjmp()
#define RunIter_AfterLongjmpRetNullForCache()				RunIter_AfterLongjmpRetNull()
#else
#define RunIter_ValidateJumpBufForCache() 
#define RunIter_CheckAndInvalidateJumpBufForCache() 
#define Runiter_CheckAndSetjmpForCache() 
#define Runiter_ParentAPISetjmpForCache() 
#define RunIter_AfterLongjmpForCache() 
#define RunIter_AfterLongjmpRetNullForCache() 
#endif 


#define LLM_AssertZeroError()								LLM_Gen_Assert((this->errCode == 0), this->errCode, &this->llmEnv)

#define LLM_SetMemManError(__cond, __errCode)				if((__cond) == 0)							\
															{										\
																*errCode = LLM_ERR_INTERNAL_MEMMAN;	\
																return;								\
															}

#define LLM_Setjmp() ;
#define LLM_SimplyRemoveFont() ;


#ifdef ENABLE_OTF_DEBUG
#define validAssert(__cond, __errCode, __envAddr)			LLM_Gen_Assert((__cond), __errCode, __envAddr)
#else
#define validAssert( condition, __errCode, __envAddr)		UNUSED(__envAddr);							\
															validAssert_Rel(condition);
#endif 

#define ZERO_ERROR_ASSERT(__errCode, __envAddr)				LLM_Gen_Assert( (__errCode == 0), __errCode, __envAddr)
#define LLM_CLIENT_ASSERT(__cond, __errCode, __envAddr)		LLM_Gen_Assert( (__cond), __errCode, __envAddr)

#define INCLUDE_ARG_GRACEFULLY(arg)							, arg
#define INCLUDE_SINGLE_ARG_GRACEFULLY(arg)					arg

#else										

#define LLM_IncNumAPIsInJumpBuf() 
#define LLM_DecNumAPIsInJumpBuf() 
#define LLM_CheckAndSetjmp() 
#define LLM_ParentAPISetjmp() 
#define LLM_AfterLongjmpSimple() 
#define LLM_AfterLongjmpRetNull() 
#define LLM_AfterLongjmpRetZero()
#define LLM_AfterLongjmpRemFont(fontID) 
#define LLM_AfterLongjmpRemFontNEmptyState(fontID) 
#define LLM_AfterLongjmpEmptyState() 
#define LLM_AfterLongjmpDestructor() 

#define LLM_IncNumAPIsInJumpBufForCache() 
#define LLM_DecNumAPIsInJumpBufForCache() 
#define LLM_CheckAndSetjmpForCache() 
#define LLM_ParentAPISetjmpForCache() 
#define LLM_AfterLongjmpSimpleForCache() 
#define LLM_AssureZeroErrorForCache() 

#define LLM_AssureValidInput(__cond, __errCode)				CLIENT_ASSERT((__cond))
#define LLM_AssureInternalState(__cond, __errCode)			CLIENT_ASSERT((__cond))
#define LLM_FillErrCode(__cond, __errCode)					CLIENT_ASSERT((__cond))
#define LLM_FillErrCodeRetNull(__cond, __errCode)			CLIENT_ASSERT((__cond))
#define LLM_FillErrCodeRetZero(__cond, __errCode)			CLIENT_ASSERT((__cond))
#define LLM_FillErrCodeRetNeg(__cond, __errCode)			CLIENT_ASSERT((__cond))
#define LLM_ReturnNull(__cond)								CLIENT_ASSERT((__cond))
#define LLM_Return(__cond)									CLIENT_ASSERT((__cond))
#define LLM_RemoveAssert(__cond)							CLIENT_ASSERT((__cond))

#define RunIter_AssureInternalState(__cond, __errCode)		CLIENT_ASSERT((__cond))
#define Runiter_CheckAndSetjmp() 
#define Runiter_ParentAPISetjmp() 
#define RunIter_AfterLongjmp() 
#define RunIter_AfterLongjmpRetNull() 
#define RunIter_AfterLongjmpRetZero() 
#define RunIter_AfterLongjmpRetNeg() 
#define RunIter_checkAndInvalidateJumpBuf() 
#define RunIter_ValidateJumpBuf() 

#define RunIter_ValidateJumpBufForCache() 
#define RunIter_CheckAndInvalidateJumpBufForCache() 
#define Runiter_CheckAndSetjmpForCache() 
#define Runiter_ParentAPISetjmpForCache()
#define RunIter_AfterLongjmpForCache() 
#define RunIter_AfterLongjmpRetNullForCache() 

#define LLM_AssertZeroError()								CLIENT_ASSERT((this->errCode) == 0);

#define LLM_SetMemManError(__cond, __errCode)				CLIENT_ASSERT((__cond));

#define LLM_Setjmp()										if((errCode = LLM_ENV_SETJMP) == 0)	\
															{
#define LLM_SimplyRemoveFont()								}									\
															else								\
															{									\
																this->removeFont(fontID);		\
															}


#ifdef ENABLE_OTF_DEBUG
#define validAssert(__cond, __errCode, __envAddr) if((__cond) == 0) {		\
														CLIENT_ASSERT(0);		\
													}
#else
#define validAssert( condition, __errCode, __envAddr) validAssert_Rel(condition)
#endif 

#define ZERO_ERROR_ASSERT(__errCode, __envAddr)	CLIENT_ASSERT(__errCode == 0)
#define LLM_CLIENT_ASSERT(__cond, __errCode, __envAddr)	CLIENT_ASSERT((__cond))

#define INCLUDE_ARG_GRACEFULLY(arg) 
#define INCLUDE_SINGLE_ARG_GRACEFULLY(arg) 

#endif 


#define LLM_ERR_INVALID_INPUT_NO_FONT_SELECTED            30016		
#define LLM_ERR_INVALID_INPUT_FONTSTYLE                   30005		

#endif 


