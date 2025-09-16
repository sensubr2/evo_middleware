#include <stdlib.h> /* for strtol */
#include <string.h> /* for strstr */
#include <ctype.h>  /* for isspace() */
#include <stdio.h>  /* for sprintf() */
#include "ms_xdebug.h"
#include "xtvfsapi.h"
#include "videodecoder.h"
#include "audiodecoder.h"
#include "pmt.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_SMP_STUB_PMT_FILE_ID, "pmt");

/* definitions */
typedef struct
{
    int 	 cdi_def;    /* CDI definition of encoded format */
    char 	*string_rep; /* string representation of CDI definition */
} CDI_DEF_TO_STRING;


/* private function declarations */
static char *GetVal(_in_  const char 	 *str,
		    _in_  const char 	 *var,
		    _out_ int  		 *p_val_len);
static char *SkipWhitespace(_in_ char *string_begin);
static const char *VideoEncodedFormatToString(int video_encoded_format);
static int VideoEncodedFormatFromString(const char *video_encoded_format,
					int len);
static const char *AudioEncodedFormatToString(int audio_encoded_format);
static int AudioEncodedFormatFromString(const char *audio_encoded_format,
					int len);
static const char *GetStringRepFromCdiDef(CDI_DEF_TO_STRING 	*p_array,
				   int 			 array_len,
				   int 			 cdi_def);
static int CdiDefFromStringRep(CDI_DEF_TO_STRING 	*p_array,
			int 			 array_len,
			const char 		*string_def,
			int 			 string_len);
static char *pmt_strrchr(const char *s, int c);

/* static variables */
static CDI_DEF_TO_STRING VideoEncodedFormats[] =
{
    {VIDEO_DECODER_ENCODED_FORMAT_MPEG1,     "mpeg1"},
    {VIDEO_DECODER_ENCODED_FORMAT_MPEG2,     "mpeg2"},
    {VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC, "mpeg4_avc"},
    {VIDEO_DECODER_ENCODED_FORMAT_YUV422,    "yuv422"},
    {VIDEO_DECODER_ENCODED_FORMAT_YUV420,    "yuv420"},
    {VIDEO_DECODER_ENCODED_FORMAT_VC1, "vc1"}
};

static CDI_DEF_TO_STRING AudioEncodedFormats[] =
{
    {AUDIO_DECODER_ENCODED_MPEG, "mpeg"},
    {AUDIO_DECODER_ENCODED_MPEG_LAYER3, "mpeg_layer3"},
    {AUDIO_DECODER_ENCODED_PCM, "pcm"},
    {AUDIO_DECODER_ENCODED_AC3, "ac3"},
    {AUDIO_DECODER_ENCODED_DTS, "dts"},
    {AUDIO_DECODER_ENCODED_MPEG2_AAC, "mpeg2_aac"},
    {AUDIO_DECODER_ENCODED_MPEG4_AAC, "mpeg4_aac"},
};


/* function implementations */
char *PMT_Serialize(const TEST_PMT_DATA *p_pmt, char *pmt_string)
{
    XDEBUG_DEFINE_FUNC_INFO("PMT_Serialize");

    sprintf(pmt_string, "v_tpid=(%d), v_type=(%s), a_tpid=(%d),"
	    " a_type=(%s),  c_tpid=(%d)",
	    p_pmt->v_tpid,
	    VideoEncodedFormatToString(p_pmt->video_type),
	    p_pmt->a_tpid,
	    AudioEncodedFormatToString(p_pmt->audio_type),
	    p_pmt->c_tpid);

    XDEBUG_TRACE1_1("pmt string = \"%s\"", pmt_string);
    
    return pmt_string;
}


TEST_PMT_DATA *PMT_Deserialize(const char         *pmt_str,
			       TEST_PMT_DATA 	*p_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("PMT_Deserialize");
    
    char  	*val;
    int   	 val_len;  
    char  	*p_temp;   
    
    /* read video pid */
    val = GetVal(pmt_str, "v_tpid", &val_len);
    XERR_AB(val != NULL);
    p_pmt->v_tpid = (int)strtol(val, &p_temp, 10);
    XERR_AB(p_temp == val + val_len); /* assert that it was a number */

    /* read video type */
    val = GetVal(pmt_str, "v_type", &val_len);
    XERR_AB(val != NULL);
    p_pmt->video_type = VideoEncodedFormatFromString(val, val_len);
    XERR_AB(p_pmt->video_type != 0); /* assert that it is valid */

    /* read audio pid */
    val = GetVal(pmt_str, "a_tpid", &val_len);
    XERR_AB(val != NULL);
    p_pmt->a_tpid = (int)strtol(val, &p_temp, 10);
    XERR_AB(p_temp == val + val_len); /* assert that it was a number */

    /* read audio type */
    val = GetVal(pmt_str, "a_type", &val_len);
    XERR_AB(val != NULL);
    p_pmt->audio_type = AudioEncodedFormatFromString(val, val_len);
    XERR_AB(p_pmt->audio_type != 0); /* assert that it is valid */

    /* read ca pid */
    val = GetVal(pmt_str, "c_tpid", &val_len);
    XERR_AB(val != NULL);
    p_pmt->c_tpid = (int)strtol(val, &p_temp, 10);
    XERR_AB(p_temp == val + val_len); /* assert that it was a number */   

XDEBUG_EXIT_POINT:
    if (val != NULL)
    {
	return p_pmt;
    }
    return NULL;
}	

