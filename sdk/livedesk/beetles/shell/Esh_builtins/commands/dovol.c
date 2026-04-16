#include    "Esh_shell_private.h"

int dovolup(void)
{
    Esh_Wrn("[>_<]VOLUME UP!!!\n");
    dsk_volume_inc();
    return 0;
}

int dovoldown(void)
{
    Esh_Wrn("[>_<]VOLUME DOWN!!!\n");
    dsk_volume_dec();
    return 0;
}


