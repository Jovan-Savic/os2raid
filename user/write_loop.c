#include "kernel/types.h"
#include "user/user.h"
#include "user/random.h"

int
main(int argc, char *argv[])
{
    int pid = getpid();
	printf("pid: %d, %s\n", pid, argv[0]);
    srand(pid);
    uint block_num, block_size, disk_num;
    info_raid(&block_num, &block_size, &disk_num);
    int blkn;
    uchar* blk = malloc(block_size);
    for(int i = 0; i < block_size; i++) blk[i] = pid;
    int n = argc > 1 ? atoi(argv[1]) : 100;

    for(int i = 0; i < n; i++){
        blkn = rand() % block_num;
		write_raid(blkn, blk);
        sleep(rand() % 20);
    }

    free(blk);
	printf("pid: %d, done\n", pid);
}