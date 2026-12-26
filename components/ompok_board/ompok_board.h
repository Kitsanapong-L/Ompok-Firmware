#pragma once

struct CameraPins {
    int mosi = -1;
    int miso = -1;
    int sck  = -1;
    int cs   = -1;
};

struct RS485Pins {
    int tx = -1;
    int rx = -1;
    int de_re = -1;
};

struct MotorPins {
    int step = -1;
    int dir  = -1;
    int en   = -1;
    int ms1  = -1;
    int ms2  = -1;
    int ms3  = -1;
};

struct BoardProfile {
    const char *name;
    const char *target;

    CameraPins camera;
    RS485Pins rs485;
    MotorPins motor;

    bool configured = false;
};

const BoardProfile& ompok_board_get();

void ompok_board_init();
bool ompok_board_validate();