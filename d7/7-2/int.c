#include"bootpack.h"

// init PIC
void init_pic(void){
    io_out8(PIC0_IMR,   0xff); // すべての割り込みを受け付けない
    io_out8(PIC1_IMR,   0xff); // すべての割り込みを受け付けない

    io_out8(PIC0_ICW1,  0x11); // エッジトリガーモード
    io_out8(PIC0_ICW2,  0x20); // IRQ0-7は，INT20-27で受ける
    io_out8(PIC0_ICW3,  1 << 2); // PIC1はIRQ2にて接続
    io_out8(PIC0_ICW4,  0x01); // ノンバッファモード

    io_out8(PIC1_ICW1,  0x11);
    io_out8(PIC1_ICW2,  0x28);
    io_out8(PIC1_ICW3,  2);
    io_out8(PIC1_ICW4,  0x01);

    io_out8(PIC0_IMR,   0xfb); // 11111011 PIC1以外はすべて禁止
    io_out8(PIC1_IMR,   0xff); // 11111111 すべての割り込みを受け付け

    return;
}

// PS/2キーボードからの割り込み
void inthandler21(int *esp){
    char s[4];

    struct BOOTINFO *binfo = (struct BOOTINFO *) ADR_BOOTINFO;
    io_out8(PIC0_OCW2, 0x61);
    unsigned char data = io_in8(PORT_KEYDAT);

    mysprintf(s, "%x" , data);
    boxfill8(binfo->vram, binfo->scrnx, COL8_008484, 0, 16, 15, 31);
    putfonts8_asc(binfo->vram, binfo->scrnx, 0, 16, COL8_FFFFFF, s);

    return;
}

// PS/2マウスからの割り込み
void inthandler2c(int *esp){
	struct BOOTINFO *binfo = (struct BOOTINFO *) ADR_BOOTINFO;
	boxfill8(binfo->vram, binfo->scrnx, COL8_000000, 0, 0, 32 * 8 - 1, 15);
	putfonts8_asc(binfo->vram, binfo->scrnx, 0, 0, COL8_FFFFFF, "INT 2C (IRQ-12) : PS/2 mouse");
    while(114514){
		io_hlt();
	}
}

/* PIC0からの不完全割り込み対策 */
void inthandler27(int *esp){
	io_out8(PIC0_OCW2, 0x67); /* IRQ-07受付完了をPICに通知(7-1参照) */
	return;
}
