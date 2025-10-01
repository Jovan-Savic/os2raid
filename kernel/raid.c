//
// Created by os on 8/31/25.
//

#include "raid.h"

static struct RAIDINFO{
    uint diskSz; //disk size is given in blocks
    uint diskNum; //2
    uint blockSz; //1024
    uint init;	//0 or 1
    enum RAID_TYPE type; // Raid0, Raid1, Raid01, Raid4 & Raid5
} raidInfo;

static struct DISK{
    uint isOk;
    struct sleeplock lock;
} disks[DISKS];

struct sleeplock raidlock;

struct raidblock {
    enum RAID_TYPE type;
    uint diskNum; 
    uint blockSz;
    uint diskSz;
    uint isOk;
};

static inline long parse_size(const char *s) {
    long val = 0;

    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        s++;
    }

    if (*s == 'K' || *s == 'k')
        val *= 1024L;
    else if (*s == 'M' || *s == 'm')
        val *= 1024L * 1024L;
    else if (*s == 'G' || *s == 'g')
        val *= 1024L * 1024L * 1024L;
    else if (*s != '\0') {
        return -1;
    }

    return val;
}
//sys_ functions reserved for fetching args
uint64 sys_init_raid(void){
    int raid;
    argint(0, &raid);
    return (uint64)init_raid((enum RAID_TYPE) raid);

}

uint64 sys_read_raid(void){
    int blkn;
    argint(0, &blkn);

    uint64 address;
    argaddr(1, &address);

    uchar data[BSIZE];
    if(read_raid(blkn,data) <0) return -1;
    copyout(myproc()->pagetable, address, (char*)data, BSIZE);

    return 0;
}

uint64 sys_write_raid(void){

    int blkn;
    argint(0, &blkn);

    uint64 address;
    argaddr(1, &address);
    uchar data[BSIZE] ;
    copyin(myproc()->pagetable, (char*)data, address, BSIZE);

    return write_raid(blkn,data);
}

uint64 sys_disk_fail_raid(void){
    int diskn;
    argint(0, &diskn);
    return disk_fail_raid(diskn);
}

uint64 sys_disk_repaired_raid(void){
    int diskn;
    argint(0, &diskn);
    return disk_repaired_raid(diskn);
}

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
}

uint64 sys_destroy_raid(void){
    return destroy_raid();
}

//==================================================================================================
//Indexing disks from 0 to DISKS-1, hence diskn-1
//read_block and write_block see disk0 reserved for userprogs, hence +1

void save_raidblock(void) {
    struct raidblock rb;

    rb.type = raidInfo.type;
    rb.diskNum = raidInfo.diskNum;
    rb.blockSz = raidInfo.blockSz;
    rb.diskSz  = raidInfo.diskSz;

    uchar * buf = kalloc();
    memset(buf, 0, BSIZE);

    for (int i = 0; i < raidInfo.diskNum; i++) {
        rb.isOk = disks[i].isOk;
        memmove(buf, &rb, sizeof(rb));
        write_block(i+1, LAST_BLOCK, buf);
    }
    kfree(buf);
}

int load_raidblock(void) {
    struct raidblock rb;
    uchar * buf = kalloc();
    int f =-1;
    for (int i = 0; i < DISKS; i++) {

        read_block(i + 1, LAST_BLOCK, buf);
        memmove(&rb, buf, sizeof(rb));
        disks[i].isOk = rb.isOk;
        if (!disks[i].isOk) continue;
        raidInfo.type    = rb.type;
        raidInfo.diskNum = rb.diskNum;
        raidInfo.blockSz = rb.blockSz;
        raidInfo.diskSz  = rb.diskSz;
        raidInfo.init    = 1;
        f=0;
    }

	initsleeplock(&raidlock, "raidlock");
    for(int i = 0; i < DISKS; i++){
        initsleeplock(&disks[i].lock, "disklock");
        disks[i].isOk = 1;
    }
    kfree(buf);
    return f;
}


