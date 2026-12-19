#ifndef DS18B20_H
#define DS18B20_H

#include <stdint.h>
#include <stdbool.h>

void ds18b20_init(void);
bool ds18b20_start_conversion(void);
bool ds18b20_read_raw(int16_t *raw);
void ds18b20_format_celsius(int16_t raw, char *buf, uint32_t buf_size);

#endif /* DS18B20_H */
