#ifndef AMS_DEBUG_OUTPUT_H
#define AMS_DEBUG_OUTPUT_H

#ifdef AMS_DEBUG
	#ifdef AMS_DEBUG_WITH_XDEBUG
		extern "C"{
			#include "xdebug_ng.h"
		}
		/* IMPORTANT_DEBUG == ERROR && WARNING */
		/* NORMAL_DEBUG == IMPORTANT_DEBUG && TRACE */
		#define AMS_DEBUG_LEVEL		NORMAL_DEBUG
		#define AMS_DEBUG_LEVEL_ERROR		XDEBUG_LEVEL_ERROR
		#define AMS_DEBUG_LEVEL_WARNING		XDEBUG_LEVEL_WARNING
		#define AMS_DEBUG_LEVEL_TRACE		XDEBUG_LEVEL_LOW_REPORT
	#else
		#define AMS_DEBUG_LEVEL_ERROR		3
		#define AMS_DEBUG_LEVEL_WARNING		2
		#define AMS_DEBUG_LEVEL_TRACE		1
	#endif /* AMS_DEBUG_WITH_XDEBUG */
		
	#define AMS_DEBUG_BUF_LEN	512
	class AmsDbgOut{
	public:
		AmsDbgOut();
		void Init();
		void Set(const char *format, ...);
		void Output(unsigned char* file_name,
					unsigned char* func_name,
					int line_no,
					unsigned long level);
		void ResetBuf(){ buf_[0] = '\0';};
		void AddToBuf(const char *format, ...);
	private:
		static char buf_[ AMS_DEBUG_BUF_LEN ];
		unsigned char componentID_;
	};
	extern AmsDbgOut amsDbgOut;
	#define  NO_WARNINGS(X) X = X
	#define AMS_DEBUG_DEFINE_FILE_INFO(FILE_NAME_STR)		static unsigned char* _file_name = (unsigned char*)FILE_NAME_STR
	#define AMS_DEBUG_DEFINE_FUNC_INFO(FUNCTION_NAME_STR)	static unsigned char* _func_name = (unsigned char*)FUNCTION_NAME_STR; NO_WARNINGS(_func_name); NO_WARNINGS(_file_name)
	#define AMS_DEBUG_DECLARE	AmsDbgOut amsDbgOut;	/* use ONLY one time! preferential in ams.cpp */
	#define AMS_DEBUG_INIT		amsDbgOut.Init()		/* use ONLY one time! preferential in AMS_Init (...) */
			
	#define AMS_DEBUG_SET_AND_OUT(X,LEVEL)	{ amsDbgOut.Set X ; amsDbgOut.Output( _file_name, _func_name, __LINE__, LEVEL); }
	#define AMS_DEBUG_TRACE(X)				AMS_DEBUG_SET_AND_OUT(X,AMS_DEBUG_LEVEL_TRACE)
	#define AMS_DEBUG_WARN(X)				AMS_DEBUG_SET_AND_OUT(X,AMS_DEBUG_LEVEL_WARNING)
	#define AMS_DEBUG_ERROR(X)				AMS_DEBUG_SET_AND_OUT(X,AMS_DEBUG_LEVEL_ERROR)
		
	#define AMS_DEBUG_RESET_BUF  amsDbgOut.ResetBuf();
	#define AMS_DEBUG_ADD_2_BUF(X) { amsDbgOut.AddToBuf X ; }
	#define AMS_DEBUG_OUT_TRACE	{ amsDbgOut.AddToBuf( "\n" ); amsDbgOut.Output( _file_name, _func_name, __LINE__, AMS_DEBUG_LEVEL_TRACE); amsDbgOut.ResetBuf(); }
	#define AMS_Debug(X)			OUT_F X		/* TMP!!! */
#else /* AMS_DEBUG */
	#define AMS_DEBUG_DEFINE_FILE_INFO(FILE_NAME_STR)
	#define AMS_DEBUG_DEFINE_FUNC_INFO(FUNCTION_NAME_STR)
	#define AMS_PREFIX
	#define AMS_DEBUG_TRACE(X)
	#define AMS_DEBUG_WARN(X)
	#define AMS_DEBUG_ERROR(X)
	#define AMS_Debug(X)				/* TMP!!! */
	#define AMS_DEBUG_DECLARE
	#define AMS_DEBUG_INIT
	#define NO_WARNINGS(X)
#endif /* AMS_DEBUG */

#endif /* AMS_DEBUG_OUTPUT_H */
