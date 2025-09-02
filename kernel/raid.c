//
// Created by os on 8/31/25.
//

#include "raid.h"

static struct RAIDINFO{
    uint diskSz; //disk size is given in blocks!!!
    uint diskNum; //2
    uint blockSz; //1024
    uint init;
    enum RAID_TYPE type;
} raidInfo;

static struct DISK{
    uint isOk;
    uint lastRead;
} disks[DISKS];

//dodati raid stvari idk




uint64 sys_init_raid(void){
    int raid;
    argint(0, &raid);
    return (uint64)init_raid((enum RAID_TYPE) raid);

};

uint64 sys_read_raid(void){
    int blkn;
    argint(0, &blkn);

    uint64 address;
    argaddr(1, &address);

    uchar data[BSIZE];
    if(read_raid(blkn,data) <0) return -1;
    copyout(myproc()->pagetable, address, (char*)data, BSIZE);

    return 0;
};

uint64 sys_write_raid(void){

    int blkn;
    argint(0, &blkn);

    uint64 address;
    argaddr(1, &address);
    uchar data[BSIZE] ;
    copyin(myproc()->pagetable, (char*)data, address, BSIZE);

    return write_raid(blkn,data);
};

uint64 sys_disk_fail_raid(void){
    int diskn;
    argint(0, &diskn);
    return disk_fail_raid(diskn);
};

uint64 sys_disk_repaired_raid(void){
    int diskn;
    argint(0, &diskn);
    return disk_repaired_raid(diskn);
};

uint64 sys_info_raid(void){
    uint64 ablkn, ablks, adskn;
    uint blkn, blks, diskn;
    argaddr(0, &ablkn);
    argaddr(1, &ablks);
    argaddr(2, &adskn);

    if(info_raid(&blkn, &blks, &diskn) < 0){
        return -1;
	}
    struct proc *p = myproc();
    copyout(p->pagetable, ablkn, (char*)&blkn, sizeof(blkn));
    copyout(p->pagetable, ablks, (char*)&blks, sizeof(blks));
    copyout(p->pagetable, adskn, (char*)&diskn, sizeof(diskn));
    return 0;
};

uint64 sys_destroy_raid(void){
    return destroy_raid();
};


int init_raid(enum RAID_TYPE raid){
    raidInfo.type = raid; //raid0
    raidInfo.diskNum = DISKS; //2
    raidInfo.blockSz = BSIZE; //1024
    raidInfo.diskSz = NUM_OF_BLOCKS_PER_DISK; //broj
	raidInfo.init = 1;

    for(int i = 0; i < DISKS; i++){
        disks[i].isOk = 1;
    }
    return 0;
};

int read_raid(int blkn, uchar* data){
    if(raidInfo.init==0) return -1;


    switch(raidInfo.type){
        case RAID0:
            return read_raid0(blkn,data);
        case RAID1:
            //return read_raid1(blkn,data);
        case RAID0_1:
            //return read_raid01(blkn,data);
        case RAID4:
            //return read_raid4(blkn,data);
        case RAID5:
            //return read_raid5(blkn,data);
        default:
            break;
    }
    return -1;
};

int write_raid(int blkn, uchar* data){
    if(raidInfo.init==0) return -1;


    switch(raidInfo.type){
        case RAID0:
            return write_raid0(blkn,data);
        case RAID1:
            //return read_raid1(blkn,data);
        case RAID0_1:
            //return read_raid01(blkn,data);
        case RAID4:
            //return read_raid4(blkn,data);
        case RAID5:
            //return read_raid5(blkn,data);
        default:
            break;
    }
    return -1;
};

int disk_fail_raid(int diskn){
	disks[diskn].isOk=0;
    return 0;
};

int disk_repaired_raid(int diskn){
    disks[diskn].isOk = 1;
    return 0;
};

int info_raid(uint *blkn, uint *blks, uint *diskn){
    if(!raidInfo.init) return -1;

    *blkn = raidInfo.diskSz;
    *blks = raidInfo.blockSz;
    *diskn = raidInfo.diskNum;

    return 0;
};

int destroy_raid(){
    raidInfo.init = 0;
    return 0;
};



int read_raid0(int blkn, uchar* data){

    int d = blkn % raidInfo.diskNum;
    int b = blkn / raidInfo.diskNum;

    if(!disks[d].isOk) return -1;
    if(b >= raidInfo.diskSz) return -2;

    read_block(d+1,b,data);
    return 0;
}
int write_raid0(int blkn, uchar* data){
    int d = blkn % raidInfo.diskNum;
    int b = blkn / raidInfo.diskNum;

    if(!disks[d].isOk) return -1;
    if(b >= raidInfo.diskSz) return -2;

    write_block(d+1,b,data);
    return 0;
}
