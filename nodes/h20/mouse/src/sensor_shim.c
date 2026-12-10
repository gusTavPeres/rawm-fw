/* Shim: liga a API m54_sensor_* ao driver PAW3950 COMPARTILHADO (common/). */
#include "m54_sensor.h"
#include "paw3950.h"

int m54_sensor_init(void) { return rawm_sensor_init(); }

int m54_sensor_read(int16_t *dx, int16_t *dy)
{
	struct rawm_hid_report r = {0};
	int e = rawm_sensor_read(&r);
	*dx = r.dx; *dy = r.dy;
	return e;
}
