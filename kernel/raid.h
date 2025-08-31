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

enum RAID_TYPE {RAID0, RAID1, RAID0_1, RAID4, RAID5};
int init_raid(enum RAID_TYPE raid);
int read_raid(int blkn, uchar* data);
int write_raid(int blkn, uchar* data);
int disk_fail_raid(int diskn);
int disk_repaired_raid(int diskn);
int info_raid(uint *blkn, uint *blks, uint *diskn);

#endif //XV6_RISCV_OS2_RSICV_RAID_RAID_H