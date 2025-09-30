/*
    Copyright (c) BSKYB Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    BSKYB Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with BSKYB Limited.
    Use of this material without an express licence from BSKYB Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/**
 * @mainpage PPPD - point to point protocol development
 *
 * pppd chat parser
 * This file API definations related to establish the link using chat script.
 *
 * @author Karim sayed
 * @version 1.0.0 Draft A
 * @date 22/07/2008
 *
 * @modification history
 * @author
 * @version
 * @date
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/select.h>

#include <system_common.h>
#include <pppd_common.h>

#include <pppd_log.h>
#include <pppd_memman.h>
#include <pppd_server.h>
#include <pppd_messages.h>

/** @brief Chat error values used internally */
#define CHAT_ERR_NORMAL				0
#define CHAT_ERR_INTERNAL			1
#define CHAT_ERR_RDWR				2
#define CHAT_ERR_TIMEOUT			3

#define CHAT_ERR_ABORT_1			(-1)
#define CHAT_ERR_ABORT_2			(-2)
#define CHAT_ERR_ABORT_3			(-3)
#define CHAT_ERR_ABORT_4			(-4)
#define CHAT_ERR_ABORT_5			(-5)
#define CHAT_ERR_ABORT_6			(-6)
#define CHAT_ERR_ABORT_7			(-7)
#define CHAT_ERR_ABORT_8			(-8)
#define CHAT_ERR_ABORT_9 			(-9)
#define CHAT_ERR_ABORT_10			(-10)
#define CHAT_ERR_ABORT_11			(-11)
#define CHAT_ERR_ABORT_12			(-12)
#define CHAT_ERR_ABORT_13			(-13)
#define CHAT_ERR_ABORT_14			(-14)
#define CHAT_ERR_ABORT_15			(-15)
#define CHAT_ERR_ABORT_16			(-16)

/** @brief Report array index positions */
#define CHAT_REPORT_1				0
#define CHAT_REPORT_2				1
#define CHAT_REPORT_3				2
#define CHAT_REPORT_4				3
#define CHAT_REPORT_5				4
#define CHAT_REPORT_6				4
#define CHAT_REPORT_7				5
#define CHAT_REPORT_8				7
#define CHAT_REPORT_9				8
#define CHAT_REPORT_10				9
#define CHAT_REPORT_11				10
#define CHAT_REPORT_12				11
#define CHAT_REPORT_13				12
#define CHAT_REPORT_14				13
#define CHAT_REPORT_15				14
#define CHAT_REPORT_16				15

/** @brief Key words in chat scripting */
#define ABORT_KEY					"ABORT"
#define REPORT_KEY					"REPORT"
#define TIMEOUT_KEY					"TIMEOUT"

/** @brief Default timeout in chat unless overridden in script */
#define CHAT_DEF_TIMEOUT			45

/** @brief Maximum size of abort and report arrays used in parser */
#define MAX_ABORT_KEYS				16
#define MAX_REPORT_KEYS				16

/** @brief Maximum size of buffer accumulating modem data */
#define MAX_MRESP_BUFSZ				255

/** @brief Time definitions */
#define ONE_SEC						1
#define ZERO_SEC					0
#define HUNDRED_MS					100000000
#define ZERO_MS						0

/** @brief Character keys used in chat scripting */
#define BACKSPACE_KEY				'\b'
#define NWLN_KEY					'\n'
#define NULL_KEY					'\0'
#define CR_KEY						'\r'
#define TAB_KEY						'\t'

#define CHAR_NONWHITE_START			'!'
#define CHAR_QUOTE					'\''
#define CHAR_DQUOTE					'\"'
#define CHAR_DASH					'-'
#define CHAR_BSLASH					'\\'
#define CHAR_b						'b'
#define CHAR_c						'c'
#define CHAR_d						'd'
#define CHAR_n						'n'
#define CHAR_p						'p'
#define CHAR_r						'r'
#define CHAR_s						's'
#define CHAR_H						'H'
#define CHAR_I						'I'
#define CHAR_J						'J'
#define CHAR_K						'K'
#define CHAR_M						'M'
#define CHAR_N						'N'
#define CHAR_APOSTROPHE				'`'
#define CHAR_SPACE					' '
#define CHAR_t						't'
#define CHAR_CARAT					'^'
#define CHAR_ATRATE					'@'
#define CHAR_UNDERSCORE				'_'
#define CHAR_TILDE					'~'
#define CHAR_POUND					'#'

#define CHAR_FSLASH					'/'
#define CHAR_8						'8'

/** @brief Macros of common byte searching used in the parser */
#define CONSUME_WHITE(buffer, index)							\
	{															\
		int __index = index;									\
		while(*((buffer) + __index++) < CHAR_NONWHITE_START);	\
		index = __index - 1;									\
	}
#define CONSUME_NONWHITE(buffer, index)							\
	{															\
		int __index = index;									\
		while(*((buffer) + __index++) >= CHAR_NONWHITE_START);	\
		index = __index - 1;									\
	}
#define FIND_BYTE(buffer, byte, index)							\
	{															\
		int __index = index;									\
		while(*((buffer) + __index++) != byte);					\
		index = __index - 1;									\
	}

