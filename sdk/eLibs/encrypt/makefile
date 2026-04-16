#/*
#*********************************************************************************************************
#*                                                    MELIS
#*                                    the Easy Portable/Player Develop Kits
#*                                               makefile Module
#*
#*                                    (c) Copyright 2011-2015, Kingvan China
#*                                             All Rights Reserved
#*
#* File    : make.cfg
#* By      : Kingvan
#* Version : v1.0
#* Date    : 2015-5-3 9:39
#* Descript:
#* Update  : date                auther      ver     notes
#*********************************************************************************************************
#*/

#导入编译器配置
include make.cfg


#从所有子目录中得到源代码的列表
SRCCS=$(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.c))
SRCSS=$(foreach dir,$(SRCDIRS),$(wildcard $(dir)/*.s))

#得到源代码对应的目标文件的列表
OBJS=$(SRCCS:.c=.o) $(SRCSS:.s=.o)


all:$(LOCALTARGET)
	cp $(LOCALTARGET) $(TARGET)
	-rm $(OBJS) $(LOCALTARGET)
	@echo -------------------------------
	@echo encrypt build finish!
	@echo -------------------------------

$(LOCALTARGET):$(OBJS)
	$(AR) $(ARFLAGS) $(LOCALTARGET) $(filter %.o ,$+)


# 删除生成的中间文件
clean:
	-rm $(TARGET)
	@echo -------------------------------
	@echo encrypt clean finish!
	@echo -------------------------------

