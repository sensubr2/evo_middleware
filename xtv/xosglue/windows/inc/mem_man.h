#ifndef H_MEM_MAN
#define H_MEM_MAN


typedef struct {
	int a1;
	int sz;
	int a2;
}MM_TOP;

typedef struct {
	int a1;
	int a2;
}MM_BOTTOM;


#ifdef __cplusplus
extern "C" {
#endif

void *core_malloc(int sz);
void *sim_malloc(int sz);

void core_free(void *bl);
void sim_free(void *bl);

#ifdef __cplusplus
}
#endif

#endif
