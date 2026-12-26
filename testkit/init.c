/* GT-S5280 test init: static PID 1. Small command prompt on USB serial (CDC ACM), reboots after LIMIT s. */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <sys/utsname.h>
#include <sys/klog.h>
#include <sys/mman.h>
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#define LIMIT 150
#define USB "/sys/class/android_usb/android0/"
static void note(const char *m){int k=open("/dev/kmsg",O_WRONLY);char b[256];int n=snprintf(b,sizeof b,"s5280test: %s\n",m);
 if(k>=0){write(k,b,n);close(k);} k=open("/tmp/init.txt",O_WRONLY|O_CREAT|O_APPEND,0644);if(k>=0){write(k,b,n);close(k);}}
static void put(const char *f,const char *v){int d=open(f,O_WRONLY);int r=d<0?-1:write(d,v,strlen(v));if(d>=0)close(d);
 char b[200];snprintf(b,sizeof b,"%s=%s %s",f,v,r<0?"FAILED":"ok");note(b);}
static void node(const char *sys,const char *dev){char b[32]={0};int a,i,d=open(sys,O_RDONLY);if(d<0){note(sys);return;}
 read(d,b,31);close(d);if(sscanf(b,"%d:%d",&a,&i)==2){mknod(dev,S_IFCHR|0666,makedev(a,i));chmod(dev,0666);}}
static volatile uint32_t *reg(uint32_t a){int d=open("/dev/mem",O_RDWR|O_SYNC);void *m;if(d<0)return 0;
 m=mmap(0,4096,PROT_READ|PROT_WRITE,MAP_SHARED,d,a&~4095u);close(d);return m==MAP_FAILED?0:(volatile uint32_t*)((char*)m+(a&4095));}
static void cmd(char *l){char *v[12];int n=0;for(char *t=strtok(l," \r\n");t&&n<11;t=strtok(0," \r\n"))v[n++]=t;v[n]=0;if(!n)return;
 if(!strcmp(v[0],"echo")){for(int i=1;i<n;i++)printf("%s ",v[i]);puts("");}
 else if(!strcmp(v[0],"cat")&&n>1){char b[4096];int r,d=open(v[1],O_RDONLY);if(d<0)printf("%s: %s\n",v[1],strerror(errno));else{fflush(stdout);while((r=read(d,b,sizeof b))>0)write(1,b,r);close(d);}}
 else if(!strcmp(v[0],"ls")&&n>1){DIR *d=opendir(v[1]);struct dirent *e;if(!d)perror(v[1]);else{while((e=readdir(d)))printf("%s ",e->d_name);puts("");closedir(d);}}
 else if(!strcmp(v[0],"put")&&n>2){int d=open(v[1],O_WRONLY);printf("%d\n",d<0?-errno:(int)write(d,v[2],strlen(v[2])));if(d>=0)close(d);}
 else if(!strcmp(v[0],"dmesg")){int z=1<<21;char *b=malloc(z);int r=klogctl(3,b,z);if(r>0){fflush(stdout);for(int o=0,w;o<r&&(w=write(1,b+o,r-o))>0;o+=w);}free(b);}
 else if(!strcmp(v[0],"r")&&n>1){uint32_t a=strtoul(v[1],0,0);volatile uint32_t *p=reg(a);if(p)printf("%08x=%08x\n",a,*p);else perror("mem");}
 else if(!strcmp(v[0],"w")&&n>2){uint32_t a=strtoul(v[1],0,0);volatile uint32_t *p=reg(a);if(p){*p=strtoul(v[2],0,0);usleep(200);puts("ok");}else perror("mem");}
 else if(!strcmp(v[0],"run")&&n>1){fflush(stdout);pid_t p=fork();int st=0;if(!p){char *ev[]={"PATH=/sbin","LD_LIBRARY_PATH=/sbin",0};execve(v[1],v+1,ev);printf("exec: %s\n",strerror(errno));fflush(stdout);_exit(127);}waitpid(p,&st,0);printf("status 0x%x\n",st);}
 else if(!strcmp(v[0],"reboot")){sync();reboot(RB_AUTOBOOT);}
 else puts("?");}
static pid_t shell(void){pid_t p=fork();if(p)return p;
 struct termios t;setsid();int d=open("/dev/ttyGS0",O_RDWR);if(d<0){note(strerror(errno));_exit(1);}
 if(!tcgetattr(d,&t)){t.c_iflag=0;t.c_oflag=0;t.c_lflag=ICANON;tcsetattr(d,TCSANOW,&t);}
 dup2(d,0);dup2(d,1);dup2(d,2);char l[1024];puts("ready");fflush(stdout);while(fgets(l,sizeof l,stdin)){cmd(l);fflush(stdout);}_exit(0);}
/* The panel keeps its last picture until told to refresh, so draw text and then "pan" once a second. */
static void screen(int dt){struct timespec t;struct utsname u;int c=open("/dev/tty1",O_WRONLY),n;char b[600];uname(&u);
 if(c<0)c=open("/dev/tty0",O_WRONLY);if(c<0){note("no console");_exit(1);}
 for(;;){clock_gettime(CLOCK_MONOTONIC,&t);
  n=snprintf(b,sizeof b,"\033[2J\033[H\033[?25l\n\n  Samsung Galaxy Star\n  GT-S5280\n\n  Running our own Linux\n  %s\n\n  devtmpfs: %s\n  up %ld s\n\n  Back to Android at %d s\n",u.release,dt?"failed":"ok",(long)t.tv_sec,LIMIT);
  write(c,b,n);int d=open("/sys/class/graphics/fb0/pan",O_WRONLY);if(d>=0){write(d,"0,0",3);close(d);}sleep(1);}}
int main(void){
 mount("proc","/proc","proc",0,0);mount("sysfs","/sys","sysfs",0,0);mount("tmpfs","/tmp","tmpfs",0,"mode=1777");
 int dt=mount("devtmpfs","/dev","devtmpfs",0,0);mknod("/dev/kmsg",S_IFCHR|0600,makedev(1,11));
 mknod("/dev/mem",S_IFCHR|0600,makedev(1,1));mknod("/dev/null",S_IFCHR|0666,makedev(1,3));mknod("/dev/zero",S_IFCHR|0666,makedev(1,5));
 note(dt?"devtmpfs FAILED":"devtmpfs ok");
 put(USB "enable","0");put(USB "idVendor","18D1");put(USB "idProduct","4EE7");put(USB "f_acm/instances","1");put(USB "functions","acm");
 put(USB "iManufacturer","test");put(USB "iProduct","GT-S5280-test");put(USB "iSerial","S5280TEST");
 put(USB "bDeviceClass","2");put(USB "enable","1");
 {pid_t q=fork();if(!q)screen(dt);}
 node("/sys/class/tty/ttyGS0/dev","/dev/ttyGS0");pid_t a=shell();
 for(;;){struct timespec t;int st;pid_t p;char b[80];
  while((p=waitpid(-1,&st,WNOHANG))>0)if(p==a){put(USB "enable","0");put(USB "iProduct","GT-S5280-test-noserial");put(USB "enable","1");snprintf(b,sizeof b,"shell ended 0x%x",st);note(b);sleep(1);a=shell();}
  clock_gettime(CLOCK_MONOTONIC,&t);if(t.tv_sec>=LIMIT){sync();reboot(RB_AUTOBOOT);}
  usleep(300000);}
}
