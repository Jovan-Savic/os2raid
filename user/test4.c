#include "kernel/types.h"
#include "user/user.h"
#include "user/random.h"

void write_worker(uint blocks, uint block_size, int id, int n){
    uchar* blk = malloc(block_size);
    for (uint i = id; i < blocks; i+=n) {
        for (uint j = 0; j < block_size; j++) {
            blk[j] = j + i;
        }
        write_raid(i, blk);
    }
    free(blk);
    exit(0);
}

void read_worker(uint blocks, uint block_size, int id, int n) {
    uchar* blk = malloc(block_size);
    for (uint i = id; i < blocks; i+=n) {
        read_raid(i, blk);
        for (uint j = 0; j < block_size; j++) {
            if ((uchar)(j + i) != blk[j]) {
                printf("expected=%d got=%d ", j + i, blk[j]);
                printf("Data in the block %d faulty\n", i);
                break;
            }
        }
    }
    free(blk);
    exit(0);
}

void fail_reapair_worker(uint disk_num) {
    int diskn;
    srand(getpid());
    sleep(rand() % 100);
    for(int i = 0; i < 10; i++){
        diskn = 1 + rand() % disk_num;
        disk_fail_raid(diskn);
        sleep(rand() % 20);
        disk_repaired_raid(diskn);
        sleep(rand() % 20);
    }
    exit(0);
}

int
main()
{
    init_raid(RAID1);
    uint disk_num, block_num, block_size;
    info_raid(&block_num, &block_size, &disk_num);
    uint blocks = (512 > block_num ? block_num : 512);

    const int n = 4; // number of write/read procs

    printf("- write\n");
    for(int i = 0; i < n; i++) if (fork() == 0) write_worker(blocks, block_size, i, n);
    if (fork() == 0) fail_reapair_worker(disk_num);

    for(int i = 0; i < n + 1; i++) wait((int *) 0);

    printf("- read\n");
    for(int i = 0; i < n; i++) if (fork() == 0) read_worker(blocks, block_size, i, n);
    if (fork() == 0) fail_reapair_worker(disk_num);

    for(int i = 0; i < n + 1; i++) wait((int *) 0);

    printf("- kraj\n");
    destroy_raid();
    return 0;
}