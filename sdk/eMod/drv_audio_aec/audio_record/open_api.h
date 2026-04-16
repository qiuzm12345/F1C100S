#ifndef OPEN_API_H
#define OPEN_API_H

#include "epdk.h"

typedef int st_sample_t;
typedef int st_size_t;
typedef int st_ssize_t;
#define ST_MAXRATE  48000
#define ST_MAXCH    2
#define ST_MAXDELAY 2
#define ST_POINT

#define ST_EOF -1
#define ST_SUCCESS 0

#ifdef ST_POINT
#define MAXPOINT  14
#define MAX45     0.5
#else
#define MAXPOINT  0
#define MAX45     0
#endif

typedef struct ininfo_st
{
	int rate;
	int ch;
}ininfo_s;
typedef struct eff_t_st
{
	ininfo_s ininfo;
	void *priv;
}*eff_t,eff_s;
#endif