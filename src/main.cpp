#include <SDL2/SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

static const int W=1280,H=720;
static const char* ROOT="/data/ORBIT_CRAFT";
static const char* JAVA8_HOME="/data/ORBIT_CRAFT/runtimes/java8";
static bool java8ExecutableFound=false;
static bool java8VersionConfirmed=false;
static char java8Version[48]="NOT INSTALLED";
static char setupFailure[160]="";
static int setupErrno=0;
static char instances[32][64];
static int instanceCount=0;
static int selected=0;
static bool foldersReady=false;
static SDL_Texture* graphicsTexture=nullptr;
static bool graphicsTexturePass=false;
static bool renderTargetPass=false;
static bool graphicsDrawPass=false;
static const char* graphicsRendererName="UNKNOWN";
static bool graphicsAccelerated=false;

static void logLine(const char* s){FILE*f=fopen("/data/ORBIT CRAFT.log","a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static void stayAlive(){for(;;)SDL_Delay(1000);}
static SDL_Color col(int r,int g,int b){return SDL_Color{(Uint8)r,(Uint8)g,(Uint8)b,255};}
static void box(SDL_Renderer*r,int x,int y,int w,int h,SDL_Color c,bool edge=false){SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);SDL_Rect q{x,y,w,h};if(edge)SDL_RenderDrawRect(r,&q);else SDL_RenderFillRect(r,&q);}

static const unsigned char* glyph(char c){
 static const unsigned char z[7]={0,0,0,0,0,0,0};
 static const unsigned char d[10][7]={{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},{6,8,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},{14,17,17,15,1,2,12}};
 static const unsigned char A[7]={14,17,17,31,17,17,17},J[7]={7,2,2,2,18,18,12},B[7]={30,17,17,30,17,17,30},C[7]={14,17,16,16,16,17,14},D[7]={30,17,17,17,17,17,30},E[7]={31,16,16,30,16,16,31},F[7]={31,16,16,30,16,16,16},G[7]={14,17,16,23,17,17,15},H[7]={17,17,17,31,17,17,17},I[7]={14,4,4,4,4,4,14},L[7]={16,16,16,16,16,16,31},M[7]={17,27,21,21,17,17,17},N[7]={17,25,25,21,19,19,17},O[7]={14,17,17,17,17,17,14},P[7]={30,17,17,30,16,16,16},R[7]={30,17,17,30,20,18,17},S[7]={15,16,16,14,1,1,30},T[7]={31,4,4,4,4,4,4},U[7]={17,17,17,17,17,17,14},V[7]={17,17,17,17,17,10,4},Y[7]={17,17,10,4,4,4,4};
 static const unsigned char dash[7]={0,0,0,31,0,0,0},dot[7]={0,0,0,0,0,12,12},colon[7]={0,12,12,0,12,12,0};
 if(c>='0'&&c<='9')return d[c-'0'];
 switch(c){case'A':return A;case'J':return J;case'B':return B;case'C':return C;case'D':return D;case'E':return E;case'F':return F;case'G':return G;case'H':return H;case'I':return I;case'L':return L;case'M':return M;case'N':return N;case'O':return O;case'P':return P;case'R':return R;case'S':return S;case'T':return T;case'U':return U;case'V':return V;case'Y':return Y;case'-':return dash;case'.':return dot;case':':return colon;default:return z;}
}
static void drawText(SDL_Renderer*r,const char*s,int x,int y,int scale,SDL_Color c){SDL_SetRenderDrawColor(r,c.r,c.g,c.b,255);for(;*s;s++,x+=6*scale){const unsigned char*g=glyph(*s);for(int yy=0;yy<7;yy++)for(int xx=0;xx<5;xx++)if(g[yy]&(1<<(4-xx))){SDL_Rect p{x+xx*scale,y+yy*scale,scale,scale};SDL_RenderFillRect(r,&p);}}}

static bool ensureDir(const char*p){
 errno=0;
 int rc=mkdir(p,0777);
 int mkdirErr=(rc==0)?0:errno;
 struct stat st{};
 if(stat(p,&st)==0 && S_ISDIR(st.st_mode)) return true;
 setupErrno=(mkdirErr!=0)?mkdirErr:errno;
 snprintf(setupFailure,sizeof(setupFailure),"%s",p);
 return false;
}
static bool ensureFile(const char*p,const char*data){
 struct stat st{};
 if(stat(p,&st)==0) {
   if(S_ISREG(st.st_mode)) return true;
   setupErrno=EISDIR;snprintf(setupFailure,sizeof(setupFailure),"%s",p);return false;
 }
 FILE*f=fopen(p,"wb");
 if(!f){setupErrno=errno;snprintf(setupFailure,sizeof(setupFailure),"%s",p);return false;}
 size_t n=strlen(data);
 bool ok=fwrite(data,1,n,f)==n && fflush(f)==0;
 int saved=errno;
 if(fclose(f)!=0)ok=false;
 if(!ok){setupErrno=saved? saved:EIO;snprintf(setupFailure,sizeof(setupFailure),"%s",p);return false;}
 return true;
}

static bool createInstance(const char*version){
 char p[512];
 snprintf(p,sizeof(p),"%s/instance/%s",ROOT,version);if(!ensureDir(p))return false;
 const char*dirs[]={"mods","config","saves","resourcepacks","shaderpacks","screenshots","logs","crash-reports"};
 for(const char*d:dirs){char q[512];snprintf(q,sizeof(q),"%s/%s",p,d);if(!ensureDir(q))return false;}
 char q[512];snprintf(q,sizeof(q),"%s/instance.json",p);
 char json[256];snprintf(json,sizeof(json),"{\n  \"name\": \"%s\",\n  \"gameVersion\": \"%s\"\n}\n",version,version);
 if(!ensureFile(q,json))return false;
 snprintf(q,sizeof(q),"%s/options.txt",p);if(!ensureFile(q,""))return false;
 return true;
}

static bool setupFolders(){
 setupFailure[0]=0;setupErrno=0;
 const char*shared[]={"assets","libraries","versions","instance","runtimes","runtime-tests"};
 if(!ensureDir(ROOT))return false;
 for(const char*d:shared){char p[512];snprintf(p,sizeof(p),"%s/%s",ROOT,d);if(!ensureDir(p))return false;}
 if(!createInstance("1.8.9"))return false;
 char javaHome[512];snprintf(javaHome,sizeof(javaHome),"%s",JAVA8_HOME);
 if(!ensureDir(javaHome))return false;
 char runtimeInfo[640];
 snprintf(runtimeInfo,sizeof(runtimeInfo),"%s/runtime.json",JAVA8_HOME);
 const char*runtimeJson="{\\n  \"runtime\": \"Orbis OpenJDK 8\",\\n  \"javaHome\": \"/data/ORBIT_CRAFT/runtimes/java8\",\\n  \"expectedMajor\": 8,\\n  \"status\": \"external-runtime-required\"\\n}\\n";
 if(!ensureFile(runtimeInfo,runtimeJson))return false;
 char hello[640];snprintf(hello,sizeof(hello),"%s/runtime-tests/Hello.java",ROOT);
 const char*helloSource="public final class Hello {\\n  public static void main(String[] args) {\\n    System.out.println(\"ORBIT_CRAFT_JAVA8_TEST_OK\");\\n    System.out.println(System.getProperty(\"java.version\"));\\n    System.out.println(System.getProperty(\"java.vm.name\"));\\n  }\\n}\\n";
 if(!ensureFile(hello,helloSource))return false;
 char info[512];snprintf(info,sizeof(info),"%s/ORBIT_CRAFT_INFO.txt",ROOT);
 if(!ensureFile(info,"ORBIT CRAFT data directory\\nPath: /data/ORBIT_CRAFT\\nDefault instance: instance/1.8.9\\nJava target: 8\\n"))return false;
 DIR*verify=opendir(ROOT);
 if(!verify){setupErrno=errno;snprintf(setupFailure,sizeof(setupFailure),"%s",ROOT);return false;}
 closedir(verify);
 return true;
}

static void probeJava8Runtime(){
 java8ExecutableFound=false;
 java8VersionConfirmed=false;
 strcpy(java8Version,"NOT INSTALLED");
 char javaBin[640];snprintf(javaBin,sizeof(javaBin),"%s/bin/java",JAVA8_HOME);
 struct stat st{};
 if(stat(javaBin,&st)!=0 || !S_ISREG(st.st_mode) || !(st.st_mode&(S_IXUSR|S_IXGRP|S_IXOTH))){
   logLine("JAVA8_RUNTIME_NOT_FOUND");
   return;
 }
 java8ExecutableFound=true;
 char releasePath[640];snprintf(releasePath,sizeof(releasePath),"%s/release",JAVA8_HOME);
 FILE*f=fopen(releasePath,"r");
 if(!f){strcpy(java8Version,"RELEASE FILE MISSING");logLine("JAVA8_RELEASE_FILE_MISSING");return;}
 char line[256];
 while(fgets(line,sizeof(line),f)){
   if(strncmp(line,"JAVA_VERSION=",13)==0){
     char*value=strchr(line,'"');
     if(value){
       value++;
       char*end=strchr(value,'"');
       if(end)*end=0;
       snprintf(java8Version,sizeof(java8Version),"%s",value);
       if(strncmp(value,"1.8",3)==0 || strncmp(value,"8.",2)==0){
         java8VersionConfirmed=true;
         logLine("JAVA8_VERSION_CONFIRMED_FROM_RELEASE");
       }else logLine("JAVA8_VERSION_MISMATCH");
     }
     break;
   }
 }
 fclose(f);
 if(!java8VersionConfirmed && strcmp(java8Version,"RELEASE FILE MISSING")!=0)strcpy(java8Version,"VERSION NOT JAVA 8");
}

static void runGraphicsProbe(SDL_Renderer*r){
 SDL_RendererInfo info{};
 if(SDL_GetRendererInfo(r,&info)==0){
   graphicsRendererName=info.name?info.name:"UNKNOWN";
   graphicsAccelerated=(info.flags&SDL_RENDERER_ACCELERATED)!=0;
 }
 SDL_PixelFormat* format=SDL_AllocFormat(SDL_PIXELFORMAT_ARGB8888);
 if(format){
   Uint32 pixels[96*96];
   for(int y=0;y<96;y++)for(int x=0;x<96;x++){
     bool light=((x/12)+(y/12))%2==0;
     pixels[y*96+x]=SDL_MapRGBA(format,light?70:20,light?155:65,light?245:125,255);
   }
   graphicsTexture=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,96,96);
   if(graphicsTexture && SDL_UpdateTexture(graphicsTexture,nullptr,pixels,96*sizeof(Uint32))==0)
     graphicsTexturePass=true;
   SDL_FreeFormat(format);
 }
 if(SDL_RenderTargetSupported(r)){
   SDL_Texture* target=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,64,64);
   if(target && SDL_SetRenderTarget(r,target)==0){
     SDL_SetRenderDrawColor(r,25,45,75,255);
     bool cleared=SDL_RenderClear(r)==0;
     SDL_SetRenderDrawColor(r,80,190,245,255);
     SDL_Rect mark{12,12,40,40};
     bool drawn=SDL_RenderFillRect(r,&mark)==0;
     bool restored=SDL_SetRenderTarget(r,nullptr)==0;
     renderTargetPass=cleared&&drawn&&restored;
   }
   if(target)SDL_DestroyTexture(target);
 }
 graphicsDrawPass=graphicsTexturePass;
 if(graphicsTexturePass)logLine("GRAPHICS_TEXTURE_UPLOAD_PASS");
 else logLine("GRAPHICS_TEXTURE_UPLOAD_FAIL");
 if(renderTargetPass)logLine("GRAPHICS_RENDER_TARGET_PASS");
 else logLine("GRAPHICS_RENDER_TARGET_UNAVAILABLE_OR_FAILED");
 char line[160];
 snprintf(line,sizeof(line),"GRAPHICS_RENDERER=%s ACCELERATED=%d",graphicsRendererName,graphicsAccelerated?1:0);
 logLine(line);
}

