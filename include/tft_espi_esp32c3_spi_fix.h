#pragma once

#include "soc/soc.h"

#if defined(CONFIG_IDF_TARGET_ESP32C3)
#undef REG_SPI_BASE
#define REG_SPI_BASE(i) DR_REG_SPI2_BASE
#endif
