#include <stdio.h>
#include <stdlib.h>

typedef unsigned int        __u32;
typedef unsigned short      __u16;
typedef unsigned char       __u8;

typedef int					__s32;
typedef short				__s16;
typedef char				__s8;


int main(int argc, char *argv[])
{
	FILE *mod, *res;
	__u8 *modData, *resData;
	__u32 modLen, resLen;


	mod  = fopen(".\\output\\eric.mod", "rb");
	if( mod == NULL )
	{
		printf("open mod fail!\n");
		return -1;
	}
	res = fopen(".\\eric\\res\\res.bin", "rb");
	if( res == NULL )
	{
		fclose(mod);
		printf("open res fail!\n");
		return -1;
	}
	
	fseek(mod, 0, SEEK_END);
	modLen = ftell(mod);
	fseek(mod, 0, SEEK_SET);
	modData = malloc(modLen);
	if( modData == NULL )
	{
		fclose(mod);
		fclose(res);
		printf("mod alloc %d fail!\n", modLen);
		return -1;
	}
	fread(modData, 1, modLen, mod);
		
	fseek(res, 0, SEEK_END);
	resLen = ftell(res);
	fseek(res, 0, SEEK_SET);
	resData = malloc(resLen);
	if( resData == NULL )
	{
		free(modData);
		fclose(mod);
		fclose(res);
		printf("res alloc %d fail!\n", resLen);
		return -1;
	}
	fread(resData, 1, resLen, res);

	fclose(mod);
	fclose(res);
	

	mod  = fopen(".\\output\\eric.mod", "wb");
	if( mod == NULL )
	{
		printf("write mod fail\n");
		free(modData);
		free(resData);
	}
	fwrite(modData, 1, modLen, mod);
	fwrite(resData, 1, resLen, mod);	
	fwrite(&modLen, 1, 4, mod);

	fclose(mod);
	
	free(modData);
	free(resData);
	return 0;
}





