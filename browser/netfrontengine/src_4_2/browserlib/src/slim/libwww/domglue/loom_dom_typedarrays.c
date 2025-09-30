/*
	slim_dom_xmlhttprequest.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/loom_dom_typedarrays.h>
#include <math.h>

#ifdef SLIM_CONFIG_USE_WEBGL
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

slim_int
String_Contains(unsigned char* s,slim_int length)
{
	slim_int i=0;
	slim_int count=1;
	if(length==0)
		return 0;
	for(;i<length;i++)
	{
		if(s[i]==',')
			count++;
	}
	return count;
}

void
String_ToInt32Array(unsigned char* s,slim_int length,slim_int *array,slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_int) (temp*minus*notation);
		itemNum++;
	}
}
void
String_ToWordArray(unsigned char* s,slim_int length,slim_word *array,slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;

		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_word) (temp*minus*notation);
		itemNum++;
	}

}
slim_bool
String_ToInt(unsigned char* s,int length,int* outVal)
{
	slim_int i=0;
	slim_int minus=1;
	*outVal=0;
	if(length==4 && s[0]=='n' && s[1]=='u' && s[2]=='l' && s[3]=='l')
		return 1;
	if(length==9 && s[0]=='u' && s[1]=='n' && s[2]=='d' && s[3]=='e' && s[4]=='f' && s[5]=='i' && s[6]=='n' && s[7]=='e' &&  s[8]=='d')
		return 2;
	if(s[0]=='-')
	{
		minus=-1;
		i++;
	}

	while(i<length)
	{
		if(s[i]<48 || s[i]>57)
			return slim_false;
		(*outVal)*=10;
		(*outVal)+=s[i]-48;
		i++;
	}
	(*outVal)*=minus;
	return 1;
}
slim_bool
String_ToUInt(unsigned char* s,int length,unsigned int* outVal)
{
	slim_int i=0;
	slim_int minus=1;
	*outVal=0;
	if(length==4 && s[0]=='n' && s[1]=='u' && s[2]=='l' && s[3]=='l')
		return 1;
	if(length==9 && s[0]=='u' && s[1]=='n' && s[2]=='d' && s[3]=='e' && s[4]=='f' && s[5]=='i' && s[6]=='n' && s[7]=='e' &&  s[8]=='d')
		return 2;
	if(s[0]=='-')
	{
		minus=-1;
		i++;
	}
	
	while(i<length)
	{
		if(s[i]<48 || s[i]>57)
			return slim_false;
		(*outVal)*=10;
		(*outVal)+=s[i]-48;
		i++;
	}
	(*outVal)*=minus;
	return 1;
}
void
String_ToTinyArray(unsigned char* s,int length,slim_tiny* array, slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_tiny) (temp*minus*notation);
		itemNum++;
	}
}
void
String_ToByteArray(unsigned char* s,int length,slim_byte *array,slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_byte) (temp*minus*notation);
		itemNum++;
	}
}
void
String_ToHalfArray(unsigned char* s,int length,slim_half *array,slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_half) (temp*minus*notation);
		itemNum++;
	}
}
void
String_ToShortArray(unsigned char* s,int length,slim_short *array,slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			array[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			temp*=10.0;
			temp+=s[i]-48;
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				temp2*=10;
				temp+=(s[i]-48)/temp2;
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					notation*=10;
					notation+=(s[i]-48);
					i++;
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		array[itemNum]=(slim_short) (temp*minus*notation);
		itemNum++;
	}
}
slim_double power_of_10(slim_int power)
{
	slim_double retVal=10;
	if(power==0)
	{
		return 1.0;
	}
	while(power>1)
	{
		retVal*=10;
		power--;
	}
	return retVal;
}
void
String_ToFloat32Array(unsigned char* s,int length,slim_float* floatArray, slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			floatArray[itemNum]=0;
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			if(s[i]!=' ')
			{
				temp*=10.0;
				temp+=s[i]-48;
			}
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				if(s[i]!=' ')
				{
					temp2*=10;
					temp+=(s[i]-48)/temp2;
				}
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					if(s[i]!=' ')
					{
						notation*=10;
						notation+=(s[i]-48);
					}
					i++;
					
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		floatArray[itemNum]=(slim_float) (temp*minus*notation);
		itemNum++;
	}
}

void
String_ToFloat32ArrayCnstr(unsigned char* s,int length,slim_float* floatArray,slim_float* NaNArray, slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_float notatnionMinus=1;
	
	slim_float minus;
	
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			floatArray[itemNum]=0.0f;
			slim_memset(&NaNArray[itemNum],0xcdcdcdcd,sizeof(slim_float));
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			if(s[i]!=' ')
			{
				temp*=10.0;
				temp+=s[i]-48;
			}
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				if(s[i]!=' ')
				{
					temp2*=10;
					temp+=(s[i]-48)/temp2;
				}
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					if(s[i]!=' ')
					{
						notation*=10;
						notation+=(s[i]-48);
					}
					i++;

				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		floatArray[itemNum]=(slim_float) (temp*minus*notation);
		NaNArray[itemNum]=slim_false;
		itemNum++;
	}
}

slim_int
String_ToDouble(unsigned char* s,int length,slim_double* out_double)
{
	slim_int i=0;

	slim_double temp,temp2;
	slim_double notation;
	slim_double notatnionMinus=1;
	
	slim_double minus;
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			if(s[i]!=' ')
			{
				temp*=10.0;
				temp+=s[i]-48;
			}
			i++;
		}
		if(s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				if(s[i]!=' ')
				{
					temp2*=10;
					temp+=(s[i]-48)/temp2;
				}
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					if(s[i]!=' ')
					{
						notation*=10;
						notation+=(s[i]-48);
					}
					i++;
					
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		*out_double=(slim_float) (temp*minus*notation);
		if(i!=length-1)
		{
			return SLIM_E_INVAL;
		}
		else
		{
			return SLIM_E_OK;
		}

}


void
String_ToFloat64Array(unsigned char* s,int length,slim_double* doubleArray,slim_double* NaNArray, slim_int arrayLength)
{
	slim_int i=0;
	slim_int itemNum=0;
	slim_double temp,temp2;
	slim_double notation;
	slim_double notatnionMinus=1;

	slim_double minus;
	for(;i<length;i++)
	{
		temp=0;
		temp2=1;
		notation=1;
		notatnionMinus=1;
		if(s[i]=='-')
		{
			minus=-1;
			i++;
		}
		else
			minus=1;
		if(i+2<length && s[i]=='N' && s[i+1]=='a' && s[i+2]=='N')
		{
			doubleArray[itemNum]=0;
			slim_memset(&NaNArray[itemNum],0xcdcdcdcd,sizeof(slim_double));
			itemNum+=1;
			i+=3;
			continue;
		}
		while(s[i]!='.' && s[i]!=',' && i<length)
		{
			if(s[i]!=' ')
			{
				temp*=10.0;
				temp+=s[i]-48;
			}
			i++;
		}
		if(i<length && s[i]=='.')
		{
			i++;
			while(s[i]!=',' && i<length && s[i]!='e')
			{
				if(s[i]!=' ')
				{
					temp2*=10;
					temp+=(s[i]-48)/temp2;
				}
				i++;
			}
			if(s[i]=='e')
			{
				notation=0;
				i++;
				if(s[i]=='-')
				{
					notatnionMinus=-1;
					i++;
				}
				while(s[i]!=',' && i<length)
				{
					if(s[i]!=' ')
					{
						notation*=10;
						notation+=(s[i]-48);
					}
					i++;
					
				}
				notation*=notatnionMinus;
				notation= pow(10,notation);
			}
		}
		doubleArray[itemNum]=(slim_float) (temp*minus*notation);
		itemNum++;
	}
}
slim_int
String_length(unsigned char* s)
{
	slim_int i=0;
	while(s[i]!=(int)slim_nil && i<256)
	{
		i++;
	}
	return i;
}
void
DOMUtil_Method_NewArrayBuffer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int i=0;

	slim_int arrayLength;
	slim_handle hinfo;
	WebGLArrayInfo *info;
	TDOMBindClass *bind_class;
	slim_pix window_pix;

	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMObj obj;

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &arrayLength)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if(arrayLength<0)
	{
		TScriptEngine_ThrowRangeException(in_engine,TScriptEngine_GetBind(in_engine),SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	if(!hinfo){

		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	info=(WebGLArrayInfo*)slim_handle_lock(hinfo);

	info->fcellSize=1;
	info->fBufferUseCnt=slim_true;
	info->fcount=arrayLength;
	info->fmaxCount=arrayLength;
	info->fbyteOffset=0;

	info->farray=slim_handle_zeroalloc(sizeof(slim_tiny)*arrayLength);
	if(!info->farray){
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	info->fNaNarray=slim_handle_zeroalloc(sizeof(slim_tiny)*arrayLength);
	if(!info->fNaNarray){
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		slim_handle_free(info->farray);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	info->fbyteLength=arrayLength*sizeof(slim_tiny);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,SLIM_DOM712_IF_ArrayBuffer);
	
	if (TDOMObj_IsNil(obj))
	{
		slim_handle_unlock(hinfo);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	
	TDOMObj_SetWebGLObjectValue(engine_class,obj, hinfo);
	slim_handle_unlock(hinfo);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
}

void
DOMUtil_Method_NewArrayBufferView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}
void
DOMUtil_Method_NewInt8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_tiny typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Int8Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToTinyArray;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray;
			slim_handle hNaNarray;
			harray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!hNaNarray){
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}
void
DOMUtil_Method_NewUint8Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_byte typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Uint8Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToByteArray;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}
void
DOMUtil_Method_NewUint16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_half typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Uint16Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToHalfArray;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}
void
DOMUtil_Method_NewInt16Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_short typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Int16Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToShortArray;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}
void
DOMUtil_Method_NewInt32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{	
	typedef slim_int typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Int32Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToInt32Array;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}

void
DOMUtil_Method_NewUint32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_word typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Uint32Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*, slim_int)=String_ToWordArray;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray=slim_handle_alloc(cellSize*arrayLength);
		typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		(*strtonumbers)(message,name->fLength,array,arrayLength);
		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(harray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}

void
DOMUtil_Method_NewFloat32Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_float typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Float32Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*,typedArrayCell*, slim_int)=&String_ToFloat32ArrayCnstr;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray;
		typedArrayCell* array;
		slim_handle hNaNarray;
		typedArrayCell* NaNarray;
		harray=slim_handle_alloc(cellSize*arrayLength);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		array=(typedArrayCell*)slim_handle_lock(harray);
		hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!hNaNarray){
			slim_handle_unlock(harray);
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		NaNarray=(typedArrayCell*)slim_handle_lock(hNaNarray);
		(*strtonumbers)(message,name->fLength,array,NaNarray,arrayLength);

		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=hNaNarray;
		info->fmaxCount=arrayLength;
		slim_handle_unlock(hNaNarray);
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}

void
DOMUtil_Method_NewFloat64Array(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	typedef slim_double typedArrayCell;
	slim_int ifarraytype=SLIM_DOM712_IF_Float64Array;
	void (*strtonumbers)(unsigned char* ,int ,typedArrayCell*,typedArrayCell*, slim_int)=&String_ToFloat64Array;
 
	slim_int cellSize=sizeof(typedArrayCell);
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	slim_bool isArray=slim_false;
	
	unsigned char* message;
	slim_int arrayLength;
	TDOMString name;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	
	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			
	TDOMArgs_GetItemAfterToString(in_argv, 0,3, &v);
	if(jsFValue_GetCell(v))
	{	
		if(jsFValue_IsObject(v))
		{
			isArray=jsFValue_BelongsToArrayClass(v);
		}
	}

	name=TDOMArgs_ToString(in_engine,in_argv,0);
	if (!name) {
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		return;
	}
	message=TDOMString_Lock(name);

	arrayLength=String_Contains(message,name->fLength);
		
	if(isArray)
	{
		/*TypedArray([,,]) constructor*/
		slim_handle harray;
		typedArrayCell* array;
		slim_handle hNaNarray;
		typedArrayCell* NaNarray;
		harray=slim_handle_alloc(cellSize*arrayLength);
		if(!harray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		array=(typedArrayCell*)slim_handle_lock(harray);
		hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
		if(!hNaNarray){
			slim_handle_unlock(harray);
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		NaNarray=(typedArrayCell*)slim_handle_lock(hNaNarray);
		(*strtonumbers)(message,name->fLength,array,NaNarray,arrayLength);

		info->fbyteLength=cellSize*arrayLength;
		info->fcount=arrayLength;
		info->farray=harray;
		info->fNaNarray=hNaNarray;
		info->fmaxCount=arrayLength;
		slim_handle_unlock(harray);
	}
	else if (message[0]=='u')
	{
		/*TypedArray() constructor*/
		info->fbyteLength=0;
		info->fcount=0;
		info->fmaxCount=-1;
		info->farray=(slim_handle)slim_handle_alloc(cellSize);
		if(!info->farray){
			slim_handle_free(hinfo);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		info->fNaNarray=slim_handle_alloc(cellSize);
		if(!info->fNaNarray){
			slim_handle_free(hinfo);
			slim_handle_free(info->farray);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
	}
	else if(message[0]=='n')
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	else if (name->fLength>0 && String_ToInt(message,name->fLength,&arrayLength))
	{
		/*TypedArray(int count) constructor*/
		if(arrayLength<0)
		{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}
		else
		{	
			slim_int i=0;
			slim_handle harray=slim_handle_zeroalloc(cellSize*arrayLength);
			typedArrayCell* array=(typedArrayCell*)slim_handle_lock(harray);
			slim_handle hNaNarray=slim_handle_zeroalloc(cellSize*arrayLength);
			if(!harray){
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			if(!hNaNarray){
				slim_handle_unlock(harray);
				slim_handle_free(harray);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}

			info->fbyteLength=cellSize*arrayLength;
			info->fcount=arrayLength;
			info->fmaxCount=arrayLength;
			info->farray=harray;
			info->fNaNarray=hNaNarray;
			slim_handle_unlock(harray);
		}
	}
	else 
	{
		err = TDOMArgs_GetDOMObjAfterToString(in_argv, 0,3, &parameter_obj);
		
		if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength || byteOffset%cellSize)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				length=0;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TDOMString_Unlock(name);
				TDOMString_Delete(name);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*TypedArray(TypedArray) constructor*/
		else if (iftype==ifarraytype) 
		{
			slim_handle hsourceinfo,hdestarray;
			WebGLArrayInfo * sourcearrayinfo;
			typedArrayCell* destarray;
			slim_byte* sourcearray;
				
			hsourceinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			sourcearrayinfo=(WebGLArrayInfo*)slim_handle_lock(hsourceinfo);
			sourcearray=(slim_byte*)slim_handle_lock(sourcearrayinfo->farray);
				
			info->fbyteLength=sourcearrayinfo->fbyteLength;
			info->fcount=info->fbyteLength/cellSize;
			info->fmaxCount=info->fbyteLength/cellSize;
				
			hdestarray=slim_handle_alloc(info->fbyteLength);
			if(!hdestarray){
				slim_handle_unlock(hsourceinfo);
				slim_handle_unlock(sourcearrayinfo->farray);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			destarray=(typedArrayCell*)slim_handle_lock(hdestarray);
			slim_memcpy(destarray,sourcearray+sourcearrayinfo->fbyteOffset,info->fbyteLength);
			{
				slim_handle hNaNsrc=sourcearrayinfo->fNaNarray;
				slim_handle hNaNdst=slim_handle_alloc(info->fbyteLength);
				slim_byte* iNaNsrc=slim_handle_lock(hNaNsrc);
				typedArrayCell* iNaNdst=slim_handle_lock(hNaNdst);
				if(!hNaNdst){
					slim_handle_unlock(hsourceinfo);
					slim_handle_unlock(sourcearrayinfo->farray);
					slim_handle_unlock(hdestarray);
					slim_handle_unlock(hNaNsrc);
					slim_handle_unlock(hNaNdst);
					slim_handle_unlock(hinfo);
					slim_handle_free(hinfo);
					TScriptEngine_SetMemoryError(in_engine);
					return;
				}
				slim_memcpy(iNaNdst,iNaNsrc+sourcearrayinfo->fbyteOffset,info->fbyteLength);
				slim_handle_unlock(hNaNsrc);
				slim_handle_unlock(hNaNdst);
				info->fNaNarray=hNaNdst;

			}
			slim_handle_unlock(hdestarray);
			info->farray=hdestarray;
				
			slim_handle_unlock(sourcearrayinfo->farray);
			slim_handle_unlock(hsourceinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			return;
		}
	}
	}

	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);
}


void
DOMUtil_Method_NewDataView(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{

	slim_int ifarraytype=SLIM_DOM712_IF_DataView;
 
	slim_int cellSize=1;
	slim_int err;
	TDOMObj parameter_obj;	
	TDOMObj out_obj;
	slim_handle hinfo=slim_handle_alloc(sizeof(WebGLArrayInfo));
	WebGLArrayInfo *info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	TDOMBindClass *bind_class;
	slim_pix window_pix;

	if(!hinfo){
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	info->fcellSize=cellSize;
	info->farray=slim_nil;
	info->fbyteLength=0;
	info->fcount=0;
	info->fmaxCount=0;
	info->fbyteOffset=0;
	info->fBufferUseCnt=slim_true;
			

	err = TDOMArgs_GetDOMObj(in_argv, 0, &parameter_obj);
	
	if (!(err != SLIM_E_OK || !parameter_obj)) {
		slim_int offsetCount;
		slim_int iftype = TDOMObj_GetInterface(engine_class, parameter_obj);
			
		if (iftype==SLIM_DOM712_IF_ArrayBuffer) 
		{
			slim_int byteOffset,length;
			slim_handle harraybufferinfo=TDOMObj_GetWebGLObjectValue(engine_class,parameter_obj);
			WebGLArrayInfo*arraybufferinfo=(WebGLArrayInfo*)slim_handle_lock(harraybufferinfo);
			
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &byteOffset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				byteOffset=0;
			}
			if(byteOffset<0 || byteOffset>=arraybufferinfo->fbyteLength)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			if (TDOMArgs_Length(in_argv)==3)
			{	
				if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &length)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
					length=0;
				}
			}
			else
			{
				length=arraybufferinfo->fbyteLength;
			}
			if(byteOffset%(cellSize))
			{
				offsetCount=byteOffset/(cellSize)+1;
			}
			else
			{
				offsetCount=byteOffset/(cellSize);
			}
			if((arraybufferinfo->fbyteLength-byteOffset)%cellSize && length==0)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_SetReturn_void(in_engine);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			else if(length==0)
			{
				length=(arraybufferinfo->fbyteLength-byteOffset)/cellSize;
			}
			if(length*cellSize > arraybufferinfo->fbyteLength-byteOffset)
			{
				slim_handle_unlock(harraybufferinfo);
				slim_handle_unlock(hinfo);
				slim_handle_free(hinfo);
				TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
				return;
			}
			info->fBufferUseCnt=slim_false;
			info->farray=arraybufferinfo->farray;
			info->fNaNarray=arraybufferinfo->fNaNarray;
			

			info->fcount=length;
			info->fmaxCount=length;
			info->fbyteOffset=byteOffset;
			info->fbyteLength=arraybufferinfo->fbyteLength-byteOffset;
			slim_handle_unlock(harraybufferinfo);
		}
		/*if there is wrong obj parameter*/
		else{
			slim_handle_unlock(hinfo);
			slim_handle_free(hinfo);
			TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
	}
	else
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_ThrowException(in_engine,SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	
		
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);	
	out_obj=TDOMBind_CreateTypedArraysObj(bind_class, in_engine, window_pix, hinfo, slim_nil,ifarraytype);
	if (TDOMObj_IsNil(out_obj))
	{
		slim_handle_unlock(hinfo);
		slim_handle_free(hinfo);
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TDOMObj_SetWebGLObjectValue(engine_class,out_obj, hinfo);
	slim_handle_unlock(hinfo);
	out_obj->fClass->fID=SLIM_OBJCLASS_DOM_TYPEDARRAY;
	TScriptEngine_SetReturn_obj(in_engine, out_obj);

}
void
DOMUtil_TypedArray_Destructor(TDOMBindTypedArraysObjEntry *self, TDOMBind *in_bind)
{
	slim_handle hinfo;
	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);
 	hinfo=(slim_handle)self->fUserData;
 	if(hinfo)
 	{
 		WebGLArrayInfo* info=(WebGLArrayInfo*)slim_handle_lock(hinfo);
 
 		if(info->farray && info->fBufferUseCnt)
		{
			slim_handle_free(info->farray);
		}
 
 		info->fBufferUseCnt=slim_false;
 		info->farray=slim_nil;
 		
 		slim_handle_unlock(hinfo);
 		slim_handle_free(hinfo);
	}	
}


static slim_char *
TDOMTypedArray_NameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("TypedArray");
}

static void
DOMBind_TypedArrayClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_TYPEDARRAY;
	in_class->fNameProc = TDOMTypedArray_NameProc;
	in_class->fGCMark = slim_nil;
	in_class->fFinalize = slim_nil;
	in_class->fJSClass = in_engine_class;
}
void
DOMBind_TypedArrays_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class)
{
	DOMBind_TypedArrayClass_Init(&in_class->fDOMInt8ArrayClass, in_engine_class);
}

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
#endif
