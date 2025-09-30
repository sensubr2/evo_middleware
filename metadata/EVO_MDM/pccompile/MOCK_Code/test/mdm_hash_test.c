/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_hash_test.c
*  Author               : Mahind PG
*  Originated           : 21/11/12
*
*  Description          : This file has different hashing algorithm along with
*                           code for following usecases:
                            1. 8.3 Hashing Loic
                            2. 4 Byte Hashing Logic
                            3. 8 Byte Hashing Logic
*
*******************************************************************************/

/*=======================================================================*/
/*========================= HASHING ALGORITHMS ==========================*/
/*=======================================================================*/


/*=======================================================================*/

/* From: http://www.cse.yorku.ca/~oz/hash.html
   Function: lose lose */
unsigned long hash1(unsigned char *str) {
    unsigned int hash = 0;
    int c;
    while ((c = *str++))
        hash += c;
    return hash;
}

/*=======================================================================*/

/* From: http://www.cse.yorku.ca/~oz/hash.html
   Function: djb2 */
unsigned long hash2(unsigned char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* Same things as: hash * 33 + c */
    return hash;
}

/*=======================================================================*/

/* From: http://www.cse.yorku.ca/~oz/hash.html
   Function: djb2 with xor */
unsigned long hash3(unsigned char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = hash * 33 ^ c;
    return hash;
}

/*=======================================================================*/

/* From: http://www.cse.yorku.ca/~oz/hash.html
   Function: sdbm */
unsigned long hash4(unsigned char *str) {
    unsigned long hash = 0;
    int c;
    while ((c = *str++))
        hash = c + (hash << 6) + (hash << 16) - hash;
        return hash;
}

/*=======================================================================*/

/* From: http://www.sparknotes.com/cs/searching/hashtables/section2.rhtml
   Function: int hashpjw(char *s) */
unsigned long hash5(unsigned char *str) {
    unsigned char *p;
    unsigned int h, g;
    h = 0;
    for(p=str; *p!='\0'; p++){
        h = (h<<4) + *p;
        if ((g = h&0xF0000000)) {
            h ^= g>>24;
            h ^= g;
        }
    }
    return h;
}

/*=======================================================================*/

/* From: http://www.sparknotes.com/cs/searching/hashtables/section2.rhtml
   Function: UNIX ELF hash */
unsigned long hash6(unsigned char *str) {
    unsigned long h = 0, g;
    while ((*str)) {
        h = ( h << 4 ) + *str++;
        if ((g = h & 0xF0000000))
        h ^= g >> 24;
        h &= ~g;
    }
    return h;
}

/*=======================================================================*/

/* From: http://www.sparknotes.com/cs/searching/hashtables/section2.rhtml
   Function: char XORhash( char *key, int len) */
unsigned long hash7(unsigned char *str) {
    unsigned long hash;
    int  i;
    while (i = *str++)
    {
        hash=hash^i;
     }
    return hash;

}

/*=======================================================================*/
/*=======================================================================*/


/*=======================================================================*/
/*========================= 8.3 Hashing Code ==========================*/
/*=======================================================================*/

#ifdef MDM_8DOT3_HASH
// C_Proj.cpp : Defines the entry point for the console application.
//

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAX_HASH_BASE (36)

/*
 * Hash code which will be used to generate hash code of length 12
 */
static char f_hash_codes[MAX_HASH_BASE] = {
    /*  0 */ '0',
    /*  1 */ '1',
    /*  2 */ '2',
    /*  3 */ '3',
    /*  4 */ '4',
    /*  5 */ '5',
    /*  6 */ '6',
    /*  7 */ '7',
    /*  8 */ '8',
    /*  9 */ '9',
    /* 10 */ 'A',
    /* 11 */ 'B',
    /* 12 */ 'C',
    /* 13 */ 'D',
    /* 14 */ 'E',
    /* 15 */ 'F',
    /* 16 */ 'G',
    /* 17 */ 'H',
    /* 18 */ 'I',
    /* 19 */ 'J',
    /* 20 */ 'K',
    /* 21 */ 'L',
    /* 22 */ 'M',
    /* 23 */ 'N',
    /* 24 */ 'O',
    /* 25 */ 'P',
    /* 26 */ 'Q',
    /* 27 */ 'R',
    /* 28 */ 'S',
    /* 29 */ 'T',
    /* 30 */ 'U',
    /* 31 */ 'V',
    /* 32 */ 'W',
    /* 33 */ 'X',
    /* 34 */ 'Y',
    /* 35 */ 'Z',
};

