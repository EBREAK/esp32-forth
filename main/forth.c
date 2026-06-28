#include "forth.h"

uint8_t FORTH_RAM[FORTH_RAM_SIZE];

void forth_ppush(struct forth_context *fctx, uint32_t val)
{
	fctx->psp -= sizeof(uint32_t);
	if (fctx->psp < (fctx->ps0 - (sizeof(uint32_t) * FORTH_STACK_DEPTH))) {
		ESP_LOGE(__func__, "FCTX $%08X PARAM STACK OVERFLOW", fctx);
		return;
	}
	*(uint32_t *)fctx->psp = val;
}

uint32_t forth_ppop(struct forth_context *fctx)
{
	uint32_t val = FORTH_BAD_PATTERN;
	if (fctx->psp >= fctx->ps0) {
		ESP_LOGE(__func__, "FCTX $%08X PARAM STACK UNDERFLOW", fctx);
		return val;
	}
	val = *(uint32_t *)fctx->psp;
	fctx->psp += sizeof(uint32_t);
	return val;
}

void forth_rpush(struct forth_context *fctx, uint32_t val)
{
	fctx->rsp -= sizeof(uint32_t);
	if (fctx->rsp < (fctx->rs0 - (sizeof(uint32_t) * FORTH_STACK_DEPTH))) {
		ESP_LOGE(__func__, "FCTX $%08X RETURN STACK OVERFLOW", fctx);
		return;
	}
	*(uint32_t *)fctx->rsp = val;
}

uint32_t forth_rpop(struct forth_context *fctx)
{
	uint32_t val = FORTH_BAD_PATTERN;
	if (fctx->rsp >= fctx->rs0) {
		ESP_LOGE(__func__, "FCTX $%08X RETURN STACK UNDERFLOW", fctx);
		return val;
	}
	val = *(uint32_t *)fctx->rsp;
	fctx->rsp += sizeof(uint32_t);
	return val;
}

uint32_t xt2addr(uint16_t xt)
{
	if ((xt & 1) != 0) {
		return ((xt ^ 1) + ((uint32_t)FORTH_RAM));
	}
	return xt + ((uint32_t)FORTH_ROM_DICT_START);
}

void forth_dump(struct forth_context *fctx)
{
	ESP_LOGI(
		__func__,
		"FCTX $%08X IP $%08X TOS $%08X PSP $%08X RSP $%08X PS0 $%08X RS0 $%08X W $%08X",
		fctx, fctx->ip, fctx->tos, fctx->psp, fctx->rsp, fctx->ps0, fctx->rs0, fctx->w);
}

void forth_task(void *ctx)
{
	struct forth_context *fctx;
	fctx = (struct forth_context *)ctx;
	if (fctx == NULL) {
		ESP_LOGE(__func__, "NO FORTH CONTEXT");
		vTaskDelete(NULL);
		return;
	}
forth_next:
	fctx->w = xt2addr(*(uint16_t *)fctx->ip) - 2;
	fctx->ip += sizeof(uint16_t);
	uint16_t opcode;
	opcode = *(uint16_t *)fctx->w;
	forth_dump(fctx);
	switch (opcode) {
	case FO_NOOP:
		break;
	case FO_HALT:
		ESP_LOGI(__func__, "FCTX $%08X HALT", fctx);
		vTaskDelete(NULL);
		return;
	case FO_EQCHK:
		fctx->w = forth_ppop(fctx);
		if (fctx->w != fctx->tos) {
			ESP_LOGE(__func__,
				 "FCTX $%08X EQCHK FAIL: $%08X != $%08X", fctx,
				 fctx->w, fctx->tos);
			vTaskDelete(NULL);
			return;
		}
		fctx->tos = forth_ppop(fctx);
		break;
	case FO_PZCHK:
		if ((fctx->tos != FORTH_TOS_INIT) || (fctx->psp != fctx->ps0)) {
			ESP_LOGE(
				__func__,
				"FCTX $%08X PZCHK FAIL: TOS $%08X PSP $%08X PS0 $%08X",
				fctx, fctx->tos, fctx->psp, fctx->ps0);
			vTaskDelete(NULL);
			return;
		}
		break;
	case FO_EXIT:
		fctx->ip = forth_rpop(fctx);
		break;
	case FO_CALL:
		forth_rpush(fctx, fctx->ip);
		fctx->ip = fctx->w;
		break;
	default:
		ESP_LOGE(__func__, "FCTX $%08X INVALIDE OPCODE $%04X", fctx,
			 opcode);
		vTaskDelete(NULL);
		return;
	}
	goto forth_next;
}

struct forth_context *forth_task_new(struct forth_context *parent, uint32_t ip)
{
	uint8_t *p;
	uint32_t alloc_size = sizeof(struct forth_context);
	alloc_size += sizeof(uint32_t) * FORTH_STACK_DEPTH; // PARAM STACK SIZE
	alloc_size += sizeof(uint32_t) * FORTH_STACK_DEPTH; // RETURN STACK SIZE
	p = malloc(alloc_size);
	if (p == NULL) {
		ESP_LOGE(__func__, "ALLOC FAIL");
		return NULL;
	}
	struct forth_context *fctx;
	fctx = (struct forth_context *)p;
	p += sizeof(struct forth_context);
	memset(fctx, 0, sizeof(struct forth_context));
	if (parent != NULL) {
		memcpy(fctx, parent, sizeof(struct forth_context));
	}
	fctx->tos = FORTH_TOS_INIT;
	fctx->ip = ip;
	p += sizeof(uint32_t) * FORTH_STACK_DEPTH;
	fctx->ps0 = (uint32_t)p;
	fctx->psp = fctx->ps0;
	p += sizeof(uint32_t) * FORTH_STACK_DEPTH;
	fctx->rs0 = (uint32_t)p;
	fctx->rsp = fctx->rs0;
	if (xTaskCreate(forth_task, NULL, 2048, fctx, tskIDLE_PRIORITY + 1,
			NULL) != pdPASS) {
		ESP_LOGE(__func__, "CREATE FREERTOS TASK FAILED");
		free(fctx);
		return NULL;
	}
	return fctx;
}

void forth_init(void)
{
	ESP_LOGI(__func__, "FORTH ROM DICT: $%08X - $%08X", FORTH_ROM_DICT_START,
		 FORTH_ROM_DICT_END);
	ESP_LOGI(__func__, "FORTH RAM DICT: $%08X - $%08X", FORTH_RAM,
		&FORTH_RAM[FORTH_RAM_SIZE]);
	struct forth_context *fctx_root;
	fctx_root = forth_task_new(NULL, (uint32_t)FORTH_ROM_SELFTEST_START);
	if (fctx_root == NULL) {
		esp_system_abort("FORTH TASK ROOT CREATE FAILED");
	}
	ESP_LOGI(__func__, "FORTH INIT");
}
