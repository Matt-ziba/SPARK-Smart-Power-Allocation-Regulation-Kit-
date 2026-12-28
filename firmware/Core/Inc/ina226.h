#ifndef INA226_H
#define INA226_H

#include "stm32g0xx_hal.h"
#include <stdbool.h>
#include <stdint.h>

#define INA226_ADDR_DEFAULT 		(0x40U << 1)

#define INA226_REG_CONFIG			0x00U
#define INA226_REG_SHUNT_V			0x01U
#define INA226_REG_BUS_V			0x02U
#define INA226_REG_POWER			0x03U
#define INA226_REG_CURRENT			0x04U
#define INA226_REG_CALIBRATION  	0x05U
#define INA226_REG_MASK_ENABLE 		0x06U

#define INA226_MODE_TRIGGERED_ALL 	0x0003U
#define INA226_MODE_POWER_DOWN		0x0000U

typedef enum {
	INA226_STATE_UNINIT = 0,
	INA226_STATE_IDLE,
	INA226_STATE_WAIT_CONV,
	INA226_STATE_READ_BUS,
	INA226_STATE_READ_SHUNT,
	INA226_STATE_READ_CURR,
	INA226_STATE_READ_PWR,
	INA226_STATE_DATA_READY,
	INA226_STATE_ERROR
} INA226_State_t;

typedef struct {
	I2C_HandleTypeDef 		*hi2c;
	uint16_t 				dev_addr_7b_shl1; 	//address
	uint16_t 				config_reg; 		//configuration register
	uint16_t 				calibration_reg;	//calibration register
	float 					current_lsb_a; 		//amps per least significant bit

	volatile INA226_State_t state;
	volatile bool 			xfer_done;
	volatile bool			xfer_error;

	uint32_t				conv_start_ms;
	uint32_t				conv_wait_ms;
	uint32_t				last_error_tick;
	uint32_t				error_count;

	uint8_t					tx_buff[3];
	uint8_t					rx_buff[2];
	uint8_t					active_reg;

	int16_t					raw_shunt_v;
	uint16_t				raw_bus_v;
	int16_t					raw_current;
	uint16_t				raw_power;
} INA226_Handle_t;

HAL_StatusTypeDef INA226_Init(INA226_Handle_t *dev,
								I2C_HandleTypeDef *hi2c,
								uint16_t dev_addr_7b_shl1,
								uint16_t config_reg,
								uint16_t calibration_reg,
								float current_lsb_a,
								uint32_t conv_wait_ms);

bool INA226_Trigger(INA226_Handle_t *dev, uint32_t now_ms);
void INA226_Tick(INA226_Handle_t *dev, uint32_t now_ms);

void INA226_OnI2cTxCplt(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c);
void INA226_OnI2cRxCplt(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c);
void INA226_OnI2cError(INA226_Handle_t *dev, I2C_HandleTypeDef *hi2c);

float INA226_BusVolts(const INA226_Handle_t *dev);
float INA226_ShuntMillivolts(const INA226_Handle_t *dev);
float INA226_CurrentAmps(const INA226_Handle_t *dev);
float INA226_PowerWatts(const INA226_Handle_t *dev);

#endif




