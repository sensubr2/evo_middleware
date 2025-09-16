
%header 
#ifdef SWIGPYTHON
%{
SWIGEXPORT 
#if PY_VERSION_HEX >= 0x03000000
  PyObject*
#else
  void
#endif
SWIG_init(void);
%}
#endif

%include "carrays.i"
%array_class(unsigned int, uintArray);

// same as cstring_output_withsize, but size comes before buffer pointer.
%define output_withsize_reverse(SIZE, TYPEMAP)   
                      
%typemap(in,noblock=1,fragment=SWIG_AsVal_frag(size_t)) (SIZE, TYPEMAP) (int res, size_t n, char *buff = 0, 
$*1_ltype size) {    
  res = SWIG_AsVal(size_t)($input, &n);
  if (!SWIG_IsOK(res)) {
    %argument_fail(res, "(SIZE, TYPEMAP)", $symname, $argnum);
  }
  buff= %new_array(n+1, char);
  $2 = %static_cast(buff, $2_ltype);
  size = %numeric_cast(n,$*1_ltype);
  $1 = &size;
}       
%typemap(freearg,noblock=1,match="in")(SIZE, TYPEMAP) {
  if (buff$argnum) %delete_array(buff$argnum);
} 
%typemap(argout,noblock=1) (SIZE, TYPEMAP) { 
  %append_output(SWIG_FromCharPtrAndSize((const char*)$2,*$1));
}
%enddef
%define output_withsize(TYPEMAP, SIZE)   
                      
%typemap(in,noblock=1,fragment=SWIG_AsVal_frag(size_t)) (TYPEMAP, SIZE) (int res, size_t n, char *buff = 0, $*2_ltype size) {    
  res = SWIG_AsVal(size_t)($input, &n);
  if (!SWIG_IsOK(res)) {
    %argument_fail(res, "(TYPEMAP, SIZE)", $symname, $argnum);
  }
  buff= %new_array(n+1, char);
  $1 = %static_cast(buff, $1_ltype);
  size = %numeric_cast(n,$*2_ltype);
  $2 = &size;
}       
%typemap(freearg,noblock=1,match="in")(TYPEMAP, SIZE) {
  if (buff$argnum) %delete_array(buff$argnum);
} 
%typemap(argout,noblock=1) (TYPEMAP, SIZE) { 
  %append_output(SWIG_FromCharPtrAndSize((const char*)$1,*$2));
}
%enddef

%typemap (in,numinputs=0) void** (void *temp)
{
    $1 = &temp;
}

%typemap (argout,noblock=1) void**
{   
    %append_output(PyCObject_FromVoidPtr((void*)*$1, NULL));
}

%typemap (in) void*
{
    if (PyCObject_Check($input))
    {
        $1 = PyCObject_AsVoidPtr($input);
    }
}

// function to get output parameter as point, need to know the SWIGTYPE expected
%define output_pointer_arg(TYPEMAP, PTRTYPE)
%typemap(in, noblock=1, numinputs=0) TYPEMAP ($*1_ltype temp, int res = SWIG_NEWOBJ){
    $1 = &temp;
}

%typemap(argout, noblock=1) (TYPEMAP){
	if (SWIG_IsTmpObj(res$argnum)) {
		%append_output(SWIG_From_unsigned_SS_int((unsigned int)(temp$argnum)));
	} else {
		int new_flags = SWIG_IsNewObj(res$argnum) ? (SWIG_POINTER_DISOWN | %newpointer_flags) : %newpointer_flags;
		%append_output(SWIG_NewPointerObj((void*)(temp$argnum), PTRTYPE, new_flags));
	}
}
%enddef

/* define for uint8_t output */
%define uint8_bounded_output(TYPEMAP,MAX)
%typemap(in,noblock=1,numinputs=0) TYPEMAP (char temp[MAX+1])  {
  $1 = ($1_ltype) temp;
}
%typemap(freearg,match="in") TYPEMAP "";
%typemap(argout,noblock=1) TYPEMAP {
  $1[MAX] = 0;
  %append_output(SWIG_FromCharPtr((char*)$1));
}
%enddef

/* a hack for things like " #define XSTATUS_OK ((XSTATUS)0) "
that isn't supported by swig */
%define REDEFINE(name)
	#undef name;
	%constant unsigned int name = name; 
%enddef
/* a hack for things like " #define MSL_SRV_QOS_ANY_IP "0" "
that isn't supported by swig */
%define REDEFINE_STRING(name)
	#undef name;
	%constant char * name = name; 
%enddef

/* trick for creating stringfy dicts for enums and other defines */
%define STRINGIFY(prefix)
%pythoncode %{
Stringify##prefix = {}
for key, val in locals().items(): 
    if key.startswith('prefix'):
        Stringify##prefix##[val] = key
%}
%enddef

%define CALL_LOGGER(t)
%pythoncode %{

# monkey patching
import time
import pprint
call_log = []

def ret_value_decorator(fn):
    fname = "%s.%s" % (__name__, fn.__name__)
    def new(*args, **kargs):
        t = time.time()
        ret = fn(*args, **kargs)
        took = time.time() - t
        ret_str = pprint.pformat(ret)
        print "[ Called: %s ret:%s took: %.6f sec ]" %(fname, ret_str, took)
        call_log.append( (fname, ret, took, t) )
        return ret
    return new
    
for k, v in locals().items() :
    if hasattr(v, '__call__') and not 'decorator' in k:
        locals()[k] = ret_value_decorator(v)

def resetLogging():
    call_log = []

%}
%enddef
