#ifndef TPS274C65_H
#define TPS274C65_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

//Status and fault registers, CH_STAT are per-channel
#define TPS274C65_REG_FAULT_TYPE_STAT 		0x00U //Fault type
#define TPS274C65_REG_FAULT_CH_STAT 		0x01U //Which channels experienced a fault?
#define TPS274C65_REG_FAULT_GLOBAL_TYPE 	0x02U //Global fault type
#define TPS274C65_REG_SHRT_VS_CH_STAT 		0x03U //Short to supply
#define TPS274C65_REG_WB_OFF_CH_STAT 		0x04U //Wire break check while channel is off?
#define TPS274C65_REG_WB_ON_CH_STAT 		0x05U //Wire break check while channel is on?
#define TPS274C65_REG_ILIMIT_CH_STAT 		0x06U //Per channel current limit
#define TPS274C65_REG_THERMAL_SD_CH_STAT 	0x07U //Thermal shutdown
#define TPS274C65_REG_THERMAL_WRN_CH_STAT 	0x08U //Thermal warning
#define TPS274C65_REG_RVRS_BLK_CH_STAT 		0x09U //Whether RCB is active?

// Control and config registers
#define TPS274C65_REG_SW_STATE 				0x1DU //Controls the on/off state of each channel
#define TPS274C65_REG_LED_OUT_ON			0x1EU
#define TPS274C65_REG_LED_ERR_ON			0x1FU
#define TPS274C65_REG_DEV_CONFIG3			0x23U
#define TPS274C65_REG_DEV_CONFIG5			0x25U
#define TPS274C65_REG_FAULT_MASK			0x27U
#define TPS274C65_REG_CRC_CONFIG			0x2FU
#define TPS274C65_REG_LED1_4_CTL			0x1EU
#define TPS274C65_REG_LED_5_8_CTL			0x1FU

// Dev config bits
#define TPS274C65_CFG5_FLT_LTCH_DIS			(1U << 0)
#define TPS274C65_CFG5_SW_FS_CFG			(1U << 1)
#define TPS274C65_CFG5_WB_SVS_BLANK0		(1U << 2)
#define TPS274C65_CFG5_WB_SVS_BLANK1		(1U << 3)
#define TPS274C65_CFG5_AUTO_RETRY_DIS		(1U << 4)
#define TPS274C65_CFG5_ADC_EN				(1U << 5)

// FAUKLT_MASK bits
#define TPS274C65_MASK_VSUV					(1U << 0)
#define TPS274C65_MASK_WB_ON				(1U << 1)
#define TPS274C65_MASK_WB_OFF				(1U << 2)
#define TPS274C65_MASK_SHRT_VS				(1U << 3)
#define TPS274C65_MASK_RVRS_BLK				(1U << 4)
#define TPS274C65_MASK_ILIMIT				(1U << 5)
#define TPS274C65_MASK_WD_ERR				(1U << 6)
#define TPS274C65_MASK_SPI_ERR				(1U << 7)

#define TPS274C65_CRC_CFG_CRC_EN 			(1U << 0)
#define TPS274C65_CRC_CFG_D24BIT 			(1U << 1)


typedef struct {
	SPI_HandleTypeDef 	*hspi;
	GPIO_TypeDef 		*cs_port;
	uint16_t 			cs_pin;
	GPIO_TypeDef 		*en_port;
	uint16_t 			en_pin;
	GPIO_TypeDef  		*ready_port;
	uint16_t 			ready_pin;
	GPIO_TypeDef 		*flt_port;
	uint16_t 			flt_pin;
	uint8_t				chip_addr;
	uint8_t 			sw_mask;
} TPS274C65_Handle_t;

typedef struct {
	uint8_t type_stat;
	uint8_t ch_stat;
	uint8_t global_stat;
	uint8_t shrt_vs;
	uint8_t wb_off;
	uint8_t wb_on;
	uint8_t ilimit;
	uint8_t thermal_sd;
	uint8_t thermal_wrn;
	uint8_t rvrs_blk;
} TPS274C65_FaultSnapshot_t;

void TPS274C65_Init(TPS274C65_Handle_t *dev);
void TPS274C65_EnableOutputs(TPS274C65_Handle_t *dev, bool enable);
bool TPS274C65_IsReady(const TPS274C65_Handle_t *dev);
bool TPS274C65_WaitReady(const TPS274C65_Handle_t *dev, uint32_t timeout_ms);
bool TPS274C65_HasFault(const TPS274C65_Handle_t *dev);

HAL_StatusTypeDef TPS274C65_WriteReg(TPS274C65_Handle_t *dev, uint8_t reg, uint8_t value );
HAL_StatusTypeDef TPS274C65_ReadReg(TPS274C65_Handle_t *dev, uint8_t reg, uint8_t *value);
HAL_StatusTypeDef TPS274C65_UpdateBits(TPS274C65_Handle_t *dev,
										uint8_t reg,
										uint8_t clear,
										uint8_t set_mask);

HAL_StatusTypeDef TPS274C65_WriteSwState(TPS274C65_Handle_t *dev, uint8_t mask);
HAL_StatusTypeDef TPS274C65_ToggleChannel(TPS274C65_Handle_t *dev, uint8_t ch_index);

HAL_StatusTypeDef TPS274C65_ReadFaults(TPS274C65_Handle_t *dev, TPS274C65_FaultSnapshot_t *snap);
HAL_StatusTypeDef TPS274C65_ClearFaults(TPS274C65_Handle_t *dev, TPS274C65_FaultSnapshot_t *snap);

HAL_StatusTypeDef TPS274C65_WriteLeds(TPS274C65_Handle_t *dev,
										uint8_t led1_4_mask,
										uint8_t led_5_8_mask);

#endif
