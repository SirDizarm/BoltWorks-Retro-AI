/* BoltWorks Retro AI - Daniel Rydin, MIT.
   TinyStories 15M v0. 8 vocabulary tiles, 6 transformer layers, 1 norms file. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
enum {D=288, H=768, L=6, V=32000, TILE=4000, EMB=D*TILE,
      M=D*D, F=D*H, LAYER=4*M+3*F, NORMS=(2*L+1)*D};
typedef struct {float scale; unsigned char pair[16];} QBlock;
static QBlock tile[EMB/32];
static float norm[NORMS];
static HANDLE shards[15];
static int loaded=-1;
static unsigned reads;
static FILE *trace;
static unsigned hash_bytes(unsigned h,const void *ptr,unsigned n){
 const unsigned char *p=ptr;
 while(n--)h=(h^*p++)*16777619u;
 return h;
}
static unsigned part_size(int i){return i==14?sizeof(norm):(i<8?EMB:LAYER)/32*sizeof(QBlock);}
static void *part_data(int i){return i==14?(void*)norm:(void*)tile;}
static void part_name(wchar_t *name,int i){swprintf(name,40,L"STORY15\\PART%02d.BWR",i);}
static int save_part(int i){
 wchar_t name[40];part_name(name,i);
 HANDLE h=CreateFileW(name,GENERIC_WRITE,0,NULL,CREATE_NEW,0,NULL);
 if(h==INVALID_HANDLE_VALUE)return 0;
 DWORD n=part_size(i),w;void *p=part_data(i);
 unsigned header[]={0x31525742u,i,n,hash_bytes(2166136261u,p,n)};
 int ok=WriteFile(h,header,sizeof header,&w,NULL)&&w==sizeof header&&WriteFile(h,p,n,&w,NULL)&&w==n;
 CloseHandle(h);return ok;
}
static int pack_matrix(FILE *f,int offset,int len,int dest){
 if(fseek(f,28+4*offset,SEEK_SET))return 0;
 float x[32];
 for(int j=0;j<len/32;j++){
  if(fread(x,sizeof x,1,f)!=1)return 0;
  float peak=0;
  for(int k=0;k<32;k++)if(fabs(x[k])>peak)peak=fabs(x[k]);
  QBlock *q=tile+dest/32+j;
  q->scale=peak?peak/7:1;
  for(int k=0;k<16;k++){
   int a=(int)floor(x[2*k]/q->scale+8.5);
   int b=(int)floor(x[2*k+1]/q->scale+8.5);
   q->pair[k]=a|(b<<4);
  }
 }
 return 1;
}
static int split_model(const wchar_t *input){
 FILE *f=_wfopen(input,L"rb");if(!f)return 40;
 unsigned hash=2166136261u;
 size_t n;
 while((n=fread(tile,1,sizeof tile,f))>0)hash=hash_bytes(hash,tile,n);
 if(ferror(f)||ftell(f)!=60816028||hash!=SOURCE_FNV){fclose(f);return 41;}
 if(!CreateDirectoryW(L"STORY15",NULL)){fclose(f);return 42;}
 int ok=1;
 for(int i=0;i<8&&ok;i++)ok=pack_matrix(f,i*EMB,EMB,0)&&save_part(i);
 int att=V*D,q=att+L*D,ff=q+4*M*L,up=ff+L*D,last=up+3*F*L;
 for(int i=0;i<L&&ok;i++){
  for(int j=0;j<4&&ok;j++)ok=pack_matrix(f,q+(j*L+i)*M,M,j*M);
  for(int j=0;j<3&&ok;j++)ok=pack_matrix(f,up+(j*L+i)*F,F,4*M+j*F);
  if(ok)ok=save_part(8+i);
 }
 int off[]={att,ff,last};
 for(int i=0;i<3&&ok;i++){
  int count=i==2?D:L*D;
  ok=!fseek(f,28+4*off[i],SEEK_SET)&&fread(norm+i*L*D,4,count,f)==(unsigned)count;
 }
 fclose(f);return ok&&save_part(14)?0:43;
}
static int load_part(int i,int verify){
 if(loaded==i&&!verify)return 1;
 HANDLE h=shards[i];unsigned head[4];DWORD got,n=part_size(i);
 if(SetFilePointer(h,0,NULL,FILE_BEGIN)!=0||!ReadFile(h,head,16,&got,NULL)||got!=16||
    head[0]!=0x31525742u||head[1]!=(unsigned)i||head[2]!=n||
    !ReadFile(h,part_data(i),n,&got,NULL)||got!=n||
    (verify&&hash_bytes(2166136261u,part_data(i),n)!=head[3]))return 0;
 if(i!=14)loaded=i;
 reads++;return 1;
}
static int open_parts(const wchar_t *home){
 for(int i=0;i<15;i++){
  wchar_t name[40],path[MAX_PATH];part_name(name,i);
  if(wcslen(home)+42>=MAX_PATH)return 0;
  swprintf(path,MAX_PATH,L"%ls\\%ls",home,name);
  shards[i]=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
  DWORD high=0;
  if(shards[i]==INVALID_HANDLE_VALUE||GetFileSize(shards[i],&high)!=16+part_size(i)||high||!load_part(i,1)){
    fprintf(trace,"Missing or damaged part %02d. Copy the full STORY15 folder again.\n",i);return 0;
  }
 }
 fprintf(trace,"15 parts verified. Weight buffer: %lu bytes.\n",(unsigned long)sizeof tile);
 return 1;
}
static void need(int i){if(!load_part(i,0)){fprintf(trace,"Read error part %d\n",i);exit(45);}}
static void embedding(float *out,int token){
 need(token/TILE);
 QBlock *q=tile+(token%TILE)*D/32;
 for(int j=0;j<D/32;j++,q++)for(int k=0;k<16;k++){
  int b=q->pair[k];*out++=((b&15)-8)*q->scale;*out++=((b>>4)-8)*q->scale;
 }
}
static void qmul(float *out,float *x,int offset,int cols,int rows){
 QBlock *q=tile+offset/32;
 for(int r=0;r<rows;r++){
  float sum=0;float *a=x;
  for(int j=0;j<cols/32;j++,q++){
   float block=0;
   for(int k=0;k<16;k++){
    int b=q->pair[k];block+=a[0]*((b&15)-8)+a[1]*((b>>4)-8);a+=2;
   }
   sum+=block*q->scale;
  }
  out[r]=sum;
 }
}