#define SIZE 100000

unsigned char *strings[SIZE];
char * keys[SIZE];

void make_random_strings(unsigned char *strings[]);
char get_random_character(void);
int check_key_duplicates(unsigned long  *keys);
int linear_array_search(int *array, int search, int size);


static int combineHash(unsigned long int input1, unsigned long int input2, char * hash_string)
{
    unsigned long int loop_index1;
    unsigned long int process_value = input1;
    unsigned long int max_hash_length = 0;
    unsigned long int loop_index2;
    unsigned long int last_value = 0;
    unsigned long int current_value = 0;
    char temp_hash_string[7] = {0};
    unsigned long int common_value = 0;
    unsigned long int uint_temp1 = 0;

    for (loop_index1 = 0; loop_index1 < 7; loop_index1++)
    {
        current_value = (int)(process_value % MAX_HASH_BASE);
        hash_string[loop_index1] = f_hash_codes[current_value];
        process_value = process_value / MAX_HASH_BASE;

        if (process_value <= 0)
        {
            break;
        }
    }
    if (loop_index1 == 6) last_value = (current_value << 4);

    process_value = input2;
    loop_index2 = 10;
    for (loop_index1 = 10; loop_index1 > 5; loop_index1--)
    {
        current_value = (int)(process_value % MAX_HASH_BASE);
        hash_string[loop_index1] = f_hash_codes[current_value];
        process_value = process_value / MAX_HASH_BASE;

        if (process_value <= 0)
        {
            break;
        }
    }
    if (loop_index1 == 6) last_value = (last_value | current_value);

    hash_string[6] = f_hash_codes[last_value];

    hash_string[11] = hash_string[10];
    hash_string[10] = hash_string[9];
    hash_string[9] = hash_string[8];
    hash_string[8] = '.';

    return (0);
}

/* Gets file name in 8.3 format */
int getHashFileName(const char *obj_name, char * file_name)
{
    unsigned long int hash_big = 5381;
    unsigned long int hash_small = 6391;
    unsigned char c;
    int alternate = 0;

    for (c = 0; c < 13; c++)
    {
        file_name[c] = f_hash_codes[0];
    }
    file_name[12] = 0;

    while((c = *obj_name++))
    {
        if (alternate == 0)
        {
            hash_big = c + (hash_big << 6) + (hash_big << 16) - hash_big;
            alternate = 1;
        }
        else
        {
            hash_small = c + (hash_small << 6) + (hash_small << 16) - hash_small;
            alternate = 0;
        }
    }

    return (combineHash(hash_big, (hash_small & 0x00FFFFFF), file_name));
}

int main(int argc, char * argv)
{
    int i, j, k;
    char hash_string[13];
    char file_name[13] = {0};
    FILE * fs;

    make_random_strings(strings);


    fs = fopen("output.txt", "w+");
    if (NULL != fs)
    {
        for(i=0; i < SIZE; i++)
        {
            keys[i] = (char *) malloc((12+1));
            getHashFileName((const char *)strings[i], keys[i]);
            fprintf(fs, "URL is %-110s => File name is %s\n\n", strings[i], keys[i]);
        }

        fprintf(fs,"\n######################\nCheck_key_duplicates:\n######################\n");
        for(i = 0; i < SIZE; i++)
        {
            for(k=0; k<(i-1); k++)
            {
                if(strcmp((char *) keys[i], (char *) keys[k]) == 0)
                {
                    fprintf(fs,"\n\nDuplicate String Found: %s\n",keys[i]);
                    break;
                }
            }
        }

        fclose(fs);
    }

    return (0);
}


char get_random_character(void) {
    int random_char_int;
    random_char_int = (rand() % 75) + 48;
    if((random_char_int > 57 && random_char_int < 65) ||
        (random_char_int > 90 && random_char_int < 97 && random_char_int != 95) ||
        (random_char_int > 122)) {
        return (char) get_random_character();
    }
    else
        return (char) random_char_int;
}

