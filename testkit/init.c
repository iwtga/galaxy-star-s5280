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
#include <linux/fb.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/klog.h>
#include <sys/mman.h>
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#define LIMIT 300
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
/* Keep the PMIC watchdog fed (60 s) while this program is alive; if it hangs, the phone resets into Android. */
static void feed(void){static volatile uint32_t *w;if(!w)w=reg(0x82000000);if(!w)return;
 w[0x60/4]=0xE551;usleep(300);w[0x44/4]=(60*32768)>>16;usleep(300);w[0x40/4]=(60*32768)&0xffff;usleep(300);w[0x60/4]=0x1AAE;}
/* Touch test: hit five targets, then draw. Results also go to /tmp/touch.txt. */
static struct fb_var_screeninfo vi;static struct fb_fix_screeninfo fi;static int fb=-1;
static void box(int x,int y,int h,uint32_t c){uint32_t l[64];int x0=x-h,x1=x+h;if(x0<0)x0=0;if(x1>=(int)vi.xres)x1=vi.xres-1;if(x1<x0||x1-x0>=64)return;
 for(int i=0;i<=x1-x0;i++)l[i]=c;for(int v=y-h;v<=y+h;v++)if(v>=0&&v<(int)vi.yres)pwrite(fb,l,(x1-x0+1)*4,(off_t)(v+vi.yoffset)*fi.line_length+x0*4);}
static uint32_t rgb(int r,int g,int b){return 0xff000000u*(vi.red.offset<24&&vi.blue.offset<24&&vi.green.offset<24)|(uint32_t)r<<vi.red.offset|(uint32_t)g<<vi.green.offset|(uint32_t)b<<vi.blue.offset;}
static void pan(void){int d=open("/sys/class/graphics/fb0/pan",O_WRONLY);if(d>=0){write(d,"0,0",3);close(d);}}
static void screen(void){
 static const short T[5][2]={{30,100},{210,100},{120,180},{30,270},{210,270}};
 struct pollfd p[8];int n=0,tc=-1,hit[5]={0},left=5,x=-1,y=-1,down=0,lx=-1,ly=0,events=0,last=-1;struct input_absinfo ax={0},ay={0};
 int c=open("/dev/tty1",O_WRONLY),o=open("/tmp/touch.txt",O_WRONLY|O_CREAT|O_TRUNC,0644);fb=open("/dev/fb0",O_RDWR);
 if(c<0||fb<0||ioctl(fb,FBIOGET_VSCREENINFO,&vi)||ioctl(fb,FBIOGET_FSCREENINFO,&fi)||vi.bits_per_pixel!=32){note("screen setup failed");_exit(1);}
 dprintf(c,"\033[2J\033[H\033[?25l\n Galaxy Star, our own Linux\n Touch every red square");
 for(int i=0;i<8;i++){char f[32],nm[64]="";snprintf(f,sizeof f,"/dev/input/event%d",i);int d=open(f,O_RDONLY|O_NONBLOCK);if(d<0)continue;
  ioctl(d,EVIOCGNAME(sizeof nm),nm);if(strstr(nm,"accel")){close(d);continue;}
  if(!ioctl(d,EVIOCGABS(ABS_MT_POSITION_X),&ax)&&ax.maximum>0&&!ioctl(d,EVIOCGABS(ABS_MT_POSITION_Y),&ay)&&tc<0)tc=n;
  dprintf(o,"device %d %s x 0..%d y 0..%d%s\n",i,nm,ax.maximum,ay.maximum,tc==n?" TOUCH":"");p[n].fd=d;p[n++].events=POLLIN;}
 for(int i=0;i<5;i++)box(T[i][0],T[i][1],12,rgb(255,0,0));
 dprintf(o,"offsets r%d g%d b%d\n",vi.red.offset,vi.green.offset,vi.blue.offset);
 dprintf(c,"\033[6;1H  RED      GREEN     BLUE");for(int i=0;i<3;i++)for(int w=-24;w<=24;w+=6)box(30+i*82+w+6,60,5,rgb(i==0?255:0,i==1?255:0,i==2?255:0));
 pan();
 for(;;){struct timespec t;struct input_event e;int dirty=0;
  poll(p,n,250);
  for(int k=0;k<n;k++)while(read(p[k].fd,&e,sizeof e)==sizeof e){
   if(e.type==EV_KEY&&e.code!=BTN_TOUCH&&e.value<2){dprintf(o,"key %d %s\n",e.code,e.value?"down":"up");dprintf(c,"\033[40;1H key %d %s   ",e.code,e.value?"down":"up");dirty=1;}
   if(k!=tc)continue;
   if(e.type==EV_ABS&&e.code==ABS_MT_POSITION_X){x=e.value*(int)vi.xres/(ax.maximum+1);down=1;}
   else if(e.type==EV_ABS&&e.code==ABS_MT_POSITION_Y){y=e.value*(int)vi.yres/(ay.maximum+1);down=1;}
   else if(e.type==EV_ABS&&e.code==ABS_MT_TRACKING_ID){down=e.value>=0;lx=-1;}
   else if(e.type==EV_SYN&&e.code==SYN_REPORT&&down&&x>=0&&y>=0){
    if(lx<0){lx=x;ly=y;dprintf(o,"touch %d,%d\n",x,y);}
    int s=abs(x-lx)>abs(y-ly)?abs(x-lx):abs(y-ly);if(s<1)s=1;
    for(int i=0;i<=s;i++)box(lx+(x-lx)*i/s,ly+(y-ly)*i/s,2,rgb(255,255,0));
    lx=x;ly=y;events++;dirty=1;
    for(int i=0;i<5;i++)if(!hit[i]&&abs(x-T[i][0])<=20&&abs(y-T[i][1])<=20){hit[i]=1;left--;box(T[i][0],T[i][1],12,rgb(0,255,0));dprintf(o,"target %d hit at %d,%d wanted %d,%d\n",i,x,y,T[i][0],T[i][1]);
     if(!left)dprintf(c,"\033[3;1H Touch works! Now draw.   ");}}}
  clock_gettime(CLOCK_MONOTONIC,&t);int s=LIMIT-(int)t.tv_sec;if(s!=last){last=s;dprintf(c,"\033[1;1H Android in %d s, reports %d  ",s,events);dirty=1;}
  if(dirty)pan();}}
