#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

void check_data(uint blocks, uchar *blk, uint block_size);
static int f = 1;
int
main(int argc, char *argv[])
{

   init_raid(RAID4);

  uint disk_num, block_num, block_size;
  info_raid(&block_num, &block_size, &disk_num);

  uint blocks = (512 > block_num ? block_num : 512);
  printf("Commencing test... \n");
  uchar* blk = malloc(block_size);
  for (uint i = 0; i < blocks; i++) {
    for (uint j = 0; j < block_size; j++) {
      blk[j] = j + i;
    }
    write_raid(i, blk);
  }

    check_data(blocks, blk, block_size);
	printf("First checkpoint successful! \n");

	disk_fail_raid(1);
  	check_data(blocks, blk, block_size);
	printf("Second checkpoint successful! \n");

    disk_repaired_raid(1);
    disk_fail_raid(4);
    check_data(blocks, blk, block_size);
    disk_repaired_raid(4);
    disk_fail_raid(2);
    check_data(blocks, blk, block_size);
    disk_repaired_raid(2);
    free(blk);
    if(f)printf("Test finished succesfully \n");
	else printf("Test finished unsuccessfully \n");
  exit(0);
}

void check_data(uint blocks, uchar *blk, uint block_size)
{
  for (uint i = 0; i < blocks; i++)
  {
    read_raid(i, blk);
    for (uint j = 0; j < block_size; j++)
    {
      if ((uchar)(j + i) != blk[j])
      {
        f=0;
        printf("expected=%d got=%d", j + i, blk[j]);
        printf("Data in the block %d faulty\n", i);
        break;
      }
    }
  }
}