/** @brief count of array members containing pre-defined abort and report strings*/
#define CHAT_DEF_ABORT_COUNT		8
#define CHAT_DEF_REPORT_COUNT		1

/** @brief Pre-defined connect string */
#define CHAT_STRING_CONNECT			"CONNECT"

/** @brief Index of pre-defined connect string in the report array */
#define CHAT_CONNECT_INDEX			CHAT_REPORT_1

/** @brief List of pre-defined abort strings */
#define CHAT_STRING_BUSY 			"BUSY"
#define CHAT_STRING_NO_CARRIER		"NO CARRIER"
#define CHAT_STRING_LINE_IN_USE		"LINE IN USE"
#define CHAT_STRING_NO_LINE			"NO LINE"
#define CHAT_STRING_NO_DIALTONE		"NO DIALTONE"
#define CHAT_STRING_NO_ANSWER		"NO ANSWER"
#define CHAT_STRING_BLACKLISTED		"BLACKLISTED"
#define CHAT_STRING_UNOBTAIN_NO		"UN-OBTAINABLE NUMBER"

/** @brief internal return values for pre-defined abort sequences */
#define CHAT_BUSY_RET				CHAT_ERR_ABORT_1
#define CHAT_NO_CARRIER_RET			CHAT_ERR_ABORT_2
#define CHAT_LINE_IN_USE_RET		CHAT_ERR_ABORT_3
#define CHAT_NO_LINE_RET			CHAT_ERR_ABORT_4
#define CHAT_NO_DIALTONE_RET		CHAT_ERR_ABORT_5
#define CHAT_NO_ANSWER_RET			CHAT_ERR_ABORT_6
#define CHAT_BLACKLISTED_RET		CHAT_ERR_ABORT_7
#define CHAT_UNOBTAIN_NO_RET		CHAT_ERR_ABORT_8

/** @brief Enum values of internal bool type */
typedef enum chat_bool_enum
{
	CHAT_FALSE = 0,
	CHAT_TRUE = 1
} chat_bool_e;

/** @brief structure used for abort and report strings */
typedef struct chat_match_tag
{
	int len;
	char *str;
} chat_match_t;

/** @brief structure for keeping the values from chat script */
typedef struct chat_string_tag
{
	unsigned int timeout;
	unsigned int abort_index;
	chat_match_t abort_keys[MAX_ABORT_KEYS];
	unsigned int report_index;
	chat_match_t report_keys[MAX_REPORT_KEYS];
	chat_bool_e report_match[MAX_REPORT_KEYS];
} chat_string_t;

/** @brief Enum defining the internal state of chat parser */
typedef enum chat_state_enum
{
	CHATEXPECT,
	CHATSEND
} chat_state_e;

/** @brief Internal functions used inside chat parser */
static chat_bool_e getToken(char *chatLine, int max, int *currentIndex, char **token, char *swapChar);
static chat_bool_e convertExpect(char *token);
static int sendToken(int modemFd, char *token);
static int getExpect(int modemFd, chat_string_t *chatDescriptor, char *token);
static int Send2Modem(int modemFd, char *buf, int bufSize);
static int ReadModem(int modemFd, char *buf, int bufSize);
static int parse_chat(int modemFd, chat_string_t *pChatDescriptor, char *chatScript);

/******************************************************************************************/
/**  @brief linkSetUp function
  *
  *  This function checks the chat sequence either from file or buffer and creates the linked list
  *  This is the entry point function into chat parser
  *
  *  @param[in]  chatCfg		a pointer to PPPD_ChatInfo structure
  *  @param[in]  modemFd		File descriptor for modem
  *  @return PPPD_STATUS_OK if successful
  *  @return PPPD_STATUS_FAILURE in case of failure
  *  @return PPPD_STATUS_INVALID_OPTIONS in case of invalid input
  */
