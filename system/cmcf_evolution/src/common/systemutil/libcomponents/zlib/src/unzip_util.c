/*
   miniunz.c
   Version 1.01e, February 12th, 2005

   Copyright (C) 1998-2005 Gilles Vollant
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../inc/zlib.h"
#include "../inc/unzip.h"
#include "inc/iofusion.h"


#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#define WRITEBUFFERSIZE (8192)

int mymkdir(dirname)
    const char* dirname;
{
    int ret=0;
#ifdef WIN32
    ret = mkdir(dirname);
#else
#ifdef unix
    ret = mkdir (dirname,0775);
#endif
#endif
    return ret;
}

int makedir (newdir)
    char *newdir;
{
  char *buffer ;
  char *p;
  int  len = (int)strlen(newdir);

  if (len <= 0)
    return 0;

  buffer = (char*)malloc(len+1);
  strcpy(buffer,newdir);

  if (buffer[len-1] == '/') {
    buffer[len-1] = '\0';
  }
  if (mymkdir(buffer) == 0)
    {
      free(buffer);
      return 1;
    }

  p = buffer+1;
  while (1)
    {
      char hold;

      while(*p && *p != '\\' && *p != '/')
        p++;
      hold = *p;
      *p = 0;
      if ((mymkdir(buffer) == -1) && (errno == ENOENT))
        {
          free(buffer);
          return 0;
        }
      if (hold == 0)
        break;
      *p++ = hold;
    }
  free(buffer);
  return 1;
}


int do_extract_currentfile(uf,popt_extract_without_path,popt_overwrite,password,dirname)
    unzFile uf;
    const int* popt_extract_without_path;
    int* popt_overwrite;
    const char* password;
    const char* dirname;
{
    char filename_inzip[256];
    char abs_dir[256];
    char* filename_withoutpath;
    char* p;
    int err=UNZ_OK;
    voidpf fout=NULL;
    void* buf;
    uInt size_buf;

    unz_file_info file_info;
    uLong ratio=0;
    err = unzGetCurrentFileInfo(uf,&file_info,filename_inzip,sizeof(filename_inzip),NULL,0,NULL,0);

    if (err!=UNZ_OK)
    {
        return err;
    }

    size_buf = WRITEBUFFERSIZE;
    buf = (void*)malloc(size_buf);
    if (buf==NULL)
    {
        return UNZ_INTERNALERROR;
    }

    p = filename_withoutpath = filename_inzip;
    while ((*p) != '\0')
    {
        if (((*p)=='/') || ((*p)=='\\'))
            filename_withoutpath = p+1;
        p++;
    }

    if ((*filename_withoutpath)=='\0')
    {

        if ((*popt_extract_without_path)==0)
        {
            sprintf(abs_dir,"%s%s%s",dirname,"/",filename_inzip);
            mymkdir(&abs_dir[0]);
        }
    }
    else
    {
        char write_filename_withpath[256];
        char* write_filename;
        int skip=0;

        if ((*popt_extract_without_path)==0)
            write_filename = filename_inzip;
        else
            write_filename = filename_withoutpath;

        if (dirname!=NULL)
        {
            strcpy(&write_filename_withpath[0],dirname);
            strcat(&write_filename_withpath[0],"/");
            if ((*popt_extract_without_path)==0)
                strcat(&write_filename_withpath[0],filename_inzip);
            else
            {
                strcat(&write_filename_withpath[0],filename_withoutpath);
            }
            write_filename = write_filename_withpath;
        }

        err = unzOpenCurrentFilePassword(uf,password);

        if ((skip==0) && (err==UNZ_OK))
        {
            fout=fusion_open_file_func(NULL,write_filename,ZLIB_FILEFUNC_MODE_WRITE | ZLIB_FILEFUNC_MODE_CREATE);

            /* some zipfile don't contain directory alone before file */
            if ((fout==NULL) && ((*popt_extract_without_path)==0) &&
                                (filename_withoutpath!=(char*)filename_inzip))
            {
                char c=*(filename_withoutpath-1);
                *(filename_withoutpath-1)='\0';

				sprintf(abs_dir,"%s%s%s",dirname,"/",filename_inzip);
                makedir(abs_dir);
                *(filename_withoutpath-1)=c;
                fout=fusion_open_file_func(NULL,write_filename,ZLIB_FILEFUNC_MODE_WRITE | ZLIB_FILEFUNC_MODE_CREATE);
            }
        }

        if (fout!=NULL)
        {
            do
            {
                err = unzReadCurrentFile(uf,buf,size_buf);
                if (err<0)
                {
                    break;
                }
                if (err>0)
                {
                    if (fusion_write_file_func(NULL, fout, buf, err)!=err)
                    {
                        err=UNZ_ERRNO;
                        break;
                    }
                }
            }
            while (err>0);
            if (fout){

                    fusion_sync_file_func(NULL,fout);
                    fusion_close_file_func(NULL, fout);
            }
        }

        if (err==UNZ_OK)
        {
            err = unzCloseCurrentFile (uf);

        }
        else
            unzCloseCurrentFile(uf); /* don't lose the error */
    }

    free(buf);

    return err;
}


int do_extract(uf,opt_extract_without_path,opt_overwrite,password,dirname)
    unzFile uf;
    int opt_extract_without_path;
    int opt_overwrite;
    const char* password;
    const char* dirname;
{
    uLong i;
    unz_global_info gi;
    int err;

    err = unzGetGlobalInfo (uf,&gi);


    for ( i=1; i <= gi.number_entry; i++ )
    {
        if (do_extract_currentfile(uf,&opt_extract_without_path,
                                      &opt_overwrite,
                                      password,dirname) != UNZ_OK)
        {
            break;
        }

        err = unzGoToNextFile(uf);

        if ( err != UNZ_OK )
        {
            break;
        }
    }

    return 0;
}


int unzip_directory(char* path_name, char* file_name)
{
    return unzip_directory_to(path_name, file_name, path_name);
}

/*Added this functionality to extract zip files into specified path*/
int unzip_directory_to(char* path_name, char* file_name, char *dest_path)
{
    const char *password = NULL;
    unzFile uf = NULL;
    int opt_overwrite=1;
    int opt_do_extract_withoutpath=0;
    int rv = 1;
    char absolute_file_name[256] = "\0";

    if ( ( path_name == NULL ) || ( file_name == NULL ) || ( dest_path == NULL ))
    {
        return 1;
    }

    sprintf(absolute_file_name,"%s%s%s",path_name,"/",file_name);

    uf = unzOpen(absolute_file_name);

    if ( uf == NULL )
    {
        return 1;
    }

    rv = do_extract(uf,opt_do_extract_withoutpath,opt_overwrite,password,dest_path);

    unzClose(uf);

    return rv;
}