int main(void){
 mount("proc","/proc","proc",0,0);mount("sysfs","/sys","sysfs",0,0);mount("tmpfs","/tmp","tmpfs",0,"mode=1777");
 int dt=mount("devtmpfs","/dev","devtmpfs",0,0);mknod("/dev/kmsg",S_IFCHR|0600,makedev(1,11));
 mknod("/dev/mem",S_IFCHR|0600,makedev(1,1));mknod("/dev/null",S_IFCHR|0666,makedev(1,3));mknod("/dev/zero",S_IFCHR|0666,makedev(1,5));
 note(dt?"devtmpfs FAILED":"devtmpfs ok");
 put(USB "enable","0");put(USB "idVendor","18D1");put(USB "idProduct","4EE7");put(USB "f_acm/instances","1");put(USB "functions","acm");
 put(USB "iManufacturer","test");put(USB "iProduct","GT-S5280-test");put(USB "iSerial","S5280TEST");
 put(USB "bDeviceClass","2");put(USB "enable","1");
 {pid_t q=fork();if(!q)screen();}
 node("/sys/class/tty/ttyGS0/dev","/dev/ttyGS0");pid_t a=shell();
 for(;;){struct timespec t;int st;pid_t p;char b[80];
  while((p=waitpid(-1,&st,WNOHANG))>0)if(p==a){put(USB "enable","0");put(USB "iProduct","GT-S5280-test-noserial");put(USB "enable","1");snprintf(b,sizeof b,"shell ended 0x%x",st);note(b);sleep(1);a=shell();}
  static int tick;if(tick++%30==0)feed();
  clock_gettime(CLOCK_MONOTONIC,&t);if(t.tv_sec>=LIMIT){sync();reboot(RB_AUTOBOOT);}
  usleep(300000);}
}
