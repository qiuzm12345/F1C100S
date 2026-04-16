
#ifndef SPI_DEBUG_H
#define SPI_DEBUG_H

/* OSAL提供的打印接口 */
extern  int  OSAL_printf( const char * str, ...);

#define spi__dbg(...)    		(OSAL_printf("SPI:L%d(%s):", __LINE__, __FILE__),    \
									OSAL_printf(__VA_ARGS__))

#define SPI_DEBUG_LEVEL  0

#if(SPI_DEBUG_LEVEL == 0)
#define  SPI_DBG(...)
#elif(SPI_DEBUG_LEVEL == 1)
#define  SPI_DBG    spi__dbg
#endif


typedef struct tag_spi_ctl
{
	__u32 bus_en:1;
	__u32 mode:1;
	__u32 pha:1;
	__u32 pol:1;
	__u32 sspol:1;
	__u32 reserved0:1;
	__u32 lmtf:1;
	__u32 ssctl:1;
	__u32 txfifo_reset:1;
	__u32 rxfifo_reset:1;
	__u32 XCH:1;
	__u32 rapid:1;
	__u32 Chip_Select:2;
	__u32 DDB:1;
	__u32 DHB:1;
	__u32 ss_ctl:1;
	__u32 ss_level:1;
	__u32 TPE:1;
	__u32 delay_sample:1;
	__u32 reserved1:12;
}__spi_ctl_reg;

typedef struct tag_spi_irq_ctl
{
	__u32 RXRD_EN:1;
	__u32 RXHF_EN:1;
	__u32 RXFU_EN:1;
	__u32 RX14F_EN:1;
	__u32 RX34F_EN:1;
	__u32 RXOV_EN:1;
	__u32 RXUN_EN:1;
	__u32 reserved0:1;
	__u32 TXEM_EN:1;
	__u32 TXHE_EN:1;
	__u32 TXFU_EN:1;
	__u32 TX14E_EN:1;
	__u32 TX34E_EN:1;
	__u32 TXOV_EN:1;
	__u32 TXUN_EN:1;
	__u32 reserved1:1;
	__u32 TC_EN:1;
	__u32 SSI_EN:1;
	__u32 reserved2:14;
}__spi_irq_ctl_reg;

typedef struct tag_spi_irq_sta_reg
{
	__u32 RR:1;
	__u32 RHF:1;
	__u32 RF:1;
	__u32 RF14:1;
	__u32 RF34:1;
	__u32 RO:1;
	__u32 RU:1;
	__u32 reserved0:1;
	__u32 TE:1;
	__u32 THE:1;
	__u32 TF:1;
	__u32 TE14:1;
	__u32 TE34:1;
	__u32 TO:1;
	__u32 TU:1;
	__u32 reserved1:1;
	__u32 TC:1;
	__u32 SSI:1;
	__u32 reserved2:14;
}__spi_irq_sta_reg;

typedef struct tag_spi_dma_reg
{
	__u32 RR_DRQ:1;
	__u32 RHF_DRQ:1;
	__u32 RF_DRQ:1;
	__u32 RF14_DRQ:1;
	__u32 RF34_DRQ:1;
	__u32 reserved0:3;
	__u32 TE_DRQ:1;
	__u32 THE_DRQ:1;
	__u32 TNF_DRQ:1;
	__u32 TE14_DRQ:1;
	__u32 TE34_DRQ:1;
	__u32 reserved:19;
}__spi_dma_reg;

typedef struct tag_spi_waitclk_reg
{
	__u32 WCC:16;
	__u32 reserved:16;
}__spi_waitclk_reg;


typedef struct tag_spi_cctl_reg
{
	__u32 CDR2:8;
	__u32 CDR1:4;
	__u32 DRS:1;
	__u32 reserved:19;
}__spi_clk_reg;

typedef struct tag_spi_bc_reg
{
	__u32 BC:24;
	__u32 reserved:8;
}__spi_bc_reg;

typedef struct tag_spi_tc_reg
{
	__u32 WTC:24;
	__u32 reserved:8;
}__spi_tc_reg;

typedef struct tag_spi_fifo_sta_reg
{
	__u32 rx_cnt:7;
	__u32 reserved0:9;
	__u32 tx_cnt:7;
	__u32 reserved1:9;
}__spi_fifo_sta_reg;


typedef struct {
	__spi_ctl_reg ctl;
	__spi_irq_ctl_reg irq_ctl;
	__spi_irq_sta_reg irq_sta;
	__spi_dma_reg dma_ctl;
	__spi_waitclk_reg waitclk;
	__spi_clk_reg clk;
	__spi_bc_reg bc;
	__spi_tc_reg tc;
	__spi_fifo_sta_reg fifo_sta;
} __spi_reg;

#endif