int init_raid(enum RAID_TYPE raid){
    raidInfo.type = raid; //raid0
    raidInfo.diskNum = DISKS; //2
    raidInfo.blockSz = BSIZE; //1024
    raidInfo.diskSz = USER_BLOCKS_PER_DISK; //1023
	raidInfo.init = 1;
	printf("disk size %d", USER_BLOCKS_PER_DISK);
	initsleeplock(&raidlock, "raidlock");
    for(int i = 0; i < DISKS; i++){
        initsleeplock(&disks[i].lock, "disklock");
        disks[i].isOk = 1;
    }
    acquiresleep(&raidlock);
   for(int i = 0; i < raidInfo.diskNum; i++) acquiresleep(&disks[i].lock);

    save_raidblock();

    for(int i = raidInfo.diskNum-1; i >=0 ; i--) releasesleep(&disks[i].lock);
    releasesleep(&raidlock);
    return 0;
}

int info_raid(uint *blkn, uint *blks, uint *diskn){

    if (!raidInfo.init) {
        if (load_raidblock() < 0) {
            printf("RAID load failed\n");
            return -1;
        }
    }

	acquiresleep(&raidlock);
    *blkn = raidInfo.diskSz;
    *blks = raidInfo.blockSz;
    *diskn = raidInfo.diskNum;
    releasesleep(&raidlock);
    return 0;
}

int destroy_raid(){
    acquiresleep(&raidlock);
    raidInfo.init = 0;

   for(int i = 0; i < raidInfo.diskNum; i++) acquiresleep(&disks[i].lock);
    save_raidblock();
    for(int i = raidInfo.diskNum-1; i >=0 ; i--) releasesleep(&disks[i].lock);
   releasesleep(&raidlock);
    return 0;

}

int disk_fail_raid(int diskn){

      acquiresleep(&raidlock);
      int blocks = raidInfo.diskSz;

      uchar *buf = kalloc();
      memset(buf, 0, BSIZE);
      printf("Breaking disk no%d \n", diskn-1);
      acquiresleep(&disks[diskn-1].lock);
       for(int j=0; j <blocks;j++){
                write_block(diskn,j,buf);
            }
	  disks[diskn-1].isOk= 0;
      releasesleep(&disks[diskn-1].lock);

    save_raidblock();

    releasesleep(&raidlock);

    kfree(buf);
    return 0;
}

//==================================================================================================
int read_raid(int blkn, uchar* data){


    if (!raidInfo.init) {
        if (load_raidblock() < 0) {
            printf("RAID load failed\n");
            return -1;
        }
    }

	acquiresleep(&raidlock);
    enum RAID_TYPE type = raidInfo.type;
    releasesleep(&raidlock);

    switch(type){
        case RAID0:
            return read_raid0(blkn,data);
        case RAID1:
            return read_raid1(blkn,data);
        case RAID0_1:
            return read_raid01(blkn,data);
        case RAID4:
            return read_raid4(blkn,data);
        case RAID5:
            return read_raid5(blkn,data);
        default:
            break;
    }
    return -1;
}

int read_raid0(int blkn, uchar* data){

    acquiresleep(&raidlock);
    int d = blkn % raidInfo.diskNum;
    int b = blkn / raidInfo.diskNum;
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

    acquiresleep(&disks[d].lock);
    if(!disks[d].isOk) {  releasesleep(&disks[d].lock); return -1;}

     if(b >= blocks || b<0) {releasesleep(&disks[d].lock); return -2; }
    printf(" Read from disk %d \n", d);
    read_block(d+1,b,data);
    releasesleep(&disks[d].lock);

    return 0;
}

int read_raid1(int blkn, uchar* data){

    acquiresleep(&raidlock);
    int numOfDisks = raidInfo.diskNum/2;
	int blocks = raidInfo.diskSz;
	int b = blkn % blocks;
	int d = blkn/blocks;
	int copyDisk= (d+numOfDisks) % raidInfo.diskNum;
    releasesleep(&raidlock);

	if(d >= numOfDisks || b<0) return -2;

        acquiresleep(&disks[d].lock);
		if(disks[d].isOk){
			read_block(d+1,b,data);
			printf(" Read from disk %d \n", d);
            releasesleep(&disks[d].lock);
			return 0;
		}else if(disks[copyDisk].isOk){
        releasesleep(&disks[d].lock);

        acquiresleep(&disks[copyDisk].lock);
	    read_block(copyDisk+1,b,data);
	    printf(" Read from disk %d \n", copyDisk);
        releasesleep(&disks[copyDisk].lock);
	    return 0;
	}
	// All raid1 disks are broken
    return -1;
}

