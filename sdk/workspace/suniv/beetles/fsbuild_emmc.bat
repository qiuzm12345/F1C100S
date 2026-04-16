::/*
::*********************************************************************************************************
::*                                                    MELIS
::*                                    the Easy Portable/Player Develop Kits
::*                                               file system build
::*
::*                                    (c) Copyright 2011-2014, Sunny China
::*                                             All Rights Reserved
::*
::* File    : fsbuild.bat
::* By      : Sunny
::* Version : v1.0
::* Date    : 2011-4-19
::* Descript: melis100 sdk file system build.
::* Update  : date                auther      ver     notes
::*           2011-4-19 13:06:56  Sunny       1.0     Create this file.
::*********************************************************************************************************
::*/

    @ECHO OFF
    ::----------------------------------------------------------------
    :: build ramfs, use minfs file system.
    ::----------------------------------------------------------------
    .\..\..\..\tools\build_tools\fsbuild300\fsbuild.exe .\ramfs_emmc.ini
    
    ::----------------------------------------------------------------
    :: build rootfs, use fatfs file system.
    ::----------------------------------------------------------------
    .\..\..\..\tools\build_tools\fsbuild300\fsbuild.exe .\rootfs_emmc.ini
    
    ::----------------------------------------------------------------
    :: build udisk
    ::----------------------------------------------------------------
    .\..\..\..\tools\build_tools\fsbuild300\fsbuild.exe .\udisk_emmc.ini
    .\..\..\..\tools\build_tools\fsbuild300\fsbuild.exe .\sysdatafs.ini
	