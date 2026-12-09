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

void enable_mouse(void){
    wait_KBC_sendready();
    io_out8(PORT_KEYCMD,KEYCMD_SENDTO_MOUSE);
    wait_KBC_sendready();
    io_out8(PORT_KEYDAT,MOUSECMD_ENABLE);
    return;
}

int mouse_decode(struct MOUSE_DEC *mdec, unsigned char dat){
    if(mdec->phase == 0){
        //マウスの0xfaを待つ
        if(dat == 0xfa) mdec->phase = 1;
        return 0;
    } else if(mdec->phase == 1){
        if((dat & 0xc8) == 0x08){
            mdec->dbuf[0] = dat;
            mdec->phase++;
        }
        return 0;
    } else if(mdec->phase == 2){
        mdec->dbuf[1] = dat;
        mdec->phase++;
        return 0;
    } else if(mdec->phase == 3){
        mdec->dbuf[2] = dat;
        mdec->phase = 1;
        mdec->btn     = mdec->dbuf[0] & 0x07;
        mdec->x       = mdec->dbuf[1];
        mdec->y       = mdec->dbuf[2];
        if((mdec->dbuf[0] & 0x10) != 0){
            mdec->x  |= 0xffffff00;
        }
        if((mdec->dbuf[0] & 0x20) != 0){
            mdec->y  |= 0xffffff00;
        }
        mdec->y *= -1;//マウスのy方向は画面と逆なので整える.

        return 1;//3バイト揃いましたヨ!!
    }

    return -1; //何らかの処理
}
