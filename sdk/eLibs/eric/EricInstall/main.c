#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int        __u32;
typedef unsigned short      __u16;
typedef unsigned char       __u8;

typedef int					__s32;
typedef short				__s16;
typedef char				__s8;

#include "eric.h"
#include "sdl.h"



int main(int argc, char *argv[])
{
	FILE *dll, *lib, *emod;
	char *emodH, *emodHTemp;
	__u32 emodLen = 0;
	
	lib = fopen("C:\\Program Files\\Microsoft SDKs\\Windows\\v7.0A\\Lib\\eric.lib", "wb");
	if( lib == NULL )
	{
		lib = fopen("C:\\Program Files(x86)\\Microsoft SDKs\\Windows\\v7.0A\\Lib\\eric.lib", "wb");
		if( lib == NULL )
		{
			printf("Install VS, please!\n");
			return -1;
		}
	}
	dll  = fopen("C:\\WINDOWS\\system32\\sdl.dll", "wb");
	if( dll == NULL )
	{
		fclose(lib);
		printf("open dll fail!\n");
		return -1;
	}
	
	fwrite(g_lib, 1, sizeof(g_lib), lib);
	fwrite(g_dll, 1, sizeof(g_dll), dll);

	fclose(dll);
	fclose(lib);

	printf("Install OK!\n");
	
	emod  = fopen(".\\includes\\emod.h", "rb");
	if( emod != NULL )
	{
		fseek(emod, 0, SEEK_END);
		emodLen = ftell(emod);
		fseek(emod, 0, SEEK_SET);

		emodH = (char*)malloc(emodLen+64);
		if( emodH )
		{
			fread(emodH, 1, emodLen, emod);
			fclose(emod);
			emodH[emodLen] = '\0';
			if( NULL == strstr(emodH, "mod_eric.h") )
			{
				emodHTemp = strstr(emodH, "#define");
				emodHTemp = strstr(emodHTemp+7, "#define");

				emod  = fopen(".\\includes\\emod.h", "wb");
				fwrite(emodH, 1, emodHTemp-emodH, emod);
				fwrite("#include \"emod/mod_eric.h\"\r\n", 1, strlen("#include \"emod/mod_eric.h\"\r\n"), emod);
				fwrite(emodHTemp, 1, strlen(emodHTemp), emod);
				fclose(emod);
			}
			free(emodH);
		}
		else
		{
			fclose(emod);
		}
	}
	
	system("pause");

	return 0;
}





