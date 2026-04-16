#/*
#*********************************************************************************************************
#*                                                    MELIS
#*                                    the Easy Portable/Player Develop Kits
#*                                             MELIS CSP Makefile
#*
#*                                    (c) Copyright 2011-2014, Sunny China
#*                                             All Rights Reserved
#*
#* File    : makefile
#* By      : Sunny
#* Version : v1.0
#* Date    : 2011-8-30
#* Descript: CSP libary makefile.
#* Update  : date                auther      ver     notes
#*           2011-8-30 13:04:31  Sunny       1.0     Create this file.
#*********************************************************************************************************
#*/

#导入编译器配置
include make.cfg


#从所有子目录中得到源代码的列表
SRCCS=$(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.c))
SRCSS=$(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.s))

#得到源代码对应的目标文件的列表
OBJS=$(SRCCS:.c=.o) $(SRCSS:.s=.o)

$(LOCALTARGET):$(OBJS)
	$(AR) $(ARFLAGS) $(LOCALTARGET) $(filter %.o ,$+)
	cp $(LOCALTARGET) $(TARGET)
	-rm $(LOCALTARGET)


# 删除生成的中间文件
clean:
	-rm $(OBJS) $(LOCALTARGET)
