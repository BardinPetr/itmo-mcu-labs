#include "extender.h"

#include <board.h>
#include <stm32f4xx_hal_def.h>


static HAL_StatusTypeDef pca_reg_read(uint16_t dev, PCARegisterId reg, uint8_t *buf) {
    return HAL_I2C_Mem_Read(&hi2c, dev | 1, reg, I2C_MEMADD_SIZE_8BIT, buf, 1, 100);
}

static HAL_StatusTypeDef pca_reg_write(uint16_t dev, PCARegisterId reg, uint8_t data) {
    return HAL_I2C_Mem_Write(&hi2c, dev & 0xFFFE, reg, I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

HAL_StatusTypeDef pca_read(uint16_t dev, uint8_t *buf) {
    return pca_reg_read(dev, PCA_REG_IN, buf);
}

HAL_StatusTypeDef pca_write(uint16_t dev, uint8_t out) {
    return pca_reg_write(dev, PCA_REG_OUT, out);
}

HAL_StatusTypeDef pca_pin_mode(uint16_t dev, uint8_t direction) {
    return pca_reg_write(dev, PCA_REG_DIRECTION, direction);
}

HAL_StatusTypeDef pca_pin_polarity(uint16_t dev, uint8_t polarity) {
    return pca_reg_write(dev, PCA_REG_POLARITY, polarity);
}

HAL_StatusTypeDef pcf_write(uint8_t data) {
    return HAL_I2C_Master_Transmit(&hi2c, KB_I2C_ADDRESS, &data, 1, 100);
}

HAL_StatusTypeDef pcf_read(uint8_t *data) {
    return HAL_I2C_Master_Receive(&hi2c, KB_I2C_ADDRESS, data, 1, 100);
}
