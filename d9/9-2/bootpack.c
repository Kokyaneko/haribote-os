#include "bootpack.h"

extern struct FIFO8 keyfifo, mousefifo;

struct MOUSE_DEC{
    unsigned char dbuf[3], phase;
    int x,y,btn;
};

void init_keyboard(void);
int mouse_decode(struct MOUSE_DEC *mdec, unsigned char dat);

void HariMain(void){
    struct BOOTINFO *binfo = (struct BOOTINFO *) 0x0ff0;
	char s[40], mcursor[256];

	init_gdtidt();
	init_pic();
    init_keyboard();
    io_sti();

    init_palette();
    init_screen(binfo->vram, binfo->scrnx, binfo->scrny);
    int mx = (binfo->scrnx - 16) / 2; /* 画面中央になるように座標計算 */
    int my = (binfo->scrny - 28 - 16) /2;
    putfonts8_asc(binfo->vram, binfo->scrnx,46,36, COL8_000000, "Haribote OS");
    putfonts8_asc(binfo->vram, binfo->scrnx,45,35, COL8_FFFFFF, "Haribote OS");
    putfonts8_asc(binfo->vram, binfo->scrnx, 16, 64, COL8_FFFFFF, s);


    init_mouse_cursor8(mcursor, COL8_008484);
    putblock8_8(binfo->vram, binfo->scrnx, 16, 16 ,mx ,my ,mcursor, 16);

    mysprintf(s, "(%d, %d)", mx, my);
 	putfonts8_asc(binfo->vram, binfo->scrnx, 0, 0, COL8_FFFFFF, s);

    unsigned int i = memtest(0x00400000, 0xbfffffff) / (1024 * 1024); //Check 3GB;
    mysprintf(s ,"%d MB", i);
    putfonts8_asc(binfo->vram, binfo->scrnx, 16, 64, COL8_FFFFFF, s);

    io_out8(PIC0_IMR, 0xf9); /* PIC1とキーボードを許可(11111001) */
    io_out8(PIC1_IMR, 0xef); /* マウスを許可(11101111) */

    enable_mouse();

    struct MOUSE_DEC mdec;
    char keybuf[32],mousebuf[128];
    fifo8_init(&keyfifo, 32, keybuf);
    fifo8_init(&mousefifo, 128, mousebuf);
    // FIFO:pop
    for (;;){
        io_cli();
        if(fifo8_status(&keyfifo) + fifo8_status(&mousefifo) == 0) io_stihlt();
        else if(fifo8_status(&keyfifo) != 0){
            int i=fifo8_get(&keyfifo);
            io_sti();

            mysprintf(s, "%x", i);
            boxfill8(binfo->vram, binfo->scrnx, COL8_008484, 0, 16, 15, 31);
            putfonts8_asc(binfo->vram, binfo->scrnx, 0, 16, COL8_FFFFFF, s);
        }else if(fifo8_status(&mousefifo) != 0){
            int i=fifo8_get(&mousefifo);
            io_sti();
            if(mouse_decode(&mdec,i) != 0){
                mysprintf(s, "[lcr %d %d]", mdec.x, mdec.y);
                if((mdec.btn & 0x01) != 0) s[1] = 'L';
                if((mdec.btn & 0x02) != 0) s[3] = 'R';
                if((mdec.btn & 0x04) != 0) s[2] = 'C';
                boxfill8(binfo->vram, binfo->scrnx, COL8_008484, 32, 16, 100, 31);
                putfonts8_asc(binfo->vram, binfo->scrnx, 32, 16, COL8_FFFFFF, s);

                // マウス描画
                boxfill8(binfo->vram, binfo->scrnx, COL8_008484, mx, my, mx+15, my+15); // バルス!!!
                mx += mdec.x;
                my += mdec.y;
                if(mx<0) mx=0;
                if(my<0) my=0;
                if(mx>binfo->scrnx-16) mx=binfo->scrnx-16;
                if(my>binfo->scrny-16) my=binfo->scrny-16;
                putblock8_8(binfo->vram, binfo->scrnx, 16, 16, mx, my, mcursor, 16); //(マウスは)何度でも蘇る!!
            }
        }
   }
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

unsigned int memtest(unsigned int start, unsigned int end){
    char flg486 = 0;

    // 386 or later model?
    unsigned char eflg = io_load_eflags();
    eflg |= EFLAGS_AC_BIT; // AC-bit = 1
    io_store_eflags(eflg);
    if((eflg & EFLAGS_AC_BIT) != 0) flg486 = 1; //i386以下なら自動で0
    eflg &= ~EFLAGS_AC_BIT;
    io_store_eflags(eflg);

    if(flg486 != 0){
        unsigned char cr0 = load_cr0();
        cr0 |= CR0_CACHE_DISABLE;// キャッシュ禁止
        store_cr0(cr0);
    }

    unsigned char i = memtest_sub(start, end);

    if(flg486 != 0){
        unsigned char cr0 = load_cr0();
        cr0 &= ~CR0_CACHE_DISABLE;// キャッシュOK
        store_cr0(cr0);
    }

    return i;
}

// データを反転させても読めるか判定
const unsigned int pat0 = 0xaa55aa55, pat1=0x55aa55aa;
unsigned int memtest_sub(unsigned int start, unsigned int end){
    unsigned int i;
    for(i=start;i<=end;i+=0x1000){
        unsigned int *p = (unsigned int *) (i + 0xffc);
        unsigned int old = *p;//チェック前の値
        *p  = pat0;
        *p  ^= 0xffffffff; //反転
        if(*p != pat1){
not_memory:
           *p = old;
           break;
         }
         *p ^= 0xffffffff; //反転
         if(*p != pat0) goto not_memory;
         *p = old;//チェック前の値を返す
     }

     return i;
}