int read_raid01(int blkn, uchar* data){

    acquiresleep(&raidlock);
	int stripelen = raidInfo.diskNum/2;
	int b = blkn/stripelen;
	int d = blkn%stripelen;
	int copyDisk= (d+stripelen) % raidInfo.diskNum;
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

	if(b >= blocks || b<0) return -2;


    acquiresleep(&disks[d].lock);

	if(disks[d].isOk){
        printf(" Read from disk %d \n", d);
	    read_block(d+1,b,data);
    releasesleep(&disks[d].lock);
	    return 0;
	}
	else if(disks[copyDisk].isOk){
        releasesleep(&disks[d].lock);

        acquiresleep(&disks[copyDisk].lock);
	    read_block(copyDisk+1,b,data);
	    printf(" Read from disk %d \n", copyDisk);
        releasesleep(&disks[copyDisk].lock);
	    return 0;
	}

    return -1;
}

int read_raid4(int blkn, uchar* data){

    acquiresleep(&raidlock);
    int dataDisks = raidInfo.diskNum - 1;
    int d = blkn % dataDisks;
    int b = blkn / dataDisks;
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

    if(b >= blocks || b < 0) return -2;

    acquiresleep(&disks[d].lock);
    if(disks[d].isOk) {
       printf(" Read from disk %d \n", d);
      read_block(d+1, b, data);
    releasesleep(&disks[d].lock);
      return 0;
    }
    else {
        printf(" Parity read from disk %d \n", d);
        releasesleep(&disks[d].lock);
         for(int i = 0; i < raidInfo.diskNum; i++) acquiresleep(&disks[i].lock);

        uchar * buf = kalloc();
        memset(data, 0, BSIZE);


        for(int i = 0; i < dataDisks+1; i++) {
            if(i == d) continue;
            if(!disks[i].isOk) {
              kfree(buf);
              for(int k = raidInfo.diskNum-1; k >=0 ; k--) releasesleep(&disks[k].lock);
          return -1;
        }
        read_block(i+1, b, buf);
        for(int j = 0; j < BSIZE; j++)
            data[j] ^= buf[j];
        }

        for(int i = raidInfo.diskNum-1; i >=0 ; i--) releasesleep(&disks[i].lock);
        kfree(buf);
        return 0;
    }
}

int read_raid5(int blkn, uchar *data){

    acquiresleep(&raidlock);
    int dataDisks = raidInfo.diskNum - 1;// 3 [0,1,2,3]
    int stripe = blkn / dataDisks; //9/3 = 3 [0-1024]
    int d = blkn % dataDisks; // 9%3 = 0 [0,1,2]
    int parityBlock = stripe % raidInfo.diskNum;// [0,1,2,3]
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

     if(d >= parityBlock) {
      d++;
    }

    if(stripe >= blocks || stripe < 0) return -2; //ok

    acquiresleep(&disks[d].lock);
    if(disks[d].isOk){ //
      printf(" Read from disk %d \n", d);
      read_block(d+1, stripe, data);
      releasesleep(&disks[d].lock);
      return 0;
    }else{
      releasesleep(&disks[d].lock);
       for(int i = 0; i < raidInfo.diskNum; i++) acquiresleep(&disks[i].lock);

      printf(" Parity read from disk %d \n", d);
      uchar * buf = kalloc();
      memset(data, 0, BSIZE);

    for(int i = 0; i < raidInfo.diskNum; i++){
        if(i == d) continue;
        if(!disks[i].isOk) {
          kfree(buf);
          for(int k = raidInfo.diskNum-1; k >=0 ; k--) releasesleep(&disks[k].lock);
          return -1;
        }
        read_block(i+1, stripe, buf);
        for(int j = 0; j < BSIZE; j++)
            data[j] ^= buf[j];

    }


    for(int i = raidInfo.diskNum-1; i >=0 ; i--) releasesleep(&disks[i].lock);
    kfree(buf);
    return 0;
    }
}
//==================================================================================================
int write_raid(int blkn, uchar* data){

    if (!raidInfo.init) {
        if (load_raidblock() < 0) {
            printf("RAID load failed\n");
            return -1;
        }
    }
	acquiresleep(&raidlock);
    enum RAID_TYPE type = raidInfo.type;
    releasesleep(&raidlock);

    switch(type){
        case RAID0:
            return write_raid0(blkn,data);
        case RAID1:
            return write_raid1(blkn,data);
        case RAID0_1:
            return write_raid01(blkn,data);
        case RAID4:
            return write_raid4(blkn,data);
        case RAID5:
            return write_raid5(blkn,data);
        default:
            break;
    }
    return -1;
}

