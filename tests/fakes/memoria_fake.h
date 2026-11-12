#ifndef MEMORIA_FAKE_H
#define MEMORIA_FAKE_H
#include "memoria.h"
extern uint8_t mem_fake_bytes[2048];
extern int mem_fake_cut_words,mem_fake_fail_read_at;
extern unsigned mem_fake_reads,mem_fake_writes,mem_fake_erases;
extern bool mem_fake_partial_erase,mem_fake_corrupt_write;
extern driver_status_t mem_fake_init_status;
void mem_fake_reset(void);
#endif
