1：选择当前为spinor生成固件时，将\workspace\suniv\eFex\sys_config.fex中的
	[target]
		storage_type    = 3
	storage_type设置为3，并使用\workspace\suniv\beetles\image.bat进行打包
2：选择当前为sdc1接口sd卡或者emmc生成固件时，将\workspace\suniv\eFex\sys_config.fex中的
	[target]
		storage_type    = 6
	storage_type设置为6，并使用\workspace\suniv\beetles\image_sdcard.bat进行打包
3：选择当前为sdc0接口sd卡或者emmc生成固件时，将\workspace\suniv\eFex\sys_config.fex中的
	[target]
		storage_type    = 2
	storage_type设置为2，并使用\workspace\suniv\beetles\image_emmc.bat进行打包
上面三种生成固件名称均为ePDKv100.img
当为emmc或者sd卡启动时，请配置rootfs_emmc.ini中size大小以KB为单位，
当为nor启动时，需要配置rootfs.ini中size大小以KB为单位，
且均要设置sys_config.fex中对应的
[partition0]
    class_name  = "DISK"
    name        = "ROOTFS"
    size_hi     = 0
    size_lo     = 1572864
处的大小，值和rootfs_emmc.ini中size大小相同。

