/*
********************************************************************************
*                                ERIC MODULE
*
*                (c) Copyright 2017-2020, All winners Co,Ld.
*                        All Right Reserved
*
* Author		:  Kingvan
* Date			:  2017/01/20
* Description	:  eric for game
* History:
*		<time> 			<author>	 <version >		<desc>
*	   2017.01.20		Kingvan			1.0			build this file
*
********************************************************************************
*/
#include "core.h"
#include "layer.h"

pmcore_core	pCore = NULL;

static eric_msg OS_GetMsg(void)
{
	eric_msg ret;
	__u32 cntTemp = 0xFFFFFFFF;
	__s32 i = 0, iTemp = -1;

	ret.type = ERIC_MSG_NONE;

	//fined old msg
	for( i = 0; i < ERIC_MSG_NUM; i++ )
	{
		if( pCore->msg[i].ok != 0 && pCore->msg[i].ok < cntTemp )
		{
			iTemp = i;
			ret = pCore->msg[i].event;
			cntTemp = pCore->msg[i].ok;
		}
	}

	if( iTemp != -1 )
	{
		pCore->msg[iTemp].ok = 0;
	}

	return ret;
}

static void OS_SetMsg(eric_msg event)
{
	__s32 i = 0;
	mcore_msg msgTemp;

	for( i = 0; i < ERIC_MSG_NUM; i++ )
	{
		if( pCore->msg[i].ok == 0 )
		{
			pCore->msgCnt++;
			pCore->msg[i].ok = pCore->msgCnt;
			pCore->msg[i].event = event;
			break;
		}
	}

	//delete old msg and add new msg
	if( i == ERIC_MSG_NUM )
	{
		for( i = 2; i < ERIC_MSG_NUM; i++ )
		{
			if( pCore->msg[i].ok < pCore->msg[0].ok )
			{
				msgTemp = pCore->msg[i];
				pCore->msg[i] = pCore->msg[0];
				pCore->msg[0] = msgTemp;
			}
			else if( pCore->msg[i].ok < pCore->msg[1].ok )
			{
				msgTemp = pCore->msg[i];
				pCore->msg[i] = pCore->msg[1];
				pCore->msg[1] = msgTemp;
			}
		}
		if( pCore->msg[0].event.type == ERIC_MSG_TOUCH && pCore->msg[0].event.date.touch.type == ERIC_MSG_TOUCH_DOWN )
		{
			pCore->msgCnt++;
			pCore->msg[1].ok = pCore->msgCnt;
			pCore->msg[1].event = event;
		}
		else
		{
			pCore->msgCnt++;
			pCore->msg[0].ok = pCore->msgCnt;
			pCore->msg[0].event = event;
		}

	}
}

#if OS_SYS_PLATFORM == OS_WINDOWS

static __u32 OS_Run(__u32 interval, void *param)
{
	__s32 ret = -1;
	eric_msg msg;

	if( pCore->run == 0 )
		return interval;

	msg = OS_GetMsg();
	ret = pCore->gameMain( &msg );

	if( ret == -1 )
	{
		eric_dbg("Game Over!\n");
		pCore->run = 0;
	}
	else
	{
		MDE_UpdateView();
	}

	return interval;
}
#elif OS_SYS_PLATFORM == OS_MELIS
extern void MCORE_CoreUnint(void);

