#include "esp_log.h"
#include "forth.h"

void app_main(void)
{
	forth_init();
	ESP_LOGI(__func__, "ESP32 FORTH");
}
