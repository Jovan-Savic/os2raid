//
// Created by os on 8/31/25.
//

#include "raid.h"

//dodati raid stvari idk


int sys_init_raid(void){
    int raid;
    argint(0, &raid);
    return init_raid(raid);
};

int sys_read_raid(void){


return 0;
};

int sys_write_raid(void){


    return 0;
};

int sys_disk_fail_raid(void){


    return 0;
};

int sys_disk_repaired_raid(void){


    return 0;
};

int sys_info_raid(void){


    return 0;
};

int sys_destroy_raid(void){


    return 0;
};


int init_raid(enum RAID_TYPE raid){
    return 0;
};

int read_raid(int blkn, uchar* data){
    return 0;
};

int write_raid(int blkn, uchar* data){
    return 0;
};

int disk_fail_raid(int diskn){
    return 0;
};

int disk_repaired_raid(int diskn){
    return 0;
};

int info_raid(uint *blkn, uint *blks, uint *diskn){
    return 0;
};

int destroy_raid(){
    return 0;
};