static void MCORE_CoreThread(void *p_arg)
{
	__s32 ret = -1;
	eric_msg msg;
	__u32 fs;
	__u32 startTime, endTime;

	fs = 1000/OS_GetHZ();

	while(1)
	{
    	//为了将消息处理完后再删除线程
        if(esKRNL_TDelReq(EXEC_prioself) == OS_TASK_DEL_REQ)
        {
        	msg.type = ERIC_MSG_SYS;
        	msg.date.sys = ERIC_MSG_SYS_EXIT;
        	ret = pCore->gameMain( &msg );
        	break;
        }

		startTime = OS_Getms();

		msg = OS_GetMsg();
		ret = pCore->gameMain( &msg );
		if( ret == -1 )
		{
			eric_dbg("Game Over!\n");
			pCore->thdid = 0;
			break;
		}
        MDE_UpdateView();

		endTime = OS_Getms();
		if( endTime - startTime < fs )
		{
			ERIC_Dly( fs - (endTime - startTime) );
		}
	}

	esKRNL_TDel(EXEC_prioself);
}
#endif
__s32 MCORE_CoreInit(eric_callback GameMain, __s32 winDbgFps)
{
	pCore = (pmcore_core)eric_balloc(sizeof(mcore_core));
	if( pCore == NULL )
	{
		eric_dbg("ERIC_CoreInit eric_balloc fail\n");
		return -1;
	}
	eric_memset(pCore, 0, sizeof(mcore_core));

	pCore->gameMain = GameMain;

	MRES_getWinWH(&pCore->winW, &pCore->winH);
	MDE_GetLcdWH(&pCore->scnW, &pCore->scnH);

#if OS_SYS_PLATFORM == OS_WINDOWS
	{
		SDL_Event event;
		__s32 isMouseDown = 0;

		pCore->tID = SDL_AddTimer(1000/winDbgFps, OS_Run, NULL);

		pCore->run = 1;
		while( pCore->run )
		{
			//While there's an event to handle
			while( SDL_PollEvent( &event ) )
			{
				if( event.type == SDL_MOUSEBUTTONDOWN )
				{
					isMouseDown = 1;
					MCORE_CoreTouchDown(event.motion.x, event.motion.y);
				}
				else if( event.type == SDL_MOUSEBUTTONUP )
				{
					isMouseDown = 0;
					MCORE_CoreTouchUp(event.motion.x, event.motion.y);
				}
				else if( isMouseDown == 1 && event.type == SDL_MOUSEMOTION )
				{
					MCORE_CoreTouchMove(event.motion.x, event.motion.y);
				}
				else if( event.type == SDL_KEYDOWN )
				{
					MCORE_CoreKeyDown(event.key.keysym.sym);
				}
				else if( event.type == SDL_KEYUP )
				{
					MCORE_CoreKeyUp(event.key.keysym.sym);
				}
				else if( event.type == SDL_QUIT )
				{
					MCORE_CoreSysMsg(ERIC_MSG_SYS_EXIT);
				}
			}
		}
	}
#elif OS_SYS_PLATFORM == OS_MELIS
	pCore->thdid = esKRNL_TCreate(MCORE_CoreThread, pCore, 0x8000, 1);
	if( pCore->thdid == 0 )
	{
		eric_dbg("ERIC_CoreInit Create thread fail\n");
		MCORE_CoreUnint();
		return -1;

	}	
#endif

	return 0;
}

void MCORE_CoreUnint(void)
{
	if(pCore)
	{
#if OS_SYS_PLATFORM == OS_MELIS
		__u8 err;
		if(pCore->thdid)
		{
			err = esKRNL_TDelReq(pCore->thdid);
			while(err != OS_TASK_NOT_EXIST)
			{
				esKRNL_TimeDly(10);
				err = esKRNL_TDelReq(pCore->thdid);
			}
		}
				
#elif OS_SYS_PLATFORM == OS_WINDOWS
		SDL_RemoveTimer(pCore->tID);
#endif
		eric_bfree(pCore, sizeof(mcore_core));
		pCore = NULL;
	}
}

void MCORE_CoreKeyDown(__u32 value)
{
	eric_msg msg;

	msg.type = ERIC_MSG_KEY;
	msg.date.key.type = ERIC_MSG_KEY_DOWN;
	msg.date.key.value = value;

	OS_SetMsg(msg);
}

void MCORE_CoreKeyUp(__u32 value)
{
	eric_msg msg;

	msg.type = ERIC_MSG_KEY;
	msg.date.key.type = ERIC_MSG_KEY_UP;
	msg.date.key.value = value;

	OS_SetMsg(msg);
}

void MCORE_CoreTouchDown(__s32 x, __s32 y)
{
	eric_msg msg;

	msg.type = ERIC_MSG_TOUCH;
	msg.date.touch.type = ERIC_MSG_TOUCH_DOWN;
	msg.date.touch.x = x*pCore->scnW/pCore->winW;
	msg.date.touch.y = y*pCore->scnH/pCore->winH;

	OS_SetMsg(msg);
}

void MCORE_CoreTouchMove(__s32 x, __s32 y)
{
	eric_msg msg;

	msg.type = ERIC_MSG_TOUCH;
	msg.date.touch.type = ERIC_MSG_TOUCH_MOVE;
	msg.date.touch.x = x*pCore->scnW/pCore->winW;
	msg.date.touch.y = y*pCore->scnH/pCore->winH;

	OS_SetMsg(msg);
}

void MCORE_CoreTouchUp(__s32 x, __s32 y)
{
	eric_msg msg;

	msg.type = ERIC_MSG_TOUCH;
	msg.date.touch.type = ERIC_MSG_TOUCH_UP;
	msg.date.touch.x = x*pCore->scnW/pCore->winW;
	msg.date.touch.y = y*pCore->scnH/pCore->winH;

	OS_SetMsg(msg);
}

void MCORE_CoreSysMsg(ERIC_MSG_SYS_TYPE value)
{
	eric_msg msg;

	msg.type = ERIC_MSG_SYS;
	msg.date.sys = value;

	OS_SetMsg(msg);
}









