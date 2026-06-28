#pragma once

#include "forth_defs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"

struct forth_context {
	uint32_t ip;
	uint32_t w;
	uint32_t tos;
	uint32_t psp;
	uint32_t rsp;
	uint32_t ps0;
	uint32_t rs0;
};

extern void forth_init(void);


extern uint8_t FORTH_ROM_DICT_START[];
extern uint8_t FORTH_ROM_DICT_END[];
extern uint8_t FORTH_ROM_SELFTEST_START[];
extern uint8_t FORTH_ROM_SELFTEST_END[];