/******************************************************************************************/
SYSTEM_STATUS linkSetUp(PPPD_ChatInfo *chatCfg, int modemFd, PPPD_MessageId *messageId)
{
    PPPD_LOG_FN_ENTRY((__FUNCTION__));

	int chatRet;
	int chatFileFd, chatFileSz;
	char *chatScript;

	chat_string_t chatDescriptor =
	{
		CHAT_DEF_TIMEOUT,								/* Default timeout */
		CHAT_DEF_ABORT_COUNT,							/* Abort count */
		{												/* Abort Array */
			{
				(sizeof(CHAT_STRING_BUSY) - 1),
				CHAT_STRING_BUSY
			},
			{
				(sizeof(CHAT_STRING_NO_CARRIER) - 1),
				CHAT_STRING_NO_CARRIER
			},
			{
				(sizeof(CHAT_STRING_LINE_IN_USE) - 1),
				CHAT_STRING_LINE_IN_USE
			},
			{
				(sizeof(CHAT_STRING_NO_LINE) - 1),
				CHAT_STRING_NO_LINE
			},
			{
				(sizeof(CHAT_STRING_NO_DIALTONE) - 1),
				CHAT_STRING_NO_DIALTONE
			},
			{
				(sizeof(CHAT_STRING_NO_ANSWER) - 1),
				CHAT_STRING_NO_ANSWER
			},
			{
				(sizeof(CHAT_STRING_BLACKLISTED) - 1),
				CHAT_STRING_BLACKLISTED
			},
			{
				(sizeof(CHAT_STRING_UNOBTAIN_NO) - 1),
				CHAT_STRING_UNOBTAIN_NO
			},
			{
				0,
				NULL
			},
		},
		CHAT_DEF_REPORT_COUNT,							/* report count */
		{												/* report array */
			{
				(sizeof(CHAT_STRING_CONNECT) - 1),
				CHAT_STRING_CONNECT
			},
			{
				0,
				NULL
			},
		},
		{CHAT_FALSE,}									/* report found array */
	};

	if (chatCfg == NULL)
	{
		PPPD_LOG_ERROR(("Chat Ret: PPPD_STATUS_INVALID_OPTIONS"));
		return PPPD_STATUS_INVALID_OPTIONS;
	}

	PPPD_LOG_INFO(("chatCfg->ChatSeq: %s", chatCfg->ChatSeq));

	if (chatCfg->IsFilePath)
	{
		if ((chatFileFd = open(chatCfg->ChatSeq, O_RDONLY)) < 0)
		{
			/* Error print goes here */
			PPPD_LOG_ERROR(("Chat open fail"));
			*messageId = PPPD_Messages_UNDEF;
			return PPPD_STATUS_INVALID_OPTIONS;
		}
		
		if ((chatFileSz = lseek(chatFileFd, 0, SEEK_END)) < 0)
		{
			/* Size calculation failed */
			close(chatFileFd);
			PPPD_LOG_ERROR(("Chat file query error"));
			*messageId = PPPD_Messages_UNDEF;
			return PPPD_STATUS_INVALID_OPTIONS;
		}

		if (lseek(chatFileFd, 0, SEEK_SET) < 0)
		{
			/* File rewind failed */
			close(chatFileFd);
			PPPD_LOG_ERROR(("Chat Rewind error"));
			*messageId = PPPD_Messages_UNDEF;
			return PPPD_STATUS_INVALID_OPTIONS;
		}

		/* Allocate memory for script */
		 chatScript = (char *)PPPD_SERVER_ALLOC(chatFileSz + 1);
		if (chatScript == NULL)
		{
			/* Memory allocate failed */
			close(chatFileFd);
			PPPD_LOG_ERROR(("Chat memory allocation failed"));
			return PPPD_STATUS_FAILURE;
		}

		if (read(chatFileFd, chatScript, chatFileSz) != chatFileSz)
		{
			/* Read fail */
			if(PPPD_SERVER_FREE(chatScript) != MEMMAN_API_STATUS_OK)
			{
				PPPD_LOG_ERROR(("Memory Free Failed"));
			}
			close(chatFileFd);
			PPPD_LOG_ERROR(("Chat file read error"));
			*messageId = PPPD_Messages_UNDEF;
			return PPPD_STATUS_INVALID_OPTIONS;
		}

		/* Close chat File, no longer required */
		close(chatFileFd);
	}
	else
	{
		chatFileSz = strlen(chatCfg->ChatSeq);
		if (chatFileSz == 0)
		{
			PPPD_LOG_ERROR(("Chat Ret: PPPD_STATUS_INVALID_OPTIONS"));
			*messageId = PPPD_Messages_UNDEF;
			return PPPD_STATUS_INVALID_OPTIONS;
		}

		/* Allocate memory */
		chatScript = (char *)PPPD_SERVER_ALLOC(chatFileSz + 1);
		if (chatScript == NULL)
		{
			/* Memory allocation failed */
			PPPD_LOG_ERROR(("Chat memory creation error"));
			return PPPD_STATUS_FAILURE;
		}
		/* Copy chat script into internal memory */
		memcpy(chatScript, chatCfg->ChatSeq, chatFileSz);
	}
	/* Extra Null for protection */
	chatScript[chatFileSz] = NULL_KEY;

	PPPD_LOG_INFO(("Chat Script: %s\n", chatScript));

	switch (chatRet = parse_chat(modemFd, &chatDescriptor, chatScript))
	{
		case CHAT_ERR_NORMAL:
			PPPD_LOG_INFO(("Chat Ret: CHAT_ERR_NORMAL"));
			PPPD_LOG_INFO(("linkSetUp Ret: PPPD_STATUS_OK"));
			chatRet = PPPD_STATUS_OK;
			break;
		case CHAT_ERR_INTERNAL:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
			chatRet = PPPD_STATUS_FAILURE;
			break;
		case CHAT_ERR_RDWR:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
			chatRet = PPPD_STATUS_FAILURE;
			break;
		case CHAT_ERR_TIMEOUT:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_TIMEOUT"));
			if (chatDescriptor.report_match[CHAT_CONNECT_INDEX])
			{
				PPPD_LOG_ERROR(("Chat Ret: PPPD_STATUS_FAILURE"));
				chatRet = PPPD_STATUS_FAILURE;
			}
			else
			{
				PPPD_LOG_ERROR(("Chat Ret: PPPD_STATUS_INVALID_OPTIONS"));
				chatRet = PPPD_STATUS_INVALID_OPTIONS;
				*messageId = PPPD_Messages_UNDEF;
			}
			break;
		case CHAT_BUSY_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_BUSY_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_BUSY;
			break;
		case CHAT_NO_CARRIER_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_NO_CARRIER_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_NO_CARRIER;
			break;
		case CHAT_LINE_IN_USE_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_LINE_IN_USE_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_LINE_IN_USE;
			break;
		case CHAT_NO_LINE_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_NO_LINE_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_NOLINE;
			break;
		case CHAT_NO_DIALTONE_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_NO_DIALTONE_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_NO_DIALTONE;
			break;
		case CHAT_NO_ANSWER_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_NO_ANSWER_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_NO_ANSWER;
			break;
		case CHAT_BLACKLISTED_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_BLACKLISTED_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_BLACKLISTED;
			break;
		case CHAT_UNOBTAIN_NO_RET:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_UNOBTAIN_NO_RET"));
			chatRet = PPPD_STATUS_INVALID_OPTIONS;
			*messageId = PPPD_Messages_UN_OBTAINABLE_NO;
			break;
		default:
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_<%d>", chatRet));
			chatRet = PPPD_STATUS_FAILURE;
	}

	if(PPPD_SERVER_FREE(chatScript) != MEMMAN_API_STATUS_OK)
	{
		PPPD_LOG_ERROR(("Memory Free Failed"));
	}

	return chatRet;
}

