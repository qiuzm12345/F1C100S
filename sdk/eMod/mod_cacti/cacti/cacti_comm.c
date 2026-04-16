/*
********************************************************************************
*                                cacti for url
*
*                (c) Copyright 2015-2017, All winners Co,Ld.
*                        All Right Reserved
*
* FileName		:  cacti_comm.c
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/11/19
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/11/19		Kingvan			1.0			build this file
*
********************************************************************************
*/

#include "cacti_i.h"


int  cacti_comm_strncmp(const char * p1_str, const char * p2_str, __size_t len_max)
{
    char   * p1_str_next;
    char   * p2_str_next;
    int     cmp_val;
    __size_t cmp_len;


    if (len_max == 0)                               /* If cmp len equals zero, rtn 0                                */
    {
        return ((int )0);
    }

    if (p1_str == (char *)0)
    {
        if (p2_str == (char *)0)
        {
            return ((int )0);                      /* If BOTH str ptrs NULL,  rtn 0      (see Note #2a).           */
        }
        cmp_val = (int )0 - (int )(*p2_str);
        return (cmp_val);                           /* If p1_str NULL, rtn neg p2_str val (see Note #2b).           */
    }
    if (p2_str == (char *)0)
    {
        cmp_val = (int )(*p1_str);
        return (cmp_val);                           /* If p2_str NULL, rtn pos p1_str val (see Note #2c).           */
    }


    p1_str_next = (char *)p1_str;
    p2_str_next = (char *)p2_str;
    p1_str_next++;
    p2_str_next++;
    cmp_len     = 0;
    while ((((*p1_str)|0x20) == ((*p2_str)|0x20))   &&           /* Cmp strs until non-matching char (see Note #2d) ..           */
           (*p1_str      != (char  )0) &&           /* .. or NULL char(s)               (see Note #2e) ..           */
           ( p1_str_next != (char *)0) &&           /* .. or NULL ptr(s) found (see Notes #2f, #2g, & #2h);         */
           ( p2_str_next != (char *)0) &&
           ( cmp_len     <  (__size_t)len_max))     /* .. or len nbr chars cmp'd        (see Note #2j).             */
    {
        p1_str_next++;
        p2_str_next++;
        p1_str++;
        p2_str++;
        cmp_len++;
    }


    if (cmp_len == len_max)                         /* If strs     identical for len nbr of chars,                  */
    {
        return ((int )0);                          /* ... rtn 0 (see Note #2j).                                    */
    }

    if (*p1_str != *p2_str)                         /* If strs NOT identical, ...                                   */
    {
         cmp_val = (int )(*p1_str) - (int )(*p2_str);  /* ... calc & rtn char diff  (see Note #2d1).              */
    }
    else if (*p1_str == (char)0)                    /* If NULL char(s) found, ...                                   */
    {
         cmp_val = 0;                               /* ... strs identical; rtn 0 (see Note #2e).                    */
    }
    else
    {
        if (p1_str_next == (char *)0)
        {
            if (p2_str_next == (char *)0)           /* If BOTH next str ptrs NULL, ...                              */
            {
                cmp_val = (int )0;                 /* ... rtn 0                                                    */
            }
            else                                    /* If p1_str_next NULL, ...                                     */
            {
                cmp_val = (int )0 - (int )(*p2_str_next);   /* ... rtn neg p2_str_next val (see Note #2g).        */
            }
        }
        else                                        /* If p2_str_next NULL, ...                                     */
        {
            cmp_val = (int )(*p1_str_next);        /* ... rtn pos p1_str_next val (see Note #2h).                  */
        }
    }

    return (cmp_val);
}

