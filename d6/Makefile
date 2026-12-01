MAKE    = make -r

# --- チャプター・プレフィックスの指定 ---
A       = 6
B       = 6

PREFIX  = $(A)-$(B)
OSIMAGE = $(PREFIX)-haribote.img
SYSFILE = $(PREFIX)-haribote.sys
BP_C    = $(PREFIX)-bootpack.c
BP_O    = $(PREFIX)-bootpack.o
BP_BIN  = $(PREFIX)-bootpack.bin

# デフォルトの動作
.PHONY: default
default:
	make img

# 1. ipl10.bin のビルド
ipl10.bin: ipl10.asm Makefile
	nasm -f bin ipl10.asm -o ipl10.bin -l ipl10.lst

# 2. asmhead.bin のビルド
asmhead.bin: asmhead.asm Makefile
	nasm -f bin asmhead.asm -o asmhead.bin -l asmhead.lst

# 3. アセンブラ関数 (naskfunc.asm) のオブジェクト化
naskfunc.o: naskfunc.asm Makefile
	nasm -g -f elf32 -o naskfunc.o naskfunc.asm

# 4. フォントデータの生成規則 (makefont.py を使用)
hankaku.c: hankaku.txt makefont.py Makefile
	python3 makefont.py hankaku.txt hankaku.c

hankaku.o: hankaku.c Makefile
	gcc -c -m32 -fno-pie -nostdlib -o hankaku.o hankaku.c

# 5. Cファイルのコンパイル規則
graphic.o: graphic.c set.h Makefile
	gcc -c -m32 -fno-pie -fno-asynchronous-unwind-tables -nostdlib -o graphic.o graphic.c

$(BP_O): $(BP_C) set.h Makefile
	gcc -c -m32 -fno-pie -fno-asynchronous-unwind-tables -nostdlib -o $(BP_O) $(BP_C)

# 6. bootpack.bin のリンク (エントリーポイントは main)
$(BP_BIN): $(BP_O) graphic.o naskfunc.o hankaku.o har.ld Makefile
	ld -m elf_i386 -e main -T har.ld -o $(BP_BIN) $(BP_O) graphic.o naskfunc.o hankaku.o

# 7. システムファイルの結合
$(SYSFILE): asmhead.bin $(BP_BIN) Makefile
	cat asmhead.bin $(BP_BIN) > $(SYSFILE)

# 8. フロッピーディスクイメージの作成 (dd コマンドでセクタ書き込み)
${OSIMAGE}: ipl10.bin $(SYSFILE) Makefile
	dd if=/dev/zero of=${OSIMAGE} bs=512 count=2880 status=none
	dd if=ipl10.bin   of=${OSIMAGE} bs=512 seek=0 conv=notrunc status=none
	dd if=${SYSFILE} of=${OSIMAGE} bs=512 seek=1 conv=notrunc status=none

# --- コマンド群 ---
.PHONY: img
img:
	$(MAKE) ${OSIMAGE}

.PHONY: run
run:
	$(MAKE) img
	qemu-system-i386 -fda ${OSIMAGE} -machine pc

.PHONY: debug
debug:
	$(MAKE) img
	qemu-system-i386 -fda ${OSIMAGE} -machine pc -gdb tcp::10000 -S

.PHONY: clean
clean:
	rm -f *.bin
	rm -f *.sys
	rm -f *.lst
	rm -f *.o
	rm -f hankaku.c

.PHONY: src_only
src_only:
	$(MAKE) clean
	rm -f *.img