/******************************************************************************************/
/**  @brief parse_chat function
  *
  *  The function parses the chat script and tries to bring the modem to PPP phase as per
  *  chat script
  *
  *  @param[in]  modemFd			Modem device file descriptor
  *  @param[in]  pChatDescriptor	Pointer to chat_string_t structure
  *  @param[in]  chatScript			Pointer to character buffer holding chat script
  *  @return CHAT_ERR_NORMAL		if successful
  *  @return CHAT_ERR_INTERNAL		if in case of error in chat syntax
  *  @return CHAT_ERR_TIMEOUT		if the expected string is not found
  *  @return CHAT_ERR_RDWR			if in case read/write to modem fails
  *  @return -1 to -16				if any of the abort sequence occured, -1 for first 
  *  								and -16 for last(maximum possible value
  */
/******************************************************************************************/
static int parse_chat(int modemFd, chat_string_t *pChatDescriptor, char *chatScript)
{
	char *parseCtxLine;
	char *chatLine;
	char *chatToken, *tempToken;
	char stpChar, tempStpChar;
	int chatLineLen, i, ret;
	chat_state_e state = CHATEXPECT;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	chatLine = strtok_r(chatScript, "\r\n", &parseCtxLine);
	if (chatLine == NULL)
	{
		PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_NORMAL"));
		return CHAT_ERR_NORMAL;
	}

	do
	{
		PPPD_LOG_INFO(("Chat Line: %s", chatLine));

		if (chatLine[0] == CHAR_POUND)
		{
			/* Comment Line */
			continue;
		}
		chatLineLen = strlen(chatLine);
		i = 0;

		while (i < chatLineLen)
		{
			if (!getToken(chatLine, chatLineLen, &i, &chatToken, &stpChar))
			{
				PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
				return CHAT_ERR_INTERNAL;
			}

			switch (state)
			{
				case CHATEXPECT:
					if (chatToken == NULL)
					{
						PPPD_LOG_INFO(("Chat Expect Token: (NULL)"));
						/* Nothing to expect, go for send */
						state = CHATSEND;
						break;
					}
					/* Check for TIMEOUT AND ABORT */
					if (!strncmp(TIMEOUT_KEY, chatToken, strlen(TIMEOUT_KEY)) && strlen(chatToken) == strlen(TIMEOUT_KEY))
					{
						if (getToken(chatLine, chatLineLen, &i, &tempToken, &tempStpChar))
						{
							if (tempToken == NULL)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
								return CHAT_ERR_INTERNAL;
							}
							pChatDescriptor->timeout = atoi(tempToken);
							if (pChatDescriptor->timeout == 0)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
								return CHAT_ERR_INTERNAL;
							}
						}
						else
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						break;
					}
					else if (!strncmp(ABORT_KEY, chatToken, strlen(ABORT_KEY)) && strlen(chatToken) == strlen(ABORT_KEY))
					{
						if (pChatDescriptor->abort_index >= MAX_ABORT_KEYS)
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						if (getToken(chatLine, chatLineLen, &i, &tempToken, &tempStpChar) && convertExpect(tempToken))
						{
							if (tempToken == NULL)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
								return CHAT_ERR_INTERNAL;
							}
							pChatDescriptor->abort_keys[pChatDescriptor->abort_index].str = tempToken;
							pChatDescriptor->abort_keys[pChatDescriptor->abort_index].len = strlen(tempToken);
							pChatDescriptor->abort_index++;
						}
						else
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						break;
					}
					else if (!strncmp(REPORT_KEY, chatToken, strlen(REPORT_KEY)) && strlen(chatToken) == strlen(REPORT_KEY))
					{
						if (pChatDescriptor->report_index >= MAX_REPORT_KEYS)
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						if (getToken(chatLine, chatLineLen, &i, &tempToken, &tempStpChar) && convertExpect(tempToken))
						{
							if (tempToken == NULL)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
								return CHAT_ERR_INTERNAL;
							}
							pChatDescriptor->report_keys[pChatDescriptor->report_index].str = tempToken;
							pChatDescriptor->report_keys[pChatDescriptor->report_index].len = strlen(tempToken);
							pChatDescriptor->report_index++;
						}
						else
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						break;
					}


					if (!convertExpect(chatToken))
					{
						PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
						return CHAT_ERR_INTERNAL;
					}

					switch (ret = getExpect(modemFd, pChatDescriptor, chatToken))
					{
						case CHAT_ERR_NORMAL:
							/* we got what we wanted */
							/* look for subsend, if exist, look for next token */
							while (stpChar == CHAR_DASH)
							{
								if (!getToken(chatLine, chatLineLen, &i, &chatToken, &stpChar))
								{
									PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
									return CHAT_ERR_INTERNAL;
								}
							}
							state = CHATSEND;
							break;
						case CHAT_ERR_TIMEOUT:
							/* timeout occured, look for subsend; otherwise return with error 3 */
							if (stpChar != CHAR_DASH)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_TIMEOUT"));
								return ret;
							}
							state = CHATSEND;
							break;
						default:
							/* Error cannot recover */
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_<%d>", ret));
							return ret;
					}
					break;

				case CHATSEND:
					/* send_token_to_modem */
					if ((ret = sendToken(modemFd, chatToken)) != CHAT_ERR_NORMAL)
					{
						PPPD_LOG_ERROR(("Chat Send Ret: <%d>", ret));
						return ret;
					}
					state = CHATEXPECT;
					break;
			}
		}
		
	} while ((chatLine = strtok_r(NULL, "\r\n", &parseCtxLine)) != NULL);

	PPPD_LOG_INFO(("Chat Ret: CHAT_ERR_NORMAL"));
	return CHAT_ERR_NORMAL;
}