int write_raid0(int blkn, uchar* data){
    acquiresleep(&raidlock);
    int d = blkn % raidInfo.diskNum;
    int b = blkn / raidInfo.diskNum;
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

    acquiresleep(&disks[d].lock);
    if(!disks[d].isOk) {  releasesleep(&disks[d].lock); return -1;}
    if(b >= blocks || b<0) {releasesleep(&disks[d].lock); return -2; }

    write_block(d+1,b,data);
    releasesleep(&disks[d].lock);

    return 0;
}

int write_raid1(int blkn, uchar* data){

   acquiresleep(&raidlock);
    int numOfDisks = raidInfo.diskNum/2;
	int blocks = raidInfo.diskSz;
	int b = blkn % blocks;
	int d = blkn/blocks;
	int copyDisk= (d+numOfDisks) % raidInfo.diskNum;
    releasesleep(&raidlock);


	if(b >= blocks || b<0) return -2;
	int f = -1;

    acquiresleep(&disks[d].lock);
	acquiresleep(&disks[copyDisk].lock);

	if(disks[d].isOk){
	    write_block(d+1,b,data);
	f=0;
	}
	if(disks[copyDisk].isOk){
		write_block(copyDisk+1,b,data);
	f=0;
	}
	releasesleep(&disks[copyDisk].lock);
    releasesleep(&disks[d].lock);

    return f;
}

int write_raid01(int blkn, uchar* data){

    acquiresleep(&raidlock);
	int stripelen = raidInfo.diskNum/2;
	int b = blkn/stripelen;
	int d = blkn%stripelen;
	int copyDisk= (d+stripelen) % raidInfo.diskNum;
	int f = -1;//must write in both pairs if possible
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

	if(b >= blocks || b<0) return -2;

    int first = d < copyDisk ? d : copyDisk;
    int second = d < copyDisk ? copyDisk : d;

    acquiresleep(&disks[first].lock);
    acquiresleep(&disks[second].lock);
	if(disks[d].isOk){

	    write_block(d+1,b,data);
	    f= 0;
	}
	if(disks[copyDisk].isOk){

	    write_block(copyDisk+1,b,data);
	    f= 0;
	}

    releasesleep(&disks[second].lock);
    releasesleep(&disks[first].lock);
    return f;
}

