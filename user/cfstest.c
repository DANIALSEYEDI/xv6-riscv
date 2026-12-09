// cfstest: children with different nice values do the same kind of work for
// the same amount of time; the amount of work they get done must be roughly
// proportional to their weights (nice 0 : nice 5 = 1024 : 335, about 3.06).
//
// Run with CPUS=1:
//   make qemu SCHEDULER=CFS CPUS=1     (expect ratios close to the weights)
//   make qemu CPUS=1                   (round robin: ratios close to 1)
#include "kernel/types.h"
#include "user/user.h"

#define NCHILD    3
#define DURATION  150   // ticks (about 15 seconds)

static int nices[NCHILD] = {0, 5, 10};

// print a/b with two decimals, e.g. 3.06
static void
print_ratio(int a, int b)
{
  if(b == 0){
    printf("n/a");
    return;
  }
  int r = (a * 100) / b;
  printf("%d.%d%d", r / 100, (r / 10) % 10, r % 10);
}

int
main(void)
{
  int fds[NCHILD][2];
  int work[NCHILD];
  int tend = uptime() + DURATION;

  for(int i = 0; i < NCHILD; i++){
    if(pipe(fds[i]) < 0){
      printf("pipe failed\n");
      exit(1);
    }
    int pid = fork();
    if(pid < 0){
      printf("fork failed\n");
      exit(1);
    }
    if(pid == 0){
      close(fds[i][0]);
      if(setnice(getpid(), nices[i]) < 0){
        printf("setnice failed\n");
        exit(1);
      }
      int count = 0;
      while(uptime() < tend){
        for(volatile int k = 0; k < 20000; k++)
          ;
        count++;
      }
      write(fds[i][1], &count, sizeof(count));
      exit(0);
    }
    close(fds[i][1]);
  }

  for(int i = 0; i < NCHILD; i++){
    wait(0);
    work[i] = 0;
    read(fds[i][0], &work[i], sizeof(int));
  }

  for(int i = 0; i < NCHILD; i++)
    printf("child %d: nice=%d work=%d\n", i, nices[i], work[i]);

  printf("work(nice %d) / work(nice %d) = ", nices[0], nices[1]);
  print_ratio(work[0], work[1]);
  printf("   (weights 1024/335 = 3.05)\n");
  printf("work(nice %d) / work(nice %d) = ", nices[0], nices[2]);
  print_ratio(work[0], work[2]);
  printf("   (weights 1024/110 = 9.31)\n");
  exit(0);
}