char * cacti_comm_strstr(char * pstr, char * psrch_str)
{
    __size_t    str_len;
    __size_t    srch_str_len;
    __size_t    srch_len;
    __size_t    srch_ix;
    int       srch_done;
    int        srch_cmp = 0;
    char      * pstr_srch_ix = 0;

                                                    /* Rtn NULL if str ptr(s) NULL (see Note #2a).                  */
    if (pstr == (char *)0)
    {
        return ((char *)0);
    }
    if (psrch_str == (char *)0)
    {
        return ((char *)0);
    }


    str_len      = eLIBs_strlen(pstr);
    srch_str_len = eLIBs_strlen(psrch_str);
    if (srch_str_len > str_len)                     /* If srch str len > str len, rtn NULL  (see Note #2b).         */
    {
        return ((char *)0);
    }
    if (srch_str_len == 0)                          /* If srch str len = 0, srch str equal NULL str; ...            */
    {
        pstr_srch_ix = (char *)(pstr + str_len);    /* ... rtn ptr to NULL str found in str (see Note #2c).         */
        return (pstr_srch_ix);
    }

    srch_len  = str_len - srch_str_len;             /* Determine srch len (see Note #2d1).                          */
    srch_ix   = 0;
    srch_done = EPDK_NO;
    while ((srch_done == EPDK_NO) && (srch_ix <= srch_len))
    {
        pstr_srch_ix = (char *)(pstr + srch_ix);
        srch_cmp     =  cacti_comm_strncmp(pstr_srch_ix, psrch_str, srch_str_len);
        srch_done    = (srch_cmp == 0) ? EPDK_YES : EPDK_NO;
        srch_ix++;
    }


    if (srch_cmp != 0)                              /* If srch str NOT found, rtn NULL  (see Note #2d).             */
    {
        return ((char *)0);
    }

    return (pstr_srch_ix);                          /* Rtn ptr to srch str found in str (see Note #2e).             */
}


void cacti_comm_print(char* keyStr, char* url)
{
	int i = 0;
	int len = eLIBs_strlen((const char*)url);

	__log("%s:", keyStr);

	for( i = 0; i < len; i++ )
	{
		__log("%c", url[i]);
	}
	__log("\n");

}

char* cacti_comm_get_url(char* url)
{
	int i = 0;

	while( (*url) != 'h' && (*url) != '\0' && i < 50 )
	{
		i++;
		url++;
	}

	return url;
}

int cacti_memcmp(const void *cs, const void *ct, unsigned int count)
{
	const unsigned char *su1, *su2;
	int res = 0;

	if( cs == NULL || ct == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	for (su1 = cs, su2 = ct; 0 < count; ++su1, ++su2, count--)
		if ((res = *su1 - *su2) != 0)
			break;
	return res;
}

void *cacti_memset(void *s, int c, unsigned int count)
{
	char *xs = s;

	if( s == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	while (count--)
		*xs++ = c;
	return s;
}

unsigned int cacti_strlen(const char *s)
{
	const char *sc;

	if( s == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	for (sc = s; *sc != '\0'; ++sc)
		/* nothing */;
	return sc - s;
}

char *cacti_strcpy(char *dest, const char *src)
{
	char *tmp = dest;

	if( dest == NULL || src == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	while ((*dest++ = *src++) != '\0')
		/* nothing */;
	return tmp;
}

char *cacti_strcat(char *dest, const char *src)
{
	char *tmp = dest;

	if( dest == NULL || src == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	while (*dest)
		dest++;
	while ((*dest++ = *src++) != '\0')
		;
	return tmp;
}

int cacti_strcmp(const char *cs, const char *ct)
{
	unsigned char c1, c2;

	if( cs == NULL || ct == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	while (1) {
		c1 = *cs++;
		c2 = *ct++;
		if (c1 != c2)
			return c1 < c2 ? -1 : 1;
		if (!c1)
			break;
	}
	return 0;
}

char *cacti_strstr(const char *s1, const char *s2)
{
	unsigned int l1, l2;

	if( s1 == NULL || s2 == NULL )
		CACTI_ERR_DEBUG("[ERR]:STDLIB\n");

	l2 = cacti_strlen(s2);
	if (!l2)
		return (char *)s1;
	l1 = cacti_strlen(s1);
	while (l1 >= l2) {
		l1--;
		if (!cacti_memcmp(s1, s2, l2))
			return (char *)s1;
		s1++;
	}
	return NULL;
}

