#include "tps274c65.h"

static void cs_low(const TPS274C65_Handle_t *dev) {
	HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_RESET);
}

static void cs_high(const TPS274C65_Handle_t *dev) {
	HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_SET);
}

static uint8_t build_cmd_byte(const TPS274C65_Handle_t *dev, bool is_write, uint8_t sw_mask) {
	uint8_t addr = (uint8_t)((dev->chip_addr & 0x07U) << 5);
	uint8_t rw = is_write ? (1U << 4) : 0U;
	uint8_t sw = (uint8_t)(sw_mask & 0x0FU);
	return (uint8_t)(addr | rw | sw);
}

void TPS274C65_Init(TPS274C65_Handle_t *dev) {
	dev->sw_mask = 0x00U;
	cs_high(dev);
	TPS274C65_EnableOutputs(dev, true);
}

void TPS274C65_EnableOutputs(TPS274C65_Handle_t *dev, bool enable) {
	HAL_GPIO_WritePin(dev->en_port, dev->en_pin, enable ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool TPS274C65_IsReady(const TPS274C65_Handle_t *dev) {
	if (dev->ready_port == NULL) {
		return true;
	}
	return (HAL_GPIO_ReadPin(dev->ready_port, dev->ready_pin) == GPIO_PIN_RESET);
}

bool TPS274C65_WaitReady(const TPS274C65_Handle_t *dev, uint32_t timeout_ms) {
	uint32_t start = HAL_GetTick();
	while (!TPS274C65_IsReady(dev)) {
		if ((HAL_GetTick() - start) >= timeout_ms) {
			return false;
		}
	}
	return true;
}

bool TPS274C65_HasFault(const TPS274C65_Handle_t *dev) {
	if (dev->flt_port == NULL) {
		return false;
	}
	return (HAL_GPIO_ReadPin(dev->flt_port, dev->flt_pin) == GPIO_PIN_RESET);
}

HAL_StatusTypeDef TPS274C65_WriteReg(TPS274C65_Handle_t *dev, uint8_t reg, uint8_t value) {
	uint8_t tx[3] = {
			build_cmd_byte(dev, true, dev->sw_mask),
			(uint8_t)(reg & 0x7FU),
			value
	};

	cs_low(dev);
	HAL_StatusTypeDef status = HAL_SPI_Transmit(dev->hspi, tx, 3U, 50U);
	cs_high(dev);

	if((status == HAL_OK) && ((reg & 0x7FU) == TPS274C65_REG_SW_STATE)) {
		dev->sw_mask = (uint8_t)(value & 0x0FU);
	}
	return status;
}

HAL_StatusTypeDef TPS274C65_ReadReg(TPS274C65_Handle_t *dev, uint8_t reg, uint8_t *value) {
	if (value == NULL) {
		return HAL_ERROR;
	}

	uint8_t tx[3] = {
			build_cmd_byte(dev, false, dev->sw_mask),
			(uint8_t)(reg & 0x7FU),
			0x00U
	};

	uint8_t rx[3] = {0};

	cs_low(dev);
	HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(dev->hspi, tx, rx, 3U, 50U);
	cs_high(dev);

	if (status == HAL_OK) {
		*value = rx[2];
	}
	return status;
}

HAL_StatusTypeDef TPS274C65_UpdateBits(TPS274C65_Handle_t *dev,
										uint8_t reg,
										uint8_t clear_mask,
										uint8_t set_mask) {
	uint8_t current = 0U;
	HAL_StatusTypeDef st = TPS274C65_ReadReg(dev, reg, &current);
	if (st != HAL_OK) {
		return st;
	}

	uint8_t updated = (uint8_t)((current & (uint8_t)~clear_mask) | set_mask);
	return TPS274C65_WriteReg(dev, reg, updated);
}


HAL_StatusTypeDef TPS274C65_WriteSwState(TPS274C65_Handle_t *dev, uint8_t mask) {
	uint8_t next_mask = (uint8_t)(mask & 0x0FU);
	uint8_t tx[3] = {
			build_cmd_byte(dev, true, next_mask),
			TPS274C65_REG_SW_STATE,
			next_mask
	};

	cs_low(dev);
	HAL_StatusTypeDef status = HAL_SPI_Transmit(dev->hspi, tx, 3U, 50U);
	cs_high(dev);

	if (status == HAL_OK) {
		dev->sw_mask = next_mask;
	}
	return status;
}

HAL_StatusTypeDef TPS274C65_ToggleChannel(TPS274C65_Handle_t *dev, uint8_t ch_index) {
	if (ch_index >= 4U) {
		return HAL_ERROR;
	}
	uint8_t next_mask = (uint8_t)(dev->sw_mask ^ (1U << ch_index));
	return TPS274C65_WriteSwState(dev, next_mask);
}

HAL_StatusTypeDef TPS274C65_WriteLeds(TPS274C65_Handle_t *dev, uint8_t led1_4_mask, uint8_t led_5_8_mask) {
	HAL_StatusTypeDef st = TPS274C65_WriteReg(dev, TPS274C65_REG_LED1_4_CTL, (uint8_t)(led1_4_mask & 0x0FU));

	if (st != HAL_OK) {
		return st;
	}
	return TPS274C65_WriteReg(dev, TPS274C65_REG_LED_5_8_CTL, (uint8_t)(led_5_8_mask & 0x0FU));
}

HAL_StatusTypeDef TPS274C65_ReadFaults(TPS274C65_Handle_t *dev, TPS274C65_FaultSnapshot_t *snap) {
	TPS274C65_FaultSnapshot_t local = {0};
	HAL_StatusTypeDef st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_FAULT_TYPE_STAT, 		&local.type_stat);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_FAULT_CH_STAT, 		&local.ch_stat);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_FAULT_GLOBAL_TYPE, 	&local.global_stat);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_SHRT_VS_CH_STAT, 		&local.shrt_vs);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_WB_OFF_CH_STAT, 		&local.wb_off);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_WB_ON_CH_STAT, 		&local.wb_on);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_ILIMIT_CH_STAT, 		&local.ilimit);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_THERMAL_SD_CH_STAT, 	&local.thermal_sd);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_THERMAL_WRN_CH_STAT, 	&local.thermal_wrn);
	if (st != HAL_OK) return st;

	st = TPS274C65_ReadReg(dev, TPS274C65_REG_RVRS_BLK_CH_STAT, 	&local.rvrs_blk);
	if (st != HAL_OK) return st;

	if (snap != NULL) {
		*snap = local;
	}
	return HAL_OK;
}

HAL_StatusTypeDef TPS274C65_ClearFaults(TPS274C65_Handle_t *dev, TPS274C65_FaultSnapshot_t *snap) {
	return TPS274C65_ReadFaults(dev, snap);
}
