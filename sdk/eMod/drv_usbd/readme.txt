2010年06月18日
    1、USB string iSerial改为随机生成。其格式为20080411-xxxx。

2009年10月7日
    1、去掉了hs to fs功能
    2、增加了驱动对wakeup寄存器id, vbus, dp/dm等中断的控制。驱动加载的时候关wakeup中断，驱动卸载的时候开wakeup中断。wakeup中断是直通USB中断源的，如果不开关wakeup中断，就可能发生USB驱动使能USB中断源时，wakeup中断频繁产生，系统拼命压栈，造成系统栈崩溃。


2009年06月12日
    1、增加了udisk设备功能。usbd向系统注册udisk设备。
    2、usbd向usb_monitor发消息，由edev_sendmsg发消息改为向HWSC设备发命令。


2009年5月22日
    1、修正了D盘打开失败后，usbd驱动无法卸载的问题。这个问题是2009年5月16日修bug是引入的，以前usbd_drv里面现在used++，后去加载分区的做法也不对。现在的做法是d盘打开失败就返回失败，try盘表示成功，这样used计数就不会乱掉。


2009年5月16日
    1、将udc里setaddr的标志crq_bRequest清零
    2、将hotplug发的错误plugout消息直接当做错误处理掉。先前的做法只是将错误的plugout消息当个警告处理，程序返回ok。当hotplug发了一次plugin消息后，紧接着，发一个错误的plugout消息，此时由于程序只是给出了警告，而没有当作错误处理掉，在usbd_drv里面的消息计数器还会减1，这样会把正确的plugin消息计数抵消掉，此时usbd_msc.drv会被卸载。


2009年4月22日
    1、配置描述符里面，位映像的配置特性改为：bus供电、不支持远程唤醒。从总线取得的最大功耗由2mA调整到500mA。


2009年4月21日
    1、reset中断里面检测dma是否传输完毕的方式由以前检测硬件寄存器改为由软件判断


2009年2月26日
    1、增加了PC卸载USB驱动小机端释放分区的功能。
       卸载的时机在suspend中断产生时候，加载在do_config的时候。

    2、增加了分区管理功能，在hotplug没有发送卸载分区以前，USB驱动可以根据需要加载和卸载分区。

    3、修改了杀死USB两个线程的方式。

    4、usbd_buffer_manager中buffer的个数由4个增至6个。

    
