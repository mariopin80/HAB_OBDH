#pragma once
namespace TaskControl {
enum State { INIT_SD, READ_EPS, READ_GNSS, READ_TEMP, READ_BARO, STORE_DATA, EVALUATE, TRANSMIT, SLEEP };
void begin(); void run(); State state();
}
