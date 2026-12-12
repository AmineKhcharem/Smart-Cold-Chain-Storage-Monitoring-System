#ifndef SERIAL_CLI_H
#define SERIAL_CLI_H

#include <Arduino.h>
#include "storage_log.h"

void serialCliInit();
void serialCliUpdate(SystemConfig& cfg, uint32_t nowMs);

#endif
