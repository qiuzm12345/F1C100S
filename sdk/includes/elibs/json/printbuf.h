/*
********************************************************************************
*                                json
*
*                (c) Copyright 20011-2015, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan  <kingvan@allwinnertech.com>
*
* Date			:  2015/05/19
*
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2015/05/19		Kingvan			1.0			build this file
*
********************************************************************************
*/

#ifndef _printbuf_h_
#define _printbuf_h_


#undef PRINTBUF_DEBUG

struct printbuf {
  char *buf;
  int bpos;
  int size;
};

extern struct printbuf* printbuf_new(void);


extern int printbuf_memappend(struct printbuf *p, const char *buf, int size);

#define printbuf_memappend_fast(p, bufptr, bufsize)          \
do {                                                         \
  if ((p->size - p->bpos) > bufsize) {                       \
    memcpy(p->buf + p->bpos, (bufptr), bufsize);             \
    p->bpos += bufsize;                                      \
    p->buf[p->bpos]= '\0';                                   \
  } else {  printbuf_memappend(p, (bufptr), bufsize); }      \
} while (0)

extern int sprintbuf(struct printbuf *p, const char *msg, ...);

extern void printbuf_reset(struct printbuf *p);

extern void printbuf_free(struct printbuf *p);


#endif
