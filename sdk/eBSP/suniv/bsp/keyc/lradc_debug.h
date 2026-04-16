
#ifndef _LRADC_DEBUG_H_
#define _LRADC_DEBUG_H_

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define lradc__dbg(...)    		(OSAL_printf("TWI:L%d(%s):", __LINE__, __FILE__),    \
									OSAL_printf(__VA_ARGS__))

#define LRADC_DEBUG_LEVEL  0

#if(LRADC_DEBUG_LEVEL == 0)
#define  KEYC_DBG(...)
#elif(LRADC_DEBUG_LEVEL == 1)
#define  KEYC_DBG    lradc__dbg
#endif

typedef struct tag_lradc_ctl_reg
{
	__u32 mod_en:1;
	__u32 reserved0:1;
	__u32 sample_rate:2;
	__u32 levelB:2;
	__u32 sample_hold:1;
	__u32 holdkey_en:1;
	__u32 levelA2B_dly:4;
	__u32 key_mode:2;
	__u32 reserved1:2;
	__u32 cntinu_dly:4;
	__u32 reserved2:2;
	__u32 chan_select:2;
	__u32 debounce:8;
}__lradc_ctl_reg_t;

typedef struct tag_lradc_irqctl_reg
{
	__u32 adc0_data:1;
	__u32 adc0_first:1;
	__u32 adc0_hold:1;
	__u32 adc0_holdalr:1;
	__u32 adc0_last:1;
	__u32 reserved0:3;

	__u32 adc1_data:1;
	__u32 adc1_first:1;
	__u32 adc1_hold:1;
	__u32 adc1_holdalr:1;
	__u32 adc1_last:1;
	__u32 reserved1:19;
}__lradc_irq_reg_t;


typedef struct tag_lradc_pending_reg
{
	__u32 adc0_data:1;
	__u32 adc0_first:1;
	__u32 adc0_hold:1;
	__u32 adc0_holdalr:1;
	__u32 adc0_last:1;
	__u32 reserved0:3;

	__u32 adc1_data:1;
	__u32 adc1_first:1;
	__u32 adc1_hold:1;
	__u32 adc1_holdalr:1;
	__u32 adc1_last:1;
	__u32 reserved1:19;
}__lradc_pending_reg_t;

typedef struct tag_lradc_reg
{
	__lradc_ctl_reg_t ctl;
	__lradc_irq_reg_t irq_ctl;
	__lradc_pending_reg_t pending;
}__lradc_reg_t;


#endif
