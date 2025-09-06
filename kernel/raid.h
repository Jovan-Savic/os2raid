//
// Created by os on 8/31/25.
//

#ifndef XV6_RISCV_OS2_RSICV_RAID_RAID_H
#define XV6_RISCV_OS2_RSICV_RAID_RAID_H
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "spinlock.h"
#include "proc.h"
#include "raid.h"
#include "fs.h"

#define SIZE_OF_DISK_MB 1UL
#define SIZE_OF_DISK_BYTES (SIZE_OF_DISK_MB * 1024UL * 1024UL)
#define NUM_OF_BLOCKS_PER_DISK (SIZE_OF_DISK_BYTES / BSIZE)
#define CONFIGURATION_BLOCK_LOCATION NUM_OF_BLOCKS_PER_DISK-1 //location of a last block

enum RAID_TYPE {RAID0, RAID1, RAID0_1, RAID4, RAID5};

int init_raid(enum RAID_TYPE raid);
int read_raid(int blkn, uchar* data);
int write_raid(int blkn, uchar* data);
int disk_fail_raid(int diskn);
int disk_repaired_raid(int diskn);
int info_raid(uint *blkn, uint *blks, uint *diskn);
int destroy_raid();


//Check bounds & check disks first
//shouldnt be in header, to move soon
int write_raid0(int blkn, uchar* data);
int read_raid0(int blkn, uchar* data);

int write_raid1(int blkn, uchar* data);
int read_raid1(int blkn, uchar* data);

int write_raid01(int blkn, uchar* data);
int read_raid01(int blkn, uchar* data);

int write_raid4(int blkn, uchar* data);
int read_raid4(int blkn, uchar* data);

int write_raid5(int blkn, uchar* data);
int read_raid5(int blkn, uchar* data);

int repaired_raid01(int diskn);
int repaired_raid1(int diskn);
int repaired_raid4(int diskn);
int repaired_raid5(int diskn);
#endif //XV6_RISCV_OS2_RSICV_RAID_RAID_H