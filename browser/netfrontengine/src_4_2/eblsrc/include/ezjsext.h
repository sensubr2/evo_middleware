/*
	ezjsext.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file ezjsext.h
*	\brief EZJSExt.h
*/

#ifndef EZJSEXT_H
#define EZJSEXT_H

#include "ezfront.h"
#ifdef EZB_USE_JAVASCRIPT_EXT
SLIM_BEGIN_C_LINKAGE

/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure contains currently supported data type.
 */

enum eEZJSParamType_ {
	EZJS_PARAMTYPE_BOOLEAN = 0,   /*!< boolean */
	EZJS_PARAMTYPE_INTEGER,       /*!< integer */
	EZJS_PARAMTYPE_STRING         /*!< string  */ 
};
typedef enum eEZJSParamType_ eEZJSParamType;

/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure contains value of single data type.
 */
struct sEZJSExtMethodParamBoolean_
{
	slim_bool					fVal;       /*!< boolean value */
};
typedef struct sEZJSExtMethodParamBoolean_ sEZJSExtMethodParamBoolean;

struct sEZJSExtMethodParamInteger_
{
	slim_int					fVal;       /*!< int value */
};
typedef struct sEZJSExtMethodParamInteger_  sEZJSExtMethodParamInteger;

struct sEZJSExtMethodParamString_
{
	slim_char*					fVal;       /*!< string value  */ 
	slim_int					fLength;    /*!< string length */
};
typedef struct sEZJSExtMethodParamString_ sEZJSExtMethodParamString;


/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following union contains data values and types .
 */
union uEZJSExtMethodParam_
{
	sEZJSExtMethodParamBoolean	fBoolean;   /*!< boolean  */ 
	sEZJSExtMethodParamInteger	fInteger;   /*!< integer  */ 
	sEZJSExtMethodParamString	fString;    /*!< string   */ 
};
typedef union uEZJSExtMethodParam_ uEZJSExtMethodParam;

/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure descript single method parameters.
 */
struct sEZJSExtMethodParam_                
{
	eEZJSParamType				fType;      /*!< parameter type */   
	uEZJSExtMethodParam			fParam;     /*!< parameter value*/ 
};
typedef struct sEZJSExtMethodParam_ sEZJSExtMethodParam;

/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure descript all method parameters.
 */
struct sEZJSExtMethodParams_
{
	slim_int					fParamCount;  /*!< parameter count */   
	sEZJSExtMethodParam*		fParams;      /*!< all parameters  */   
};
typedef struct sEZJSExtMethodParams_ sEZJSExtMethodParams;

typedef void* EZJSExtApp;
typedef void* EZJSObject;

/*!
 *	\brief Callback function EZJSExt_CB_ClassNameProc
 *
 *	This callback function is called before a class method is called
 *
 *	\param void
 *	\return class name
 *
 */
typedef slim_char* (*EZJSExt_CB_ClassNameProc)(void);

/*!
 *	\brief Callback function EZJSExt_CB_ConstructorProc
 *
 *	This callback function is called when a object of a class is created
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EZFront
 *  \param in_params input parameters
 *	\return void
 *
 */
typedef void (*EZJSExt_CB_ConstructorProc)(EZJSExtApp in_app, const EZJSObject in_obj, hEZFront self, const sEZJSExtMethodParams* const in_params);

/*!
 *	\brief Callback function EZJSExt_CB_MethodProc
 *
 *	This callback function is called when a method of a class is created
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EZFront
 *  \param in_params input parameters
 *	\return void
 *
 */
typedef void (*EZJSExt_CB_MethodProc)(EZJSExtApp in_app, const EZJSObject in_obj, hEZFront self, const sEZJSExtMethodParams* const in_params);

/*!
 *	\brief Callback function EZJSExt_CB_DestructorProc
 *
 *	This callback function is called when a class is destroyed
 *
 *  \param in_app application
 *  \param in_obj meaningless  
 *	\param self parameter to be passed back to EZFront
 *	\return void
 *
 */
typedef void (*EZJSExt_CB_DestructorProc)(EZJSExtApp in_app, const EZJSObject in_obj, hEZFront self);

/*!
 *	\brief <h2>Sets return value for one method.</h2>
 *
 *	\param self parameter to be passed back to EZFront
 *	\param in_app application
 *  \param in_obj meaningless 
 *  \param in_params input parameters
 *	\return void
 *
 */
SLIM_API void EZB_JSExtMethod_SetReturnValue(hEZFront self, const EZJSExtApp in_app, const EZJSObject in_obj, const sEZJSExtMethodParam* const in_param);


/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure contains user defined class methods.
 */
struct sEZJSExtUserMethod_
{
	slim_char*					fMethodName;		/*!< method name */
	slim_int					fMethodMaxParams;   /*!< method max count of parameters*/ 
	EZJSExt_CB_MethodProc		fMethodCallBack;    /*!< method call */
};
typedef struct sEZJSExtUserMethod_ sEZJSExtUserMethod;


/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure contains user defined single class.
 */
struct sEZJSExtUserClass_                         
{
	slim_int					fConstructorMaxParams; /*!< constructor max count of parameters*/
	EZJSExt_CB_ConstructorProc  fConstructor;          /*!< constructor call     */
	EZJSExt_CB_DestructorProc	fDestructor;           /*!< destructor call      */
	EZJSExt_CB_ClassNameProc	fClassNameHandler;     /*!< get class name call  */ 
	slim_int					fMethodCount;          /*!< max count of methods */
	sEZJSExtUserMethod*			fUserMethods;          /*!< method structure     */
};
typedef struct sEZJSExtUserClass_ sEZJSExtUserClass;


/*!
 *	\brief <h2>EZFront Javascript Extensions</h2>
 *
 *	The following structure contains user defined classes.
 */
struct sEZJSExtUserClassFactory_
{
	slim_int					fClassCount;        /*!< count of classes     */
	sEZJSExtUserClass*			fUserClass;         /*!< user defined classes */
};
typedef struct sEZJSExtUserClassFactory_ sEZJSExtUserClassFactory;

/*!
 *	\brief <h2>input user defined class to ezfront.</h2>
 *
 *	\param self parameter to be passed back to EZFront
 *	\param in_arg application
 *  \param in_jsClassSet user defined class factory 
 *  \param in_relationships relationship between classes
 *	\return register succeeds
 *
 */
SLIM_API slim_bool EZB_JSExt_Register(hEZFront self, void* in_arg, const sEZJSExtUserClassFactory* in_jsClassSet, const slim_char* in_relationships);

SLIM_END_C_LINKAGE
#endif
#endif

