#include "kernel/types.h"
#include "user/user.h"

int
main()
{
    char *procs[] = { "read_loop", "read_loop", "write_loop", "fail_repair_loop", 0 };
	char *rep = "100"; // broj ponavljana

    for(int i = 0; procs[i]; i++) {
        if(fork() == 0) {
            char *argv[3];
            argv[0] = procs[i];
            argv[1] = rep;
			argv[2] = 0;
            exec(argv[0], argv);
            printf("exec failed!\n");
            exit(1);
        }
   		sleep(15);
    }

    return 0;
}