/******************************************************************************************/
/**  @brief getToken function
  *
  *  The function gets the next token from the chat line
  *
  *  @param[in]  		chatLine		Line of chat from which a token has to be extractd
  *  @param[in]  		max				Number of characters available for processing on this lin
  *  @param[in][out] 	currentIndex	Current position in the line. updates on return
  *  @param[out]  		token			Pointer to token being returned
  *  @param[out] 		swapChar		Pointer holding the character immediatly after the token
  *  @return 			CHAT_TRUE		if successful
  *  @return			CHAT_FALSE		if in case of wrong chat syntax 
  */
/******************************************************************************************/
static chat_bool_e getToken(char *chatLine, int max, int *currentIndex, char **token, char *swapChar)
{
	int i;
	char *chatToken, *tokenEnd;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	i = *currentIndex;
	chatLine[max] = CHAR_NONWHITE_START;
	CONSUME_WHITE(chatLine, i);
	chatLine[max] = NULL_KEY;

	if (i == max)
	{
		*token = NULL;
		*swapChar = NULL_KEY;
		*currentIndex = i;

		PPPD_LOG_INFO(("Chat get token: (NULL)"));
		PPPD_LOG_INFO(("Chat Ret: CHAT_TRUE"));
		return CHAT_TRUE;
	}

	if (chatLine[i] == CHAR_QUOTE)
	{
		i++;
		chatToken = &chatLine[i];
		if (*chatToken != CHAR_QUOTE)
		{
			chatLine[max] = CHAR_QUOTE;
			FIND_BYTE(chatLine, CHAR_QUOTE, i);
			chatLine[max] = NULL_KEY;
			if (i == max)
			{
				PPPD_LOG_ERROR(("Chat Ret: CHAT_FALSE"));
				return CHAT_FALSE;
			}
			chatLine[i] = NULL_KEY;
		}
		else
		{
			chatLine[i] = NULL_KEY;
			chatToken = NULL;
		}
		i++;
	}
	else if (chatLine[i] == CHAR_DQUOTE)
	{
		i++;
		chatToken = &chatLine[i];
		if (*chatToken != CHAR_DQUOTE)
		{
			chatLine[max] = CHAR_DQUOTE;
			FIND_BYTE(chatLine, CHAR_DQUOTE, i);
			chatLine[max] = NULL_KEY;
			if (i == max)
			{
				PPPD_LOG_ERROR(("Chat Ret: CHAT_FALSE"));
				return CHAT_FALSE;
			}
			chatLine[i] = NULL_KEY;
		}
		else
		{
			chatLine[i] = NULL_KEY;
			chatToken = NULL;
		}
		i++;
	}
	else
	{
		chatToken = chatLine + i;
		if (*chatToken != CHAR_DASH)
		{
			tokenEnd = strchr(chatToken, (int)CHAR_DASH);
			CONSUME_NONWHITE(chatLine, i);
			if (tokenEnd && (tokenEnd < (chatLine + i)))
			{
				i = tokenEnd - chatLine;
			}
		}
		else
		{
			chatToken = NULL;
		}
	}
	*swapChar = chatLine[i];
	chatLine[i] = NULL_KEY;
	*currentIndex = ++i;
	*token = chatToken;

	if (chatToken == NULL)
	{
		PPPD_LOG_INFO(("Chat get token: (NULL)"));
	}
	else
	{
		PPPD_LOG_INFO(("Chat get token: %s", chatToken));
	}

	PPPD_LOG_INFO(("Chat end token: %c", *swapChar));
	PPPD_LOG_INFO(("Chat Ret: CHAT_TRUE"));
	return CHAT_TRUE;
}

