#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <limits.h>

#include "hotplug_handler.h"

#ifndef PATH_MAX  
#define PATH_MAX 255
#endif
#define PATH_MAX_SIZE_1K (1*1024)
#define PATH_MAX_SIZE_4K (4*1024)
#define MAX_SYMLINKS 32

#define HOTPLUG_MAX_DEVPATH_LENGTH  256
int hotplug_get_realpath (const char *src, char * const new_path, char * const backup_path, int path_max_size);

/**
 **********************************************************************
 *
 * @brief It has the implementation of realpath(please see man -a realpath)
 * It resolves the symbolic links in a path and returns resolved path.
 *
 * @param[in] path to be resolved
 * @param[out] resolved path
 * 
 * @return NULL on fail/pointer to resolved path on success.
 *
 ********************************************************************** 
*/
void* hotplug_realpath(const char *src, char *rpath)
{
    char *new_path, *backup_path;
	int path_max_len = PATH_MAX_SIZE_1K;
    HOTPLUGH_ENTER();

	
    new_path = malloc(path_max_len);
    if(new_path == NULL)
    {
        HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",path_max_len,errno));
        return NULL;
    }
    memset(new_path, 0, path_max_len);
    backup_path = malloc(path_max_len);
    if(backup_path == NULL)
    {
        HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",path_max_len,errno));
        free(new_path);
        return NULL;
    }
    memset(backup_path, 0, path_max_len);
	new_path[path_max_len - 1]='\0';
	
    if(hotplug_get_realpath(src,new_path,backup_path,path_max_len) < 0)
    {
        if(errno == ENAMETOOLONG)
        {
            HOTPLUGH_INFO(("hotplug_get_realpath with 1K path_max_size failed, trying with 4K.\n"));
            
            free(new_path);
            free(backup_path);
    
			new_path = NULL;
			backup_path = NULL;
			path_max_len = PATH_MAX_SIZE_4K;
            new_path = malloc(path_max_len);
            if(new_path == NULL)
            {
                HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",path_max_len,errno));
                return NULL;
            }
        	memset(new_path, 0, path_max_len);
            backup_path = malloc(path_max_len);
            if(backup_path == NULL)
            {
                HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",path_max_len,errno));
                free(new_path);
                return NULL;
            }
        	memset(backup_path, 0, path_max_len);
            if(hotplug_get_realpath(src,new_path,backup_path,path_max_len) < 0)
            {
                HOTPLUGH_INFO(("hotplug_get_realpath with 4K path_max_size also failed, \n"));
                free(new_path);
                free(backup_path);
                return NULL;
    
            }
			new_path[path_max_len - 1]='\0';
        }
        else
        {
            HOTPLUGH_INFO(("hotplug_get_realpath with 1K path_max_size failed, errno:%d.\n",errno));
        
            free(new_path);
            free(backup_path);
            return NULL;
        }
    }
    if(NULL == rpath)
    {
	new_path[path_max_len - 1]='\0';  
	rpath = malloc(strlen(new_path)+1);
	if(NULL == rpath)
	{
		HOTPLUGH_INFO(("malloc(%d) failed, errno:%d",strlen(new_path)+1,errno));
		free(new_path);
		free(backup_path); /*Don't have ENOMEM errno for realpath()*/
		return NULL;
	}
	memset(rpath,0,strlen(new_path)+1);
    	strncpy(rpath,new_path,strlen(new_path));
    }
    else
    {
    	/*Please see man realpath. It says user has to allocate MAX_PATH or NULL */
    	strncpy(rpath,new_path,PATH_MAX);
    }

    free(new_path);
    free(backup_path);
    return rpath;
}



/**
 **********************************************************************
 *
 * @brief This function resolves all symbloc links recursively, resolves consecutive slash
 * sequence, dot sequence, dot-dot sequences and returns resolved path.
 *
 * @param[in] path to be resolved
 * @param[out] resolved path
 * 
 * @return -1/0 on fail/success
 *
 **********************************************************************
 */