int check_key_duplicates(unsigned long *keys) {
    int i;
    int j;
    int duplicate_count = 0;
    unsigned long keysearch = 0;
    int duplicate_track[SIZE] = {0};
    for(i=0; i < SIZE; i++)
    {
        if(linear_array_search(duplicate_track, i, duplicate_count-1) != -1)
            continue;
        keysearch = keys[i];
        for(j=0; j < SIZE; j++) {
            if(keysearch == keys[j] && i != j)
            {
                duplicate_track[duplicate_count] = j;
                duplicate_count++;
                printf("Duplication for %u\n",keysearch);
            }
        }
    }
    return duplicate_count;
}

int linear_array_search(int *array, int search, int size) {
    int i;
    for(i=0; i<size; i++) {
        if (array[i] == search)
            return i;
    }
    return -1;
}


void make_random_strings(unsigned char *strings[]) {
    int strlength;
    int i;
    int j;
    int k;
    char ptr[130] = {0};
    char * url = "https://10.100.80.40/xtv/thumbnail_cahing/MDMTNL/movies/action/thriller/series/Part1/2012/Indian/";
    for(i = 0; i < SIZE; i++)
    {
        strlength = (rand() % 20) + 4;
        strings[i] = (unsigned char *) malloc((strlength+100+1));
        memset(strings[i],0,(strlength+1));
        memset(ptr,0,130);
        for(j = 0; j < strlength; j++)
        {
            ptr[j] = get_random_character();
        }
        strcpy((char *)strings[i],url);
        strcat((char *)strings[i],ptr);
        for(k=0; k<(i-1); k++)
        {
            if(strcmp((char *) strings[i], (char *) strings[k]) == 0)
            {
                i--;
                //printf("Pandu:Duplication Found %s\n",strings[i]);
                break;
            }
        }
    }
}

#endif

/*=======================================================================*/
/*========================= 4 Byte Hashing Code ==========================*/
/*=======================================================================*/

#ifdef MDM_4BYTE_LOGIC
/*************************4 Byte Logic *******************************/
// MDM.cpp : Defines the entry point for the console application.
//

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define SIZE 100000

unsigned char *g_strings[SIZE];
unsigned long g_keys[SIZE];

void make_random_strings(unsigned char *strings[]);
char get_random_character(void);

int check_key_duplicates(unsigned long  *keys);
int linear_array_search(int *array, int search, int size);

unsigned long  hash2(unsigned char *str) {
    unsigned long hash = 0;
    int c;
    while ((c = *str++))
        hash = c + (hash << 6) + (hash << 16) - hash;
    return hash;
}

int main(void) {
    int i;
    int k;

    make_random_strings(strings);

    for(i=0; i < SIZE; i++)
    {
        g_keys[i] = hash2(g_strings[i]);
        printf("Value: %u String: %s\n", g_keys[i],g_strings[i]);

    }
    printf("check_key_duplicates: %d\n", check_key_duplicates(g_keys));
    for(i = 0; i < SIZE; i++)
    {
        for(k=0; k<(i-1); k++)
        {
            if(strcmp((char *) g_strings[i], (char *) g_strings[k]) == 0)
            {
                printf("Duplicate String Found: %s\n",g_strings[i]);
                break;
            }
        }
    }
    return 0;
}


char get_random_character(void) {
    int random_char_int;
    random_char_int = (rand() % 75) + 48;
    if((random_char_int > 57 && random_char_int < 65) ||
        (random_char_int > 90 && random_char_int < 97 && random_char_int != 95) ||
        (random_char_int > 122)) {
        return (char) get_random_character();
    }
    else
        return (char) random_char_int;
}

int check_key_duplicates(unsigned long *keys) {
    int i;
    int j;
    int duplicate_count = 0;
    unsigned long keysearch = 0;
    int duplicate_track[SIZE] = {0};
    for(i=0; i < SIZE; i++)
    {
        if(linear_array_search(duplicate_track, i, duplicate_count-1) != -1)
            continue;
        keysearch = keys[i];
        for(j=0; j < SIZE; j++) {
            if(keysearch == keys[j] && i != j)
            {
                duplicate_track[duplicate_count] = j;
                duplicate_count++;
                printf("Duplication for %u\n",keysearch);
            }
        }
    }
    return duplicate_count;
}

int linear_array_search(int *array, int search, int size) {
    int i;
    for(i=0; i<size; i++) {
        if (array[i] == search)
            return i;
    }
    return -1;
}