/******************************************************************************************/
/**  @brief convertExpect function
  *
  *  The function converts any special sequence in the token into correspoing byte value
  *
  *  @param[in]	token	Token which might contain special sequence which need to be replace
  *  @return 			CHAT_TRUE		if successful
  *  @return			CHAT_FALSE		if in case of wrong chat syntax 
  */
/******************************************************************************************/
static chat_bool_e convertExpect(char *token)
{
	unsigned int temp;
	int i, j, tokenLen;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	if (token == NULL)
	{
		PPPD_LOG_INFO(("Chat Convert: (NULL)"));
		PPPD_LOG_INFO(("Chat Ret: CHAT_TRUE"));
		return CHAT_TRUE;
	}

	tokenLen = strlen(token);
	PPPD_LOG_INFO(("Chat Before Convert: %s", token));

	for (i = 0, j = 0; i < tokenLen; i++, j++)
	{
		switch (token[i])
		{
			case CHAR_BSLASH:
				i++;
				switch (token[i])
				{
					case CHAR_BSLASH:
						token[j] = CHAR_BSLASH;
						break;
					case CHAR_b:
						token[j] = BACKSPACE_KEY;
						break;
					case CHAR_n:
						token[j] = NWLN_KEY;
						break;
					case CHAR_r:
						token[j] = CR_KEY;
						break;
					case CHAR_s:
						token[j] = CHAR_SPACE;
						break;
					case CHAR_t:
						token[j] = TAB_KEY;
						break;
					case CHAR_CARAT:
						token[j] = CHAR_CARAT;
						break;
					default:
						if ((token[i] > CHAR_FSLASH && token[i] < CHAR_8) &&
							(token[i+1] > CHAR_FSLASH && token[i+1] < CHAR_8) &&
							(token[i+2] > CHAR_FSLASH && token[i+2] < CHAR_8))
						{
							temp = ((token[i] & 0x7) << 6) + ((token[i+1] & 0x7) << 3) + (token[i+2] & 0x7);
							if ((temp == (unsigned int)BACKSPACE_KEY) ||
								(temp == (unsigned int)NWLN_KEY) ||
								(temp == (unsigned int)CR_KEY) ||
								(temp == (unsigned int)CHAR_SPACE)  ||
								(temp == (unsigned int)TAB_KEY))
							{
								token[j] = (char)temp;
								i += 3;
							}
							else if ((unsigned int)CHAR_NONWHITE_START <= temp && temp <= (unsigned int)CHAR_TILDE)
							{
								token[j] = (char)temp;
								i += 3;
							}
							else
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_FALSE"));
								return CHAT_FALSE;
							}
						}
						else
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_FALSE"));
							return CHAT_FALSE;
						}
				}
				break;
			case CHAR_CARAT:
				i++;
				switch(token[i])
				{
					case CHAR_H:
						token[j] = BACKSPACE_KEY;
						break;
					case CHAR_I:
						token[j] = TAB_KEY;
						break;
					case CHAR_J:
						token[j] = NWLN_KEY;
						break;
					case CHAR_M:
						token[j] = CR_KEY;
						break;
					case CHAR_APOSTROPHE:
						token[j] = CHAR_SPACE;
						break;
					default:
						PPPD_LOG_ERROR(("Chat Ret: CHAT_FALSE"));
						return CHAT_FALSE;
				}
				break;
			default:
				token[j] = token[i];
		}
	}
	token[j] = NULL_KEY;

	PPPD_LOG_INFO(("Chat Convert: %s", token));
	PPPD_LOG_INFO(("Chat Ret: CHAT_TRUE"));
	return CHAT_TRUE;
}

/******************************************************************************************/
/**  @brief sendToken function
  *
  *  Sends the token to modem after conversion of any special sequence in the token
  *
  *  @param[in] token				Pointer to token to be send
  *  @return 	CHAT_ERR_NORMAL		if successful
  *  @return	CHAT_ERR_RDWR		if write to modem fails
  *  @return	CHAT_ERR_INTERNAL	in case of incorrect chat syntax
  */