//we take last disk for parity as its easier to iterate without last then to skip Z
int write_raid4(int blkn, uchar* data){
    acquiresleep(&raidlock);
    int dataDisks = raidInfo.diskNum - 1;
    int d = blkn % dataDisks;
    int b = blkn / dataDisks;
    int blocks = raidInfo.diskSz;
    releasesleep(&raidlock);

    if(b >= blocks || b < 0) return -2;

    acquiresleep(&disks[d].lock);
    acquiresleep(&disks[dataDisks].lock);

    if (!disks[d].isOk || !disks[dataDisks].isOk) {
    releasesleep(&disks[dataDisks].lock);
    releasesleep(&disks[d].lock);
    return -1;
}

    uchar * parity = kalloc();
    uchar * old = kalloc();

    read_block(d+1, b, old);
    read_block(dataDisks+1, b, parity);
    write_block(d+1, b, data);

    for(int i = 0; i < BSIZE; i++){
        parity[i] ^= old[i] ^ data[i];
    }

    write_block(dataDisks+1, b, parity);

    releasesleep(&disks[dataDisks].lock);
    releasesleep(&disks[d].lock);

    kfree(old);
    kfree(parity);
    return 0;
}
// n-1 disks
int write_raid5(int blkn, uchar *data){
    acquiresleep(&raidlock);
    int dataDisks = raidInfo.diskNum - 1;
    int stripe = blkn / dataDisks;
    int d = blkn % dataDisks;
    int parityBlock = stripe % raidInfo.diskNum;
    releasesleep(&raidlock);
     if(d >= parityBlock) {
      d++;
    }
    if(stripe >= raidInfo.diskSz || stripe < 0) return -2;

    int first = d < parityBlock ? d : parityBlock;
    int second = d < parityBlock ? parityBlock : d;

    acquiresleep(&disks[first].lock);
    acquiresleep(&disks[second].lock);

    if (!disks[d].isOk || !disks[parityBlock].isOk) {
    releasesleep(&disks[second].lock);
    releasesleep(&disks[first].lock);
    return -1;
    }
    uchar * parity = kalloc();
    uchar * old = kalloc();

    read_block(d+1, stripe, old);
    read_block(parityBlock+1, stripe, parity);
    write_block(d+1, stripe, data);

    for(int i = 0; i < BSIZE; i++)
        parity[i] ^= old[i] ^ data[i];

    write_block(parityBlock+1, stripe, parity);
    releasesleep(&disks[second].lock);
    releasesleep(&disks[first].lock);

    kfree(old);
    kfree(parity);
    return 0;
}


//==================================================================================================
int disk_repaired_raid(int diskn){
    int ret = -1;


    if (!raidInfo.init) {
        if (load_raidblock() < 0) {
            printf("RAID load failed\n");
            return -1;
        }
    }

	 acquiresleep(&raidlock);
    for(int i = 0; i < raidInfo.diskNum; i++){
        acquiresleep(&disks[i].lock);
    }
    if(disks[diskn-1].isOk) return 0;
    printf("Repairing disk %d...\n", diskn-1);
    switch(raidInfo.type){
        case RAID0:
            disks[diskn-1].isOk = 1;
            ret= 0;
			break;
        case RAID1:
            ret= repaired_raid1(diskn);
			break;
        case RAID0_1:
            ret = repaired_raid01(diskn);
			break;
        case RAID4:
            ret = repaired_raid4(diskn);
			break;
        case RAID5:
            ret = repaired_raid5(diskn);
			break;
        default:
            break;
    }
    save_raidblock();

    for(int i = raidInfo.diskNum-1; i >=0 ; i--){
        releasesleep(&disks[i].lock);
    }

    releasesleep(&raidlock);
    return ret;
}

int repaired_raid1(int diskn){
    uchar data[BSIZE];
	int d= diskn-1;
	int copyDisk= (d+raidInfo.diskNum/2) % raidInfo.diskNum;

     if(disks[copyDisk].isOk){
        printf(" CopyDisk is ok! Commencing repair..." );
        for(int j=0; j < raidInfo.diskSz;j++){
            printf("Fixing block no%d \n", j);
            read_block(copyDisk+1,j,data);
            write_block(d+1,j,data);
        }
        disks[d].isOk = 1;
        save_raidblock();
        return 0;
    }
    printf(" CopyDisk isn't ok! Repair failed!" );
    save_raidblock();
    return -1;
}

