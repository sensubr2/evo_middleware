#ifndef H_PORTWIN
#define H_PORTWIN

typedef struct {
	HANDLE proc;
	DWORD proc_id;
	HANDLE *queue_handle;
	void *queue;
	int queue_size;
	int queue_item_size;
	int queue_head;
	int queue_tail;

	char proc_name[1];
}PORTPROCESS;







#endif

