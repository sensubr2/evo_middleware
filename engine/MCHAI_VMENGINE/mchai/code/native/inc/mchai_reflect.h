#ifndef _MCHAI_REFLECT_H_
#define _MCHAI_REFLECT_H_

#define ENG_REFLECT_METHOD_INVOKE_NOT_CALLED    (0x00)
#define ENG_REFLECT_METHOD_INVOKE_CALLING (0x01)
#define ENG_REFLECT_METHOD_INVOKE_CALLED  (0x02)

#define STR_ENGINE_METHOD_NAME_INVOKE           "invoke"
#define STR_ENGINE_METHOD_INVOKE_SIG            "(Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;"
#define STR_ENGINE_METHOD_INVOKE_OWNER_CLASS    "java/lang/reflect/Method"

#define ENGINE_METHOD_NAME_INVOKE_HASH           (0xC4145678) /* Hash value of STR_ENGINE_METHOD_NAME_INVOKE */
#define ENGINE_METHOD_INVOKE_SIG_HASH            (0xBD98729E) /* Hash value of STR_ENGINE_METHOD_INVOKE_SIG */
#define ENGINE_METHOD_INVOKE_OWNER_CLASS_HASH    (0xB30F12AF) /* Hash value of STR_ENGINE_METHOD_INVOKE_OWNER_CLASS */

#define IS_ENGINE_METHOD_INVOKE(m) ((m->name_hash == ENGINE_METHOD_NAME_INVOKE_HASH) && \
                                        (m->sig_hash == ENGINE_METHOD_INVOKE_SIG_HASH) && \
                                        (m->owner_cls_hash == ENGINE_METHOD_INVOKE_OWNER_CLASS_HASH))

#ifdef FEATURE_JAVA_REFLECTION
ObjRef mchai_reflect_GetObjectFromReturnParameter(void *env, jlong *data);

int mchai_reflect_ReflectionStack_Push(jobject baseMethodObject);

int mchai_reflect_IsCalledMethodInReflectionQueue(FDMethod *methp);

void Java_java_lang_reflect_Method_natInvoke(void *env, jobject thisObj, jobject obj, jobjectArray objArr, jlong *tempreturn);

void mchai_reflect_SetReturnType(i32 return_type);

void mchai_reflect_init_primitive_clsid(Globals *gp);

void java_lang_reflect_shutdown (void);
#endif /* FEATURE_JAVA_REFLECTION */

#endif
