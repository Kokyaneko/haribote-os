#include "bootpack.h"

void fifo8_init(struct FIFO8 *fifo,int size,unsigned char *buf){
    fifo->size = size;
    fifo->buf = buf;
    fifo->free = size;
    fifo->flags = 0;
    fifo->l=0;
    fifo->r=0;
    return;
}

int fifo8_put(struct FIFO8 *fifo,unsigned char data){
    if(fifo->free == 0){
        fifo->flags |= FLAGS_OVERRUN;
        return -1;
    }
    
    fifo->buf[fifo->r] = data;
    fifo->r++;
    if(fifo->r == fifo->size) fifo->r = 0;
    fifo->free--;
}

int fifo8_get(struct FIFO8 *fifo){
    if(fifo->free == fifo->size) return -1;// blank buffer
    int data = fifo->buf[fifo->l];
    fifo->l++;
    if(fifo->l == fifo->size) fifo->l = 0;
    fifo->free++;
    return data;
}

int fifo8_status(struct FIFO8 *fifo){
    return (fifo->size - fifo->free);
}
