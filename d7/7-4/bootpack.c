#include "bootpack.h"

extern struct KEYBUF keybuf;

void HariMain(void){
    struct BOOTINFO *binfo = (struct BOOTINFO *) 0x0ff0;
	char s[40], mcursor[256];

	init_gdtidt();
	init_pic();
    io_sti();

    init_palette();
    init_screen(binfo->vram, binfo->scrnx, binfo->scrny);
    int mx = (binfo->scrnx - 16) / 2; /* 画面中央になるように座標計算 */
    int my = (binfo->scrny - 28 - 16) /2;
    putfonts8_asc(binfo->vram, binfo->scrnx, 8, 8, COL8_FFFFFF, "ABC 123");
    putfonts8_asc(binfo->vram, binfo->scrnx,31,31, COL8_000000, "Haribote OS");
    putfonts8_asc(binfo->vram, binfo->scrnx,30,30, COL8_FFFFFF, "Haribote OS");
    putfonts8_asc(binfo->vram, binfo->scrnx, 16, 64, COL8_FFFFFF, s);


    init_mouse_cursor8(mcursor, COL8_008484);
    putblock8_8(binfo->vram, binfo->scrnx, 16, 16 ,mx ,my ,mcursor, 16);

    mysprintf(s, "(%d, %d)", mx, my);

    io_out8(PIC0_IMR, 0xf9); /* PIC1とキーボードを許可(11111001) */
    io_out8(PIC1_IMR, 0xef); /* マウスを許可(11101111) */

    // FIFO:pop
    for (;;){
        io_cli();
        if(keybuf.len == 0) io_stihlt();
        else{
            int i=keybuf.data[keybuf.l];
            keybuf.len--; keybuf.l++;
            if(keybuf.l == 32) keybuf.l=0;
            
            io_sti();

            mysprintf(s, "%x", i);
            boxfill8(binfo->vram, binfo->scrnx, COL8_008484, 0, 16, 15, 31);
            putfonts8_asc(binfo->vram, binfo->scrnx, 0, 16, COL8_FFFFFF, s);
        }
    }
}
