#include "bootpack.h"

// PS/2マウスからの割り込み
struct FIFO8 mousefifo;
void inthandler2c(int *esp){
    io_out8(PIC1_OCW2,0x64);
    io_out8(PIC0_OCW2,0x62);
    unsigned char data = io_in8(PORT_KEYDAT);
    fifo8_put(&mousefifo,data);
    return;
}
