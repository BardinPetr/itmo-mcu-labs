#ifndef EXTENDER_H
#define EXTENDER_H
#include "io.h"

typedef enum {
    PCA_REG_IN = 0x00,
    PCA_REG_OUT = 0x01,
    PCA_REG_POLARITY = 0x02,
    PCA_REG_DIRECTION = 0x03
} PCARegisterId;

extern I2C_HandleTypeDef hi2c;

HAL_StatusTypeDef pcf_write(uint8_t data);

HAL_StatusTypeDef pcf_read(uint8_t *data);

HAL_StatusTypeDef pca_write(uint16_t dev, uint8_t out);

HAL_StatusTypeDef pca_read(uint16_t dev, uint8_t *buf);

HAL_StatusTypeDef pca_pin_mode(uint16_t dev, uint8_t direction);

HAL_StatusTypeDef pca_pin_polarity(uint16_t dev, uint8_t polarity);

#endif