static char *GetVal(_in_  const char 	 *str,
		  _in_  const char 	 *var,
		  _out_ int  		 *p_val_len)
{
    XDEBUG_DEFINE_FUNC_INFO("GetVal");
    
    char 	*temp;
    char        *p_val = NULL;
    char 	 assign_char 	 = '=';
    char 	 val_open_quote  = '(';
    char 	 val_close_quote = ')';
    
    temp = strstr(str, var); /* search for var in string */
    if (temp != NULL)
    {
	p_val = temp+strlen(var);
	p_val = SkipWhitespace(p_val); /* get to assignment operator */
	if (*p_val != assign_char)
	{
	    XDEBUG_ERR1_2("missing assignment char `%c' after variable %s",
		   assign_char, var);
	    XERR_RAISE(p_val, NULL);
	}
    
	p_val = SkipWhitespace(p_val+1);  /* get to quote character */
	if (*p_val != val_open_quote)
	{
	    XDEBUG_ERR1_2("missing opening quote `%c' before value of %s",
		   val_open_quote, var);
	    XERR_RAISE(p_val, NULL);
	}
	(p_val)++;   /* advance to first char of value (after quote)*/
	temp = strchr(p_val, val_close_quote);
	if (temp == NULL)
	{
	    XDEBUG_ERR1_2("missing closing quote `%c' after value of %s",
		   val_close_quote, var);
	    XERR_RAISE(p_val, NULL);
	}
	*p_val_len = temp - p_val;   /* length of variable */	    
    }

XDEBUG_EXIT_POINT:
    return p_val;
}


static char *SkipWhitespace(_in_ char *string_begin)
{
    while ((*string_begin != '\0') && isspace(*string_begin))
    {
	string_begin++;
    }
    
    return string_begin;
}

const char *VideoEncodedFormatToString(int video_encoded_format)
{
    return GetStringRepFromCdiDef(
	VideoEncodedFormats,
	sizeof(VideoEncodedFormats)/sizeof(VideoEncodedFormats[0]),
	video_encoded_format);
}    

int VideoEncodedFormatFromString(const char *video_encoded_format, int len)
{
    return CdiDefFromStringRep(
	VideoEncodedFormats,
	sizeof(VideoEncodedFormats)/sizeof(VideoEncodedFormats[0]),
	video_encoded_format,
	len);
}

const char *AudioEncodedFormatToString(int audio_encoded_format)
{
    return GetStringRepFromCdiDef(
	AudioEncodedFormats,
	sizeof(AudioEncodedFormats)/sizeof(AudioEncodedFormats[0]),
	audio_encoded_format);
}

int AudioEncodedFormatFromString(const char *audio_encoded_format, int len)
{
    return CdiDefFromStringRep(
	AudioEncodedFormats,
	sizeof(AudioEncodedFormats)/sizeof(AudioEncodedFormats[0]),
	audio_encoded_format,
	len);
}

const char *GetStringRepFromCdiDef(CDI_DEF_TO_STRING 	*p_array,
				   int 			 array_len,
				   int 			 cdi_def)
{
    int i;
    for (i=0; i<array_len; ++i)
    {
	if (p_array[i].cdi_def == cdi_def)
	{
	    return p_array[i].string_rep;
	}
    }
    return NULL;
}
				   
int CdiDefFromStringRep(CDI_DEF_TO_STRING 	*p_array,
			int 			 array_len,
			const char 		*string_def,
			int 			 string_len)
{
    int i;
    for (i=0; i<array_len; ++i)
    {
	if (strncmp(p_array[i].string_rep, string_def, string_len) == 0)
	{
	    return p_array[i].cdi_def;
	}
    }
    /* assuming 0 is an illegal value */
    return 0;
}