static void scanInstances(){
 instanceCount=0;
 char path[512];snprintf(path,sizeof(path),"%s/instance",ROOT);
 DIR*d=opendir(path);if(!d){logLine("SCAN: INSTANCE_DIR_OPEN_FAILED");return;}
 struct dirent*e;
 while((e=readdir(d))!=nullptr&&instanceCount<32){
   if(e->d_name[0]=='.')continue;
   char full[640];snprintf(full,sizeof(full),"%s/%s",path,e->d_name);
   struct stat st{};if(stat(full,&st)!=0||!S_ISDIR(st.st_mode))continue;
   strncpy(instances[instanceCount],e->d_name,sizeof(instances[0])-1);
   instances[instanceCount][sizeof(instances[0])-1]=0;instanceCount++;
 }
 closedir(d);
 for(int i=0;i<instanceCount;i++)for(int j=i+1;j<instanceCount;j++)if(strcmp(instances[i],instances[j])>0){char t[64];strcpy(t,instances[i]);strcpy(instances[i],instances[j]);strcpy(instances[j],t);}
 if(selected>=instanceCount)selected=instanceCount>0?instanceCount-1:0;
 logLine("SCAN: COMPLETE");
}

int main(int,char**){
 logLine("ORBIT_CRAFT_V08: ENTRY");
 if(SDL_Init(SDL_INIT_VIDEO)!=0){logLine("SDL_INIT_FAILED");stayAlive();}
 OrbisUserServiceInitializeParams up{};up.priority=ORBIS_KERNEL_PRIO_FIFO_LOWEST;
 int uid=-1;if(sceUserServiceInitialize(&up)==0)sceUserServiceGetInitialUser(&uid);
 if(scePadInit()!=0)logLine("PAD_INIT_FAILED");
 int pad=uid>=0?scePadOpen(uid,ORBIS_PAD_PORT_TYPE_STANDARD,0,nullptr):-1;
 if(pad<0)logLine("PAD_OPEN_FAILED");
 foldersReady=setupFolders();
 if(foldersReady){logLine("FOLDERS_READY: /data/ORBIT_CRAFT");probeJava8Runtime();scanInstances();}else {char msg[256];snprintf(msg,sizeof(msg),"FOLDER_SETUP_FAILED errno=%d path=%s",setupErrno,setupFailure);logLine(msg);}

 SDL_Window*w=SDL_CreateWindow("ORBIT CRAFT",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,W,H,SDL_WINDOW_SHOWN);
 if(!w){logLine("WINDOW_CREATE_FAILED");stayAlive();}
 SDL_Renderer*r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
 if(!r)r=SDL_CreateRenderer(w,-1,0);
 if(!r){logLine("RENDERER_CREATE_FAILED");stayAlive();}
 SDL_RenderSetLogicalSize(r,W,H);
 runGraphicsProbe(r);
 bool running=true;uint32_t previous=0;OrbisPadData state{};
 while(running){
   SDL_Event ev;while(SDL_PollEvent(&ev)){if(ev.type==SDL_QUIT)running=false;if(ev.type==SDL_KEYDOWN){if(ev.key.keysym.sym==SDLK_ESCAPE)running=false;else if(ev.key.keysym.sym==SDLK_UP&&selected>0)selected--;else if(ev.key.keysym.sym==SDLK_DOWN&&selected+1<instanceCount)selected++;else if(ev.key.keysym.sym==SDLK_F5)scanInstances();}}
   if(pad>=0&&scePadReadState(pad,&state)==0){
     uint32_t pressed=state.buttons&~previous;
     if((pressed&ORBIS_PAD_BUTTON_UP)&&selected>0)selected--;
     if((pressed&ORBIS_PAD_BUTTON_DOWN)&&selected+1<instanceCount)selected++;
     if(pressed&ORBIS_PAD_BUTTON_TRIANGLE)scanInstances();
     if(pressed&ORBIS_PAD_BUTTON_OPTIONS)running=false;
     previous=state.buttons;
   }
   box(r,0,0,W,H,col(7,11,22));box(r,0,0,W,7,col(35,130,245));
   drawText(r,"ORBIT CRAFT",72,32,5,col(238,245,255));
   drawText(r,"MINECRAFT JAVA LAUNCHER",74,82,2,col(105,157,220));
   box(r,72,132,1136,500,col(14,23,42));box(r,72,132,1136,500,col(38,91,155),true);
   drawText(r,"INSTANCES",104,160,3,col(115,180,245));
   drawText(r,foldersReady?"FOLDERS READY":"FOLDER SETUP FAILED",104,205,2,foldersReady?col(100,220,160):col(255,110,110));
   drawText(r,"STORAGE PATH: DATA ORBIT_CRAFT",104,238,2,col(150,185,225));
   if(!foldersReady){char err[48];snprintf(err,sizeof(err),"ERROR CODE: %d",setupErrno);drawText(r,err,104,258,2,col(255,135,120));}
   drawText(r,"GAME VERSION",104,278,2,col(110,145,190));
   if(instanceCount==0)drawText(r,"NO INSTANCES FOUND",104,320,2,col(225,230,240));
   for(int i=0;i<instanceCount&&i<5;i++){
     int y=315+i*46;bool active=i==selected;
     box(r,100,y,555,36,active?col(22,83,143):col(18,29,48));
     box(r,100,y,555,36,active?col(90,165,235):col(37,65,99),true);
     drawText(r,instances[i],124,y+12,2,col(240,246,255));
     if(active)drawText(r,"SELECTED",490,y+12,2,col(110,195,255));
   }
   box(r,700,160,470,385,col(10,18,34));box(r,700,160,470,385,col(45,100,160),true);
   drawText(r,"JAVA 8 RUNTIME",730,185,3,col(115,180,245));
   drawText(r,java8VersionConfirmed?"JAVA 8 FOUND":(java8ExecutableFound?"JAVA 8 CHECK FAILED":"JAVA 8 NOT FOUND"),730,230,2,java8VersionConfirmed?col(100,220,160):col(255,190,100));
   drawText(r,java8VersionConfirmed?"VERSION 1.8 CONFIRMED":"RUNTIME NOT VERIFIED",730,265,2,java8VersionConfirmed?col(100,220,160):col(255,190,100));
   drawText(r,"JAVA EXECUTION NOT TESTED",730,298,2,col(255,190,100));
   drawText(r,"JAVA 8 TEST SOURCE CREATED",730,335,2,col(150,185,225));
   if(graphicsTexture){
     SDL_Rect dst{845,370,150,150};
     double angle=static_cast<double>(SDL_GetTicks()%12000)*0.03;
     graphicsDrawPass=(SDL_RenderCopyEx(r,graphicsTexture,nullptr,&dst,angle,nullptr,SDL_FLIP_NONE)==0);
   }else graphicsDrawPass=false;
   drawText(r,"JAVA8 HOME: RUNTIMES/JAVA8",730,515,2,col(150,185,225));
   drawText(r,"TRIANGLE RESCAN",104,570,2,col(115,155,205));
   drawText(r,"OPTIONS EXIT",430,570,2,col(115,155,205));
   drawText(r,"V0.8 - JAVA 8 RUNTIME FOUNDATION",104,600,2,col(80,115,160));
   SDL_RenderPresent(r);SDL_Delay(16);
 }
 logLine("ORBIT_CRAFT_V08: EXIT_REQUESTED");
 if(pad>=0)scePadClose(pad);
 if(graphicsTexture)SDL_DestroyTexture(graphicsTexture);
 SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();
 logLine("ORBIT_CRAFT_V08: SDL_CLEANUP_DONE");
 stayAlive();
}
