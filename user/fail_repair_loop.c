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
    int diskn, n = argc > 1 ? atoi(argv[1]) : 100;

    for(int i = 0; i < n/2; i++){
        diskn = 1 + rand() % disk_num;
        disk_fail_raid(diskn);
        sleep(rand() % 20);
        disk_repaired_raid(diskn);
        sleep(rand() % 20);
        //if(rand() % 10 == 0) break;
    }

    //printf("FAIL ALL\n");
    for(int i = 1; i <= disk_num; i++) disk_fail_raid(i);
    printf("pid: %d, done\n", pid);
}