/******************************************************************************************/
static int sendToken(int modemFd, char *token)
{
	int i, j;
	int lastSend, tokenLen;
	unsigned int temp;
	chat_bool_e sendCR;
	struct timespec stime;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	if (token == NULL)
	{
		PPPD_LOG_INFO(("Chat send: (NULL) "));
		if (Send2Modem(modemFd, "\r", 1) != 1)
		{
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
			return CHAT_ERR_RDWR;
		}
		PPPD_LOG_INFO(("Chat ret: CHAT_ERR_NORMAL"));	
		return CHAT_ERR_NORMAL;
	}
	else
	{
		tokenLen = strlen(token);
		PPPD_LOG_INFO(("Chat send: %s", token));
	}

	lastSend = 0;
	sendCR = CHAT_TRUE;

	for (i = 0, j = 0; i < tokenLen; i++, j++)
	{
		switch (token[i])
		{
			case CHAR_BSLASH:
				i++;
				switch (token[i])
				{
					case CHAR_BSLASH:
						token[j] = CHAR_BSLASH;
						break;
					case CHAR_b:
						token[j] = BACKSPACE_KEY;
						break;
					case CHAR_c:
						if (i != (tokenLen - 1))
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
						sendCR = CHAT_FALSE;
						j--;
						break;
					case CHAR_d:
						stime.tv_sec = ONE_SEC;
						stime.tv_nsec = ZERO_MS;
						if (Send2Modem(modemFd, token + lastSend, j - lastSend) != (j - lastSend))
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
							return CHAT_ERR_RDWR;
						}
						lastSend = j--;
						nanosleep(&stime, NULL);
						break;
					case CHAR_K:
						/* TODO: Handle break */
						--j;
						break;
					case CHAR_n:
						token[j] = NWLN_KEY;
						break;
					case CHAR_N:
						token[j] = NULL_KEY;
						break;
					case CHAR_p:
						stime.tv_sec = ZERO_SEC;
						stime.tv_nsec = HUNDRED_MS;
						if (Send2Modem(modemFd, token + lastSend, j - lastSend) != (j - lastSend))
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
							return CHAT_ERR_RDWR;
						}
						lastSend = j--;
						nanosleep(&stime, NULL);
						break;
					case CHAR_r:
						token[j] = CR_KEY;
						break;
					case CHAR_s:
						token[j] = CHAR_SPACE;
						break;
					case CHAR_t:
						token[j] = TAB_KEY;
						break;
					case CHAR_CARAT:
						token[j] = CHAR_CARAT;
						break;
					default:
						if ((token[i] > CHAR_FSLASH && token[i] < CHAR_8) &&
							(token[i+1] > CHAR_FSLASH && token[i+1] < CHAR_8) &&
							(token[i+2] > CHAR_FSLASH && token[i+2] < CHAR_8))
						{
							temp = ((token[i] & 0x7) << 6) + ((token[i+1] & 0x7) << 3) + (token[i+2] & 0x7);
							if (temp > 255)
							{
								PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
								return CHAT_ERR_INTERNAL;
							}
							token[j] = (char)temp;
							i += 3;
						}
						else
						{
							PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
							return CHAT_ERR_INTERNAL;
						}
				}
				break;
			case CHAR_CARAT:
				i++;
				if (CHAR_ATRATE <= token[i] && token[i] <= CHAR_UNDERSCORE)
				{
					token[j] = (char)(token[i] & 0x1f);
				}
				else
				{
					PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
					return CHAT_ERR_INTERNAL;
				}
				break;
			default:
				token[j] = token[i];
		}
	}

	if (sendCR)
	{
		*(token + (j - lastSend)) = CR_KEY;
		j++;
	}

	if (j - lastSend)
	{
		if (Send2Modem(modemFd, token + lastSend, j - lastSend) != (j - lastSend))
		{
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
			return CHAT_ERR_RDWR;
		}
	}

	/* Restore null termination */
	*(token + tokenLen) = NULL_KEY;

	PPPD_LOG_INFO(("Chat Ret: CHAT_ERR_NORMAL"));
	return CHAT_ERR_NORMAL;
}

/******************************************************************************************/
/**  @brief getExpect function
  *
  *  The function checks whether the byte sequence from modem matches with the expected token
  *
  *  @param[in]		modemFd				Modem device file descriptor
  *  @param[in]		chatDescriptor		Pointer to chat_string_t structure
  *  @param[in]		chatToken			Token expected from modem
  *  @return		CHAT_ERR_NORMAL		if successful
  *  @return		CHAT_ERR_INTERNAL	if in case if internal buffer overflows
  *  @return		CHAT_ERR_TIMEOUT	if the expected string is not found
  *  @return		CHAT_ERR_RDWR		if in case read from modem fails
  *  @return -1 to -16					if any of the abort sequence occured, -1 for first 
  *										and -16 for last(maximum possible value)
  */