void make_random_strings(unsigned char *strings[]) {
    int strlength;
    int i;
    int j;
    int k;
    for(i = 0; i < SIZE; i++)
    {
        strlength = (rand() % 100) + 5;
        strings[i] = (unsigned char *) malloc((strlength+1));
        memset(strings[i],0,(strlength+1));
        for(j = 0; j < strlength; j++)
        {
            strings[i][j] = get_random_character();
        }
        for(k=0; k<(i-1); k++) {
            if(strcmp((char *) strings[i], (char *) strings[k]) == 0) {
                i--;
                break;
            }
        }
    }
}

#endif


/*=======================================================================*/
/*========================= 8 Byte Hashing Code =========================*/
/*=======================================================================*/

#ifdef MDM_8BYTE_LOGIC
/*************************8 Byte Logic *******************************/
// MDM.cpp : Defines the entry point for the console application.
//

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#define SIZE 100000

unsigned char *g_strings[SIZE];
unsigned long g_keys[SIZE];

void make_random_strings(unsigned char *strings[]);
char get_random_character(void);

int check_key_duplicates(unsigned long long *keys);
int linear_array_search(int *array, int search, int size);

unsigned long long hash2(unsigned char *str) {
    unsigned long long hash = 2654435789;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* Same things as: hash * 33 + c */
    return hash;
}

unsigned long long quickhash64(const char *str)
{ // set 'mix' to some value other than zero if you want a tagged hash
    const unsigned long long mulp = 2654435789;
    unsigned long long mix = 104395301;

    while(*str)
        mix += (*str++ * mulp) ^ (mix >> 23);

    return mix ^ (mix << 37);
}

int main(void) {
    int i;
    int k;

    make_random_strings(strings);

    for(i=0; i < SIZE; i++)
    {
        g_keys[i] = hash2(g_strings[i]);
        //g_keys[i] = quickhash64(g_strings[i]);
        printf("Value: %u String: %s\n", g_keys[i],g_strings[i]);

    }
    printf("check_key_duplicates: %d\n", check_key_duplicates(g_keys));
    for(i = 0; i < SIZE; i++)
    {
        for(k=0; k<(i-1); k++)
        {
            if(strcmp((char *) g_strings[i], (char *) g_strings[k]) == 0)
            {
                printf("Duplicate String Found: %s\n",g_strings[i]);
                break;
            }
        }
    }
    return 0;
}


char get_random_character(void) {
    int random_char_int;
    random_char_int = (rand() % 75) + 48;
    if((random_char_int > 57 && random_char_int < 65) ||
        (random_char_int > 90 && random_char_int < 97 && random_char_int != 95) ||
        (random_char_int > 122)) {
        return (char) get_random_character();
    }
    else
        return (char) random_char_int;
}

int check_key_duplicates(unsigned long long *keys) {
    int i;
    int j;
    int duplicate_count = 0;
    unsigned long long keysearch = 0;
    int duplicate_track[SIZE] = {0};
    for(i=0; i < SIZE; i++)
    {
        if(linear_array_search(duplicate_track, i, duplicate_count-1) != -1)
            continue;
        keysearch = keys[i];
        for(j=0; j < SIZE; j++) {
            if(keysearch == keys[j] && i != j)
            {
                duplicate_track[duplicate_count] = j;
                duplicate_count++;
                printf("Duplication for %llu\n",keysearch);
            }
        }
    }
    return duplicate_count;
}

int linear_array_search(int *array, int search, int size) {
    int i;
    for(i=0; i<size; i++) {
        if (array[i] == search)
            return i;
    }
    return -1;
}


void make_random_strings(unsigned char *strings[]) {
    int strlength;
    int i;
    int j;
    int k;
    for(i = 0; i < SIZE; i++)
    {
        strlength = (rand() % 12) + 5;
        strings[i] = (unsigned char *) malloc((strlength+1));
        memset(strings[i],0,(strlength+1));
        for(j = 0; j < strlength; j++)
        {
            strings[i][j] = get_random_character();
            //strings[i][j] = p;
        }
        for(k=0; k<(i-1); k++) {
            if(strcmp((char *) strings[i], (char *) strings[k]) == 0) {
                i--;
                break;
            }
        }
    }
}


#endif

