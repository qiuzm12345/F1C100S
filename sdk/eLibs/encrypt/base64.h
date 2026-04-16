#ifndef __MY_BASE__
#define  __MY_BASE__

//#include <stdio.h>
//#include <stdlib.h>
//#include <string.h>
//#include <unistd.h>
//#include <io.h>
//#include <fcntl.h>
//#include <stdbool.h>

char * base64_encode( const unsigned char * bindata, char * base64, int binlength );
int base64_decode( const char * base64, unsigned char * bindata );
#endif