int hotplug_get_realpath (const char *src, char * const new_path, char * const backup_path, int path_max_size)
{
    char *rl; /*symbolic link content*/
    char *p ,*q;
    int ret;
    struct stat buf;
    int consec_slash_count,dot,dot_dot;
    char *getcwd_buf;
    int symlink_count = 0;

    HOTPLUGH_ENTER();

    p = new_path;
    strncpy(new_path,src,path_max_size);

    rl = malloc(path_max_size);
    if(rl == NULL)
    {
        HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",path_max_size,errno));
        return -1;
    }
    memset(rl,0,path_max_size);
    /*Convert relative path to absolute*/
    if(*p != '/')
    {
        getcwd_buf = malloc(HOTPLUG_MAX_DEVPATH_LENGTH);
        if(getcwd_buf==NULL)
        {
            HOTPLUGH_INFO(("malloc(%d) failed, errno:%d\n",HOTPLUG_MAX_DEVPATH_LENGTH,errno));
            free(rl);
            return -1;
        }
        if(NULL == getcwd(getcwd_buf, HOTPLUG_MAX_DEVPATH_LENGTH))
        {
            HOTPLUGH_INFO(("getcwd failed, errno:%d\n",errno));
            free(getcwd_buf);
            free(rl);
            return -1;
        }
        memset(backup_path,0,path_max_size);
        hotplug_strncpy(backup_path,getcwd_buf,path_max_size-1);
		backup_path[path_max_size - 1]='\0';
        hotplug_strncat(backup_path,"/",path_max_size-1); /*As input path doesn't start with "/"*/
		backup_path[path_max_size - 1]='\0';
        strncat(backup_path,new_path,path_max_size-1); /*Append the input path*/
		backup_path[path_max_size - 1]='\0';
        free(getcwd_buf);
        memset(new_path,0,path_max_size);
        strncpy(new_path,backup_path,path_max_size-1);
		new_path[path_max_size - 1]='\0';
    }

    while(1)
    {

        if(*p == '\0'){
            break;
		}

        /*Resolve consecutive slashes*/
        consec_slash_count = 0;
        q=p;
        while(*p == '/')
        {
            consec_slash_count++;
            p++;
        }
        if(consec_slash_count>1)
        {
            memset(backup_path,0,path_max_size);
            q++; *q='\0';
            strncpy(backup_path,new_path,path_max_size-1);
			backup_path[path_max_size - 1]='\0';
            strncat(backup_path,p,path_max_size-1);
			backup_path[path_max_size - 1]='\0';
            memset(new_path,0,path_max_size);
            strncpy(new_path,backup_path,path_max_size-1);
			new_path[path_max_size - 1]='\0';
            p=new_path;
            continue;
        }

        /*Resolve dots and dot-dots*/
        dot = dot_dot = 0;
        while(*p == '.')
        {
            if(*(p+1) == '/' || *(p+1) == '\0')
            {
                p++;
                dot++;
                while(*p == '/') {p++;}
            }
            else if(*(p+1) == '.')
            {
                p++;
                if(*(p+1) == '\0' || *(p+1)  == '/')
                {
                    p++;
                    dot_dot++;
                    while(*p == '/') {p++;}
                }
                else
                {
                    p--;
                    break; /* ..x */
                }
            }
            else
            {
                break; /* .x */
            }
            
        }
        if(dot || dot_dot)
        {
            if(dot_dot) {dot_dot++; }

            while(dot_dot>0)
            {
                while(*q != '/'){ q--;}

                dot_dot--;

                if(dot_dot>0) {
                    q--;
				}
                else{
                    q++;
				}
            }

            memset(backup_path,0,path_max_size);
            *q='\0';
            strncpy(backup_path,new_path,path_max_size-1);
			backup_path[path_max_size - 1]='\0';
            strncat(backup_path,p,path_max_size-1);
			backup_path[path_max_size - 1]='\0';
            memset(new_path,0,path_max_size);
            strncpy(new_path,backup_path,path_max_size-1);
			new_path[path_max_size - 1]='\0';
            p=new_path;
            continue;
        }

        /*Resolve symbolic links*/
        while(*p != '/') 
        {
            p++;
            if(*p == '\0'){ break;} /*reached end*/
        }

        if(*p == '/' || *p == '\0')
        {
            q=p;
            if(*p != '\0'){
                p++;
			}
            *q = '\0';
            
            memset(&buf,0,sizeof(struct stat));

			new_path[path_max_size]='\0';
            ret = lstat(new_path,&buf);
            if(ret<0)
            {
                HOTPLUGH_INFO(("stat(%s) failed, errno:%d\n",new_path,errno));
                free(rl);
                return -1;
            }

            if(S_ISLNK(buf.st_mode))
            {
		symlink_count++;
		/*Avoid endless loops*/
		if (MAX_SYMLINKS <= symlink_count)
		{
			errno = ELOOP;
			return -1;
		}

                memset(rl,0,path_max_size);
                ret = readlink(new_path,rl,path_max_size);
                if(ret<0)
                {
                    HOTPLUGH_INFO(("readlink (%s) failed, errno: %d\n",new_path,errno));
                    free(rl);
                    return -1;
                }
                
                while(*q != '/')
                {
                    if(*q == new_path[0]) {break;}
                    q--;
                }
                if(*q == '/') {q++;}
                *q='\0';

                memset(backup_path,0,path_max_size);
                hotplug_strncpy(backup_path,new_path,path_max_size-1);
				backup_path[path_max_size - 1]='\0';
                hotplug_strncat(backup_path,rl,path_max_size-1);
				backup_path[path_max_size - 1]='\0';
                if(*(rl+strlen(rl)-1) != '/')
                {
                    hotplug_strncat(backup_path,"/",path_max_size);
                }
                hotplug_strncat(backup_path,p,path_max_size-1);
				backup_path[path_max_size - 1]='\0';
                memset(new_path,0,path_max_size);
                strncpy(new_path,backup_path,path_max_size-1);
				new_path[path_max_size - 1]='\0';
                memset(backup_path,0,path_max_size);
                p = new_path;

            }
            else /* try next */
            {
                if(*p != '\0'){
                    *q='/'; 
				}

            }
        }
    }
    free(rl);
	return 0;
}



