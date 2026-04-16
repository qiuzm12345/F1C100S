
#ifndef _TWI_DEBUG_H_
#define _TWI_DEBUG_H_

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define twi__dbg(...)    		(eLIBs_printf("TWI:L%d(%s):", __LINE__, __FILE__),    \
									(eLIBs_printf(__VA_ARGS__)))

#define TWI_DEBUG_LEVEL  0

#if(TWI_DEBUG_LEVEL == 0)
#define  TWI_DBG(...)
#elif(TWI_DEBUG_LEVEL == 1)
#define  TWI_DBG    twi__dbg
#endif

#if (1)

typedef struct tag_slave_addr_reg_
{
	__u32 GCE:1;
	__u32 SLA:7;
	__u32 reserved:24;

}__twi_slave_addr_reg_t;

typedef struct tag_ex_slave_reg_
{
	__u32 SLAX:8;
	__u32 reserved:24;
}__twi_ex_slave_addr_reg_t;

typedef struct tag_twi_data_reg_
{
	__u32 data:8;
	__u32 reserved:24;
}__twi_data_reg_t;

typedef struct tag_twi_ctl_reg_
{
	__u32 reserved0:2;
	__u32 A_ACK:1;
	__u32 INT_FLAG:1;
	__u32 M_STP:1;
	__u32 M_STA:1;
	__u32 BUS_EN:1;
	__u32 INT_EN:1;
	__u32 reserved1:24;
}__twi_ctl_reg_t;


typedef struct tag_twi_status_reg_
{
	__u32 status:8;
	__u32 reserved:24;
}__twi_status_reg_t;

typedef struct tag_twi_clk_reg_
{
	__u32 CLK_N:3;
	__u32 CLK_M:4;
	__u32 reserved:25;
}__twi_clk_reg_t;

typedef struct tag_twi_sr_reg_
{
	__u32 soft_rst:1;
	__u32 reserved:31;
}__twi_sr_reg_t;

typedef struct tag_twi_efr_reg_
{
	__u32 datafollowRC:2;
	__u32 reserved:30;
}__twi_efr_reg_t;

typedef struct tag_twi_linectl_reg_
{
	__u32 sda_en:1;
	__u32 sda_ctl:1;
	__u32 scl_en:1;
	__u32 scl_ctl:1;
	__u32 sda_stat:1;
	__u32 scl_stat:1;
	__u32 reserved1:26;
}__twi_linectl_reg_t;


typedef struct tag_twi_reg_
{
	__twi_slave_addr_reg_t sla_addr;
	__twi_ex_slave_addr_reg_t ex_sla_addr;
	__twi_data_reg_t data;
	__twi_ctl_reg_t ctl;
	__twi_status_reg_t status;
	__twi_clk_reg_t clk;
	__twi_sr_reg_t soft_rst;
	__twi_efr_reg_t efr;
	__twi_linectl_reg_t line_ctl;

}__twi_reg_t;


#endif

#endif