int repaired_raid01(int diskn){
    uchar data[BSIZE];
    int stripelen = raidInfo.diskNum/2;
	int d = diskn-1;
	int copyDisk= (d+stripelen) % raidInfo.diskNum;
    if(disks[copyDisk].isOk){
        printf(" CopyDisk is ok! Commencing repair..." );
        for(int j=0; j < raidInfo.diskSz;j++){
            printf("Fixing block no%d \n", j);
            read_block(copyDisk+1,j,data);
            write_block(d+1,j,data);
        }
        disks[d].isOk = 1;
        save_raidblock();
        return 0;

    }
    printf(" CopyDisk isn't ok! Repair failed!" );
    save_raidblock();
    return -1;
}

int repaired_raid4(int diskn){
  int d = diskn-1;
  int dataDisks = raidInfo.diskNum - 1;
  uchar * temp = kalloc();
  uchar * buf = kalloc();
    if(d != dataDisks) {
        printf("Repair of disk %d via parity... \n", d);

        for (int b = 0; b < raidInfo.diskSz; b++) {
            printf("Fixing block no%d \n", b);
            read_block(dataDisks+1, b, buf);

            for (int i = 0; i < dataDisks; i++) {
                if(i == d) continue;
                if(!disks[i].isOk){
                    printf("Fixing disk failed! More than one disk broken! \n");
                    save_raidblock();
                    kfree(buf);
                    kfree(temp);
                    return -1;
                }
                read_block(i+1, b, temp);
                for (int j = 0; j < BSIZE; j++)
                    buf[j] ^= temp[j];
            }

            write_block(d+1, b, buf);
        }
        disks[d].isOk = 1;
        save_raidblock();
        kfree(buf);
        kfree(temp);
        return 0;
    }
else if(d == dataDisks) {
        printf("Repairing parity disk %d...\n", d);

        for (int b = 0; b < raidInfo.diskSz; b++) {
             printf("Fixing block no%d \n", b);
            memset(buf, 0, BSIZE);

            for (int i = 0; i < dataDisks; i++) {
                read_block(i+1, b, temp);
                if(!disks[i].isOk){
                    printf("Fixing disk failed! More than one disk broken! \n");
                    save_raidblock();
                    kfree(buf);
                    kfree(temp);
                    return -1;
                }
                for (int j = 0; j< BSIZE; j++)
                    buf[j] ^= temp[j];
            }

            write_block(dataDisks+1, b, buf);
        }
        disks[d].isOk = 1;
        save_raidblock();
        kfree(buf);
        kfree(temp);
        return 0;
    }
    save_raidblock();
    kfree(buf);
    kfree(temp);
    return -1;
}

int repaired_raid5(int diskn){
    uchar *buf = kalloc();
    uchar *tmp = kalloc();

    int d = diskn - 1;

    for (int stripe = 0; stripe < raidInfo.diskSz; stripe++) {
        int parityBlock = stripe % raidInfo.diskNum;

        if (d == parityBlock) {
            printf("Fixing parity block no%d \n", stripe);
            memset(buf, 0, BSIZE);
            for (int i = 0; i < raidInfo.diskNum; i++) {
                if (i == parityBlock) continue;
                if(!disks[i].isOk){
                    printf("Fixing disk failed! More than one disk broken! \n");
                    save_raidblock();
                    kfree(buf);
                    kfree(tmp);
                    return -1;
                }
                read_block(i+1, stripe, tmp);
                for (int j = 0; j < BSIZE; j++)
                    buf[j] ^= tmp[j];
            }
            write_block(d+1, stripe, buf);
        } else {
            printf("Fixing block no%d \n", stripe);
            read_block(parityBlock+1, stripe, buf);
            for (int i = 0; i < raidInfo.diskNum; i++) {
                if (i == parityBlock || i == d) continue;
                if(!disks[i].isOk){
                    printf("Fixing disk failed! More than one disk broken! \n");
                    save_raidblock();
                    kfree(buf);
                    kfree(tmp);
                    return -1;
                }
                read_block(i+1, stripe, tmp);
                for (int j = 0; j < BSIZE; j++)
                    buf[j] ^= tmp[j];
            }
            write_block(d+1, stripe, buf);
        }
    }
    disks[d].isOk = 1;
    save_raidblock();
    kfree(buf);
    kfree(tmp);
    return 0;
}