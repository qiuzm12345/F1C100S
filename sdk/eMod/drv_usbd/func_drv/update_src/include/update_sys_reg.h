#ifndef    _UPDATE_SYS_REG_H_
#define    _UPDATE_SYS_REG_H_

#define     UPDATE_TIMER     TMRC_REGS_BASE
#define     UPDATE_INTC      INTC_REGS_BASE

//----------timer--------------
#define    	UPDATE_TIMER_WATCH_DOG_CONTROL	(0x18 + UPDATE_TIMER)
#define    	UPDATE_TIMER_WATCH_DOG_MODE		(0x1c + UPDATE_TIMER)

//-----------interrupt---------
//#define     UPDATE_INTC_ENABLE				(0x10 + UPDATE_INTC)

#endif     //_UPDATE_SYS_REG_H_


