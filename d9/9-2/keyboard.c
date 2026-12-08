#include "bootpack.h"

// CPUにキーボードコントローラーが追いつくまで待機
void wait_KBC_sendready(void){
    while(114514){
        if((io_in8(PORT_KEYSTA) & KEYSTA_SEND_NOTREADY) == 0) break;
    }
    return;
}

void init_keyboard(void){
    wait_KBC_sendready();
    io_out8(PORT_KEYCMD,KEYCMD_WRITE_MODE);
    wait_KBC_sendready();
    io_out8(PORT_KEYDAT,KBC_MODE);
    return;
}

// PS/2キーボードからの割り込み
struct FIFO8 keyfifo;
void inthandler21(int *esp){
    io_out8(PIC0_OCW2, 0x61);
    unsigned char data = io_in8(PORT_KEYDAT);
    fifo8_put(&keyfifo, data);
    return;
}

// PS/2マウスからの割り込み
struct FIFO8 mousefifo;
void inthandler2c(int *esp){
    io_out8(PIC1_OCW2,0x64);
    io_out8(PIC0_OCW2,0x62);
    unsigned char data = io_in8(PORT_KEYDAT);
    fifo8_put(&mousefifo,data);
    return;
}
