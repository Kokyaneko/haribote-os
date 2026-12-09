#include "bootpack.h"

extern struct FIFO8 keyfifo, mousefifo;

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

    enable_mouse();

    unsigned int i = memtest(0x00400000, 0xbfffffff) / (1024 * 1024); //Check 3GB;
    mysprintf(s ,"%d MB", i);
    putfonts8_asc(binfo->vram, binfo->scrnx, 16, 64, COL8_FFFFFF, s);

    io_out8(PIC0_IMR, 0xf9); /* PIC1とキーボードを許可(11111001) */
    io_out8(PIC1_IMR, 0xef); /* マウスを許可(11101111) */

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

unsigned int memtest(unsigned int start, unsigned int end){
    char flg486 = 0;

    // 386 or later model?
    unsigned int eflg = io_load_eflags();
    eflg |= EFLAGS_AC_BIT; // AC-bit = 1
    io_store_eflags(eflg);
    if((eflg & EFLAGS_AC_BIT) != 0) flg486 = 1; //i386以下なら自動で0
    eflg &= ~EFLAGS_AC_BIT;
    io_store_eflags(eflg);

    if(flg486 != 0){
        unsigned int cr0 = load_cr0();
        cr0 |= CR0_CACHE_DISABLE;// キャッシュ禁止
        store_cr0(cr0);
    }

    unsigned int i = memtest_sub(start, end);

    if(flg486 != 0){
        unsigned int cr0 = load_cr0();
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
