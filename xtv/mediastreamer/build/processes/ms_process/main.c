#include <stdio.h>
#include "dunash_rpc_target.h"    
#include "ms_dunash_actives.gen.h"

int main(int argc, char *argv[])   
{   
    char *port = "7563";
    if (argc == 2) {
	port = argv[1];
    } else if (argc > 2) {   
	printf("usage: %s [port]\n", argv[0]);
	return -1;
    } 
    printf("using port %s with dunash. argv[0]=%s\n",port,argv[0]);
    DUNASH_RPC_TARGET_init(port, ms_dunash_rpc_handler);
    DUNASH_RPC_TARGET_wait_server();
    ms_dunash_rpc_term_actives_threads(); 
    return 0;
}

