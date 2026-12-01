//naskfunc.asmとリンク
//割り込みの実装

#include "set.h"

void init_mouse_cursor8(char *mouse,char bc);
void putblock8_8(char *vram,int vxsize,int pxsize,int pysize,int px0,int py0,char *buf,int bxsize);

void init_gdtidt(void);
void set_segmdesc(struct SEGMENT_DESCRIPTOR *sd, unsigned int limit, int base, int ar);
void set_gatedesc(struct GATE_DESCRIPTOR *gd, int offset, int selector, int ar);
void init_pic(void);

void main(void){
    init_palette();
    struct BOOTINFO *binfo;
    binfo = (struct BOOTINFO *) ADR_BOOTINFO;
 
    init_gdtidt();
	init_pic();
    io_sti();

    init_palette();
    init_screen(binfo->vram,binfo->scrnx,binfo->scrny);
    putfont8_asc(binfo->vram,binfo->scrnx,8,8,COL8_FFFFFF, "ABC 123" );
    putfont8_asc(binfo->vram,binfo->scrnx,30,30,COL8_000000, "Haribote OS" );
    putfont8_asc(binfo->vram,binfo->scrnx,31,31,COL8_FFFFFF, "Haribote OS" );//make string 3D

    char mcursor[256];
    init_mouse_cursor8(mcursor,COL8_008484);
    int mx = (binfo->scrnx)/2;
    int my = (binfo->scrny)/2;
    putblock8_8(binfo->vram,binfo->scrnx,16,16,mx,my,mcursor,16);

    io_out8(PIC1_IMR, 0xef); /* マウスを許可(11101111) */
    io_out8(PIC0_IMR, 0xf9); /* PIC1とキーボードを許可(11111001) */

    while(11!=14){
        io_hlt();
    }
}

void init_mouse_cursor8(char *mouse,char bc){
    static char cursor[16][16] = {
        "************....",
        "*OOOOOOOOOO*....",
        "*OOOOOOOOOO*....",
        "*OOOOOOOOO*.....",
        "*OOOOOOOO*......",
        "*OOOOOOO*.......",
        "*OOOOOOO*.......",
        "*OOOOOOOO*......",
        "*OOOO**OOO*.....",
        "*OOO*..*OOO*....",
        "*OO*....*OOO*...",
        "***......*OOO*..",
        ".*........*OOO*.",
        "...........*OOO*",
        "............*OO*",
        ".............***"
    };
    for(int i=0;i<16;i++){
        for(int j=0;j<16;j++){
            if(cursor[i][j] == '*') mouse[i*16+j] = COL8_000000;
            if(cursor[i][j] == 'O') mouse[i*16+j] = COL8_FFFFFF;
            if(cursor[i][j] == '.') mouse[i*16+j] = bc;
        }
    }
    return;
}

void putblock8_8(char *vram,int vxsize,int pxsize,int pysize,int px0,int py0,char *buf,int bxsize){
    for(int i=0;i<pysize;i++){
        for(int j=0;j<pxsize;j++) vram[(py0+i)*vxsize+(px0+j)] = buf[i*bxsize + j];
    }
    return;
}

void init_gdtidt(void){
    struct SEGMENT_DESCRIPTOR *gdt = (struct SEGMENT_DESCRIPTOR *) ADR_GDT;
    struct GATE_DESCRIPTOR    *idt = (struct GATE_DESCRIPTOR    *) ADR_IDT;

    // init GDT
    for(int i=0;i<=LIMIT_GDT/8;i++){
        set_segmdesc(gdt + i,0,0,0);
    }
    set_segmdesc(gdt + 1,0xffffffff,0x00000000,AR_DATA32_RW);
    set_segmdesc(gdt + 2,0x0007ffff,0x00280000,AR_CODE32_ER);
    load_gdtr(LIMIT_GDT, ADR_GDT);

    // init IDT
    for (int i = 0; i <= LIMIT_IDT / 8; i++){
        set_gatedesc(idt + i, 0,0,0);
    }
    for(int i=0;i<=LIMIT_IDT/8;i++){
        set_gatedesc(idt+i,0,0,0);
    }
    load_idtr(LIMIT_IDT, ADR_IDT);

    set_gatedesc(idt+0x21, (int) asm_inthandler21, 2*8, AR_INTGATE32);
    set_gatedesc(idt+0x2c, (int) asm_inthandler2c, 2*8, AR_INTGATE32);

    return;
}
void set_segmdesc(struct SEGMENT_DESCRIPTOR *sd, unsigned int limit, int base, int ar){
    if(limit > 0xfffff){
        ar |= 0x8000;
        limit /= 0x1000;
    }
    sd->limit_low       = limit & 0xffff;
    sd->base_low        = base & 0xffff;
    sd->base_mid        = (base >> 16) & 0xff;
    sd->access_right    = ar & 0xff;
    sd->limit_high      = ((limit >> 16) & 0x0f) | ((ar >> 8) & 0xf0);
    sd->base_high       = (base >> 24) & 0xff;
    return;
}

void set_gatedesc(struct GATE_DESCRIPTOR *gd, int offset, int selector, int ar){
    gd->offset_low      = offset & 0xffff;
    gd->selector        = selector;
    gd->dw_count        = (ar >> 8) & 0xff;
    gd->access_right    = ar & 0xff;
    gd->offset_high     = (offset >> 16) & 0xffff;
    return;
}

void init_pic(void){
    io_out8(PIC0_IMR,   0xff);//すべての割り込みを受け付けない
    io_out8(PIC1_IMR,   0xff);//すべての割り込みを受け付けない

    io_out8(PIC0_ICW1,  0x11);//エッジトリガモード
    io_out8(PIC0_ICW2,  0x20);
    io_out8(PIC0_ICW3,  1 << 2);
    io_out8(PIC0_ICW4,  0x01);

    io_out8(PIC1_ICW1,  0x11);//エッジトリガモード
    io_out8(PIC1_ICW2,  0x28);
    io_out8(PIC1_ICW3,  2   );
    io_out8(PIC1_ICW4,  0x01);

    io_out8(PIC0_IMR,   0xfb);
    io_out8(PIC1_IMR,   0xff);

    return;
}

void inthandler21(int *esp){
    struct BOOTINFO *binfo = (struct BOOTINFO *) ADR_BOOTINFO;
    io_in8(0x60);
    boxfill8(binfo->vram,binfo->scrnx,COL8_000000,0,0,32*8-1,15);
    putfont8_asc(binfo->vram,binfo->scrnx,0,0,COL8_FFFFFF,"INT 21(IRQ-1) : PS/2 keyboard");
 
    //EOI
    io_out8(PIC0_OCW2, 0x61);

    return;
}

void inthandler2c(int *esp){
	struct BOOTINFO *binfo = (struct BOOTINFO *) ADR_BOOTINFO;
	boxfill8(binfo->vram, binfo->scrnx, COL8_FFFFFF, 0, 0, 32 * 8 - 1, 15);
	putfont8_asc(binfo->vram, binfo->scrnx, 0, 0, COL8_000000, "INT 2C (IRQ-12) : PS/2 mouse");
    io_out8(PIC1_OCW2, 0x63);
    io_out8(PIC0_OCW2, 0x62);

    return;
}

void inthandler27(int *esp){
    io_out8(PIC0_OCW2, 0x67); /* IRQ-07受付完了をPICに通知 */
    return;
}
