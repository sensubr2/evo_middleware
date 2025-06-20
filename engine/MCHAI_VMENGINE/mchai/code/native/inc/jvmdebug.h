#ifndef __JVMDEBUG_H__
#define __JVMDEBUG_H__

void init_JDWP(void);

typedef void tProcessJDWPPacket(char* buffer, int len);
#ifdef _WIN32
void setEmulatorProcessPacket(tProcessJDWPPacket* pProcessJDWPPacket);
#endif
void setProcessPacket(tProcessJDWPPacket* pProcessJDWPPacket);

unsigned char GetHaltOpcode(FDMethod *methp, jlocation location);

void ReachedSingleStepPosition(VM_Thread *thr, FDMethod *methp, jlocation location);
unsigned char ReachedBreakPosition(VM_Thread *thr, FDMethod *methp, jlocation location);
void FramePop(VM_Thread *thr, FDMethod *methp);
void MethodEntry(VM_Thread *thr, FDMethod *methp);
void MethodExit(VM_Thread *thr, FDMethod *methp);
void FieldAccess(VM_Thread *thr, FDMethod *methp, jlocation location, jobject object, FDField* field);
void FieldModified(VM_Thread *thr, FDMethod *methp, jlocation location, jobject object, FDField* field, jvalue new_value);
void Exception(VM_Thread *thr, FDMethod *methp, jlocation location, jobject exception, FDMethod *catch_methp, jlocation catch_location);
void ExceptionCatch(VM_Thread *thr, FDMethod *methp, jlocation location, jobject exception);
void UserDefinedEvent(jobject object, jint key);
void ThreadEnd(VM_Thread *thr);
void ThreadStart(VM_Thread *thr);
void ClassLoad(VM_Thread *thr, Class *cls);
void ClassUnload(VM_Thread *thr, Class *cls);
void ClassPrepare(VM_Thread *thr, Class *cls);
void VMDeath(void);
void VMInit(void);

int isJDWPConnected(void);

void LogException(jclass clazz, unsigned int* data, int len);


#endif