TEST_PMT_DATA *PMT_ReadFromFile(const char 	*config_file_name,
				char 		*stream_name,
				TEST_PMT_DATA 	*p_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("PMT_ReadFromFile");
    char content[256];
    xtvfsFile fd = -1;
    char *p_temp;
    int ret_val = 0;
    char path_to_config_file[256];
    char *p_last_path_separator;
    
    if (XTVFS_Open((char*)config_file_name, XFS_MODE_RD_ONLY, 0, &fd) != XTVFS_SUCCEED)
    {
	ret_val = -1;
    }
    XERR_OK_AB(ret_val);
    
    /* copy path to config file*/
    strcpy (path_to_config_file, config_file_name);
    p_last_path_separator = pmt_strrchr(path_to_config_file, '\\');
    if (p_last_path_separator != NULL)
    {
	/* null terminate path to config file */
	*(p_last_path_separator+1) = '\0';
    }
    else /* config file is in current working directory */
    {
	strcpy(path_to_config_file, ".\\");
    }
    
    XDEBUG_TRACE1_1("Using test chain config file \"%s\", to open playback\n",
		    config_file_name);
    
    if (XTVFS_Read(fd, content, 256))
    {
	/* search for new line */
	p_temp = strchr(content, '\n');
	if (p_temp)
	{
	    /* nullify carriage return (CRLF), if exists */
	    if (*(p_temp-1) =='\r')
	    {
		*(p_temp-1) = '\0';
	    }
	    
	    *p_temp = '\0'; /* null terminate the file name */
	    /* first line of TC.CFG holds the stream file name */
	    strcpy(stream_name, path_to_config_file);
	    strcat(stream_name, content);
	}
	else
	{
	    printf("reading from test chain config file failed\n");
	    ret_val = -1;
	}
	XERR_OK_AB(ret_val);

	/* advance to character after the new line (second line)*/
	p_temp++;

	/* second line of TC.CFG holds the pmt string */	
	if (PMT_Deserialize(p_temp, p_pmt) == NULL)
	{
	    ret_val = -1;
	    XDEBUG_ASSERT_ZERO("failed to deserialize pmt string,"
			       " check that TC.CFG file is valid");
	}
	XERR_OK_AB(ret_val);
    }

XDEBUG_EXIT_POINT:
	if (fd != -1)
		XTVFS_Close(fd);
    if (ret_val == 0)
    {
	return p_pmt;
    }
    return NULL;
}

void PMT_WriteToFile(const char 	*stream_name,
				TEST_PMT_DATA 	*p_pmt)
{
    XDEBUG_DEFINE_FUNC_INFO("PMT_WriteToFile");
    char content[256];
    xtvfsFile fd = -1;
    char *p_temp;
    int ret_val = 0;
    char path_to_config_file[256];
    char config_file_name[256];
    char *p_last_path_separator;
    
    /* copy path to config file*/
    strcpy (path_to_config_file, stream_name);
    p_last_path_separator = pmt_strrchr(path_to_config_file, '\\');
    if (p_last_path_separator != NULL)
    {
	/* null terminate path to config file */
	*(p_last_path_separator+1) = '\0';
    }
    else /* config file is in current working directory */
    {
	strcpy(path_to_config_file, ".\\");
    }

	strcpy(config_file_name, path_to_config_file);
	strcat(config_file_name, "TC.CFG");

    if (XTVFS_Open((char*)config_file_name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE, 0, &fd) != XTVFS_SUCCEED)
    {
	ret_val = -1;
    }
    XERR_OK_AB(ret_val);
    
    
    XDEBUG_TRACE1_1("Saving config file \"%s\" \n",
		    config_file_name);


	/* second line of TC.CFG holds the pmt string */	
	if (PMT_Serialize(p_pmt, content) == NULL)
	{
	    ret_val = -1;
	    XDEBUG_ASSERT_ZERO("failed to serialize pmt.");
	}
	XERR_OK_AB(ret_val);


    if (!XTVFS_Write(fd, content, strlen(content), -1))
    {
	    printf("writing to test chain config file failed\n");
	    ret_val = -1;
	}
	XERR_OK_AB(ret_val);


XDEBUG_EXIT_POINT:
	if (fd != -1)
		XTVFS_Close(fd);
}

char *pmt_strrchr(const char *s, int c)
{
    int last_index = strlen(s)-1;
    while (last_index >= 0)
    {
	if (s[last_index] == c)
	    return (char*)&s[last_index];
	--last_index;
    }
    return NULL;
}