/******************************************************************************************/
static int getExpect(int modemFd, chat_string_t *chatDescriptor, char *chatToken)
{
	int j;
	int mmRetSize;
	int mmRespSz, mmRespBufLeft;
	int mmTempSize, mmSegSize;
	char *mmTempResp;
	char mmRespBuf[MAX_MRESP_BUFSZ + 1];
	chat_bool_e expectFound = CHAT_FALSE;
	struct timeval timeLimit, timeCurr;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));
	PPPD_LOG_INFO(("Chat Expecting: %s", chatToken));

	mmRespSz = 0;
	mmRespBufLeft = MAX_MRESP_BUFSZ;
	mmRespBuf[MAX_MRESP_BUFSZ] = NULL_KEY;

	gettimeofday(&timeCurr, NULL);
	timeLimit.tv_sec = timeCurr.tv_sec + chatDescriptor->timeout;
	
	while (mmRespBufLeft)
	{
		/* Get what modem gives */
		if ((mmRetSize = ReadModem(modemFd, mmRespBuf + mmRespSz, mmRespBufLeft)) < 0)
		{
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_RDWR"));
			return CHAT_ERR_RDWR;
		}
		else
		{
			mmRespSz += mmRetSize;
			mmRespBufLeft -= mmRetSize;
		}
		mmRespBuf[mmRespSz] = NULL_KEY;

		/* Do we have what we need ? */
		mmTempSize = mmRespSz;
		mmTempResp = mmRespBuf;
		while (mmTempSize >= (int)strlen(chatToken))
		{
			if (strstr(mmTempResp, chatToken))
			{
				PPPD_LOG_INFO(("Expectd token: %s found!!!", chatToken));
				expectFound = CHAT_TRUE;
				break;
			}
			PPPD_LOG_INFO(("Read O/p: %s \n", mmTempResp));
			mmSegSize = strlen(mmTempResp) + 1;
			mmTempSize -= mmSegSize;
			mmTempResp += mmSegSize;
		}

		if (expectFound)
		{
			break;
		}

		/* Search for abort sequence */
		mmTempSize = mmRespSz;
		mmTempResp = mmRespBuf;
		while (mmTempSize > 0)
		{
			for (j = 0; j < chatDescriptor->abort_index; j++)
			{
				if (strstr(mmTempResp, chatDescriptor->abort_keys[j].str))
				{
					PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_ABORT_1 - %d", j));
					return (CHAT_ERR_ABORT_1 - j);
				}
			}
			mmSegSize = strlen(mmTempResp) + 1;
			mmTempSize -= mmSegSize;
			mmTempResp += mmSegSize;
		}

		/* Search for report sequence */
		mmTempSize = mmRespSz;
		mmTempResp = mmRespBuf;
		while (mmTempSize > 0)
		{
			for (j = 0; j < chatDescriptor->report_index; j++)
			{
				if (strstr(mmTempResp, chatDescriptor->report_keys[j].str))
				{
					chatDescriptor->report_match[j] = CHAT_TRUE;
				}
			}
			mmSegSize = strlen(mmTempResp) + 1;
			mmTempSize -= mmSegSize;
			mmTempResp += mmSegSize;
		}

		/* See whether we consumed all our time */
		gettimeofday(&timeCurr, NULL);
		if (timeLimit.tv_sec < timeCurr.tv_sec)
		{
			PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_TIMEOUT"));
			return CHAT_ERR_TIMEOUT;
		}
	}

	if (expectFound)
	{
		PPPD_LOG_INFO(("Chat Ret: CHAT_ERR_NORMAL"));
		return CHAT_ERR_NORMAL;
	}
	else
	{
		PPPD_LOG_ERROR(("Chat Ret: CHAT_ERR_INTERNAL"));
		return CHAT_ERR_INTERNAL;
	}
}

/******************************************************************************************/
/**  @brief ReadModem function
  *
  *  Function reads from modem
  *
  *  @param[in]		modemFd				Modem device file descriptor
  *  @param[out]	buf					Pointer to buffer where data from modem will be put
  *  @param[in]		bufSize				Maximum size of the buffer
  *  @return		integer				Bytes/error return from device file read
  */
/******************************************************************************************/
static int ReadModem(int modemFd, char *buf, int bufSize)
{
	int ret;
	fd_set fds;
	struct timeval stime;

	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	FD_ZERO(&fds);
	FD_SET(modemFd, &fds);
	stime.tv_sec = ONE_SEC;
	stime.tv_usec = ZERO_MS;

	ret = select((modemFd + 1), &fds, NULL, NULL, &stime);
	if (ret <= 0)
	{
		PPPD_LOG_INFO(("Chat Select return"));
		return ret;
	}

	ret = read(modemFd, buf, bufSize);
	PPPD_LOG_INFO(("ReadModem: read ret = %d \n", ret));
	return ret;
}

/******************************************************************************************/
/**  @brief Send2Modem function
  *
  *  Function writes to modem
  *
  *  @param[in]		modemFd				Modem device file descriptor
  *  @param[out]	buf					Pointer to buffer which is to be written to modem
  *  @param[in]		bufSize				Size of the buffer
  *  @return		integer				Bytes/error return from device file write
  */
/******************************************************************************************/
static int Send2Modem(int modemFd, char *buf, int bufSize)
{
	int ret = 0;
	PPPD_LOG_FN_ENTRY((__FUNCTION__));

	ret = write(modemFd, buf, bufSize);
	PPPD_LOG_INFO(("Send2Modem: write ret = %d \n", ret));
	return ret;
}
