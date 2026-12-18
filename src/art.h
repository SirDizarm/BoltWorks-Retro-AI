/* Retro neural sprites and native board game. Daniel Rydin, MIT. */
static const float *weights(int id,DWORD bytes){
 HRSRC r=FindResourceW(NULL,MAKEINTRESOURCEW(id),RT_RCDATA);
 return r&&SizeofResource(NULL,r)==bytes?LockResource(LoadResource(NULL,r)):NULL;
}
static const float *dense(const float *w,float *x,int n,float *out,int m,int relu){
 const float *bias=w+n*m;
 for(int i=0;i<m;i++){
  float v=bias[i];
  for(int j=0;j<n;j++)v+=*w++*x[j];
  out[i]=relu&&v<0?0:v;
 }
 return bias+m;
}
static int play(char *board,char player){
 const float *w=weights(304,26172);if(!w)return -1;
 float x[27]={0},a[64],b[64],score[9];
 for(int i=0;i<9;i++)x[3*i+(board[i]=='.'?0:board[i]==player?1:2)]=1;
 w=dense(w+6,x,27,a,64,1);w=dense(w,a,64,b,64,1);dense(w,b,64,score,9,0);
 int best=-1;
 for(int i=0;i<9;i++)if(board[i]=='.'&&(best<0||score[i]>score[best]))best=i;
 return best;
}
static char winner(char *b){
 const char *lines[]={"012","345","678","036","147","258","048","246"};
 for(int i=0;i<8;i++){
  const char *l=lines[i];char c=b[l[0]-48];
  if(c!='.'&&c==b[l[1]-48]&&c==b[l[2]-48])return c;
 }
 return strchr(b,'.')?0:'-';
}
enum {W=144,YMAX=80,ZOOM=4};
static unsigned pixels[YMAX][W];
static unsigned mixrgb(unsigned a,unsigned b,int p){
 unsigned c=0;
 for(int i=0;i<=16;i+=8)c|=((((a>>i)&255)*(100-p)+((b>>i)&255)*p)/100)<<i;
 return c;
}
static int inlist(const char *s,const char *const *list){
 for(int i=0;list[i];i++)if(!strcmp(s,list[i]))return i;
 return -1;
}
static int paint(char *prompt){
 const char *subjects[]={"house","tree","flower","rocket","car","cat","rabbit","robot","boat","castle","fish","smiley",NULL};
 const char *colors[]={"red","green","blue","yellow","pink","purple","orange","white","black","brown","gray","grey","gold","teal",NULL};
 const unsigned rgb[]={0xe04a39,0x40985a,0x427dea,0xffcf39,0xec739e,0x9060ce,0xed8337,0xf5ebd6,0x424459,0x995c38,0x9095a6,0x9095a6,0xefaf32,0x26b8aa};
 const int defaults[]={0,1,4,0,2,6,7,9,0,10,6,3};
 int kind[4],ink[4],width[4],n=0,c=-1,sz=0,repeat=1,night=0,snow=0,sea=0,sunset=0;
 unsigned seed=hash_bytes(2166136261u,prompt,strlen(prompt));
 for(char *p=prompt;*p;p++)*p=isalpha((unsigned char)*p)?tolower((unsigned char)*p):' ';
 for(char *s=strtok(prompt," ");s;s=strtok(NULL," ")){
  int j=inlist(s,colors);if(j>=0){c=j;continue;}
  if(!strcmp(s,"night")||!strcmp(s,"stars")||!strcmp(s,"moon"))night=1;
  if(!strcmp(s,"snow")||!strcmp(s,"winter"))snow=1;
  if(!strcmp(s,"ocean")||!strcmp(s,"water")||!strcmp(s,"sea"))sea=1;
  if(!strcmp(s,"sunset"))sunset=1;
  if(!strcmp(s,"small")||!strcmp(s,"tiny"))sz=-1;
  if(!strcmp(s,"big")||!strcmp(s,"large"))sz=1;
  if(!strcmp(s,"two"))repeat=2;
  if(!strcmp(s,"three"))repeat=3;
  if(!strcmp(s,"bunny"))s="rabbit";
  if(!strcmp(s,"kitten"))s="cat";
  if(!strcmp(s,"cottage"))s="house";
  j=inlist(s,subjects);
  if(j<0&&strlen(s)>2&&s[strlen(s)-1]=='s'){s[strlen(s)-1]=0;j=inlist(s,subjects);}
  if(j<0)continue;
  for(int k=0;k<repeat&&n<4;k++){kind[n]=j;ink[n]=c<0?defaults[j]:c;width[n++]=sz;}
  sz=0;c=-1;repeat=1;
 }
 if(!n)return 51;
 unsigned sky=night?0x101834:sunset?0x71437c:0x418acf,horizon=night?0x505388:sunset?0xffb375:0xd9f4ef;
 for(int y=0;y<YMAX;y++)for(int x=0;x<W;x++){
  seed=1664525u*seed+1013904223u;
  unsigned col=mixrgb(sky,horizon,y*100/62);
  if(y>=61)col=sea?0x287aaf:snow?0xe0efff:night?0x244650:0x68ab68;
  if(y<48&&night&&seed%97==0)col=0xffefbb;
  if((x-119)*(x-119)+(y-15)*(y-15)<65)col=night?0xffefca:0xffdc72;
  if(y>=61&&seed%13==0)col=mixrgb(col,0xffffff,22);
  if(y<61&&y>51+6*sin(x*.085))col=night?0x273350:snow?0xbad1e8:0x42897a;
  pixels[y][x]=col;
 }
 for(int i=0;i<n;i++){
  int side=(n==1?54:n==2?49:n==3?42:34)+width[i]*10;
  if(side>W/n)side=W/n;
  int cx=(2*i+1)*W/(2*n),base=69;
  unsigned main=rgb[ink[i]],pal[]={0,0x192138,main,mixrgb(main,0xffffff,40),mixrgb(main,0x171629,35),0x6fdcec,0xffefc3,0x925435};
  float x[13]={0},a[64],b[64],scores[8192];
  x[kind[i]]=1;x[12]=(int)((seed+i)%7)/3.f-1;
  const float *w=weights(303,(14*64+65*64+65*8192)*4);
  if(!w)return 52;
  w=dense(w,x,13,a,64,1);w=dense(w,a,64,b,64,1);dense(w,b,64,scores,8192,0);
  for(int y=0;y<side;y++)for(int u=0;u<side;u++){
   float *row=scores+8*(y*32/side*32+u*32/side);
   int top=0;for(int k=1;k<8;k++)if(row[k]>row[top])top=k;
   if(top)pixels[base-side+y][cx-side/2+u]=pal[top];
  }
 }
 FILE *f=fopen("SCENE.BMP","wb");if(!f)return 53;
 BITMAPFILEHEADER bf={0};BITMAPINFOHEADER bi={0};
 bf.bfType=0x4d42;bf.bfOffBits=54;bf.bfSize=54+W*YMAX*ZOOM*ZOOM*4;
 bi.biSize=40;bi.biWidth=W*ZOOM;bi.biHeight=YMAX*ZOOM;bi.biPlanes=1;bi.biBitCount=32;
 fwrite(&bf,14,1,f);fwrite(&bi,40,1,f);
 unsigned row[W*ZOOM];
 for(int y=YMAX-1;y>=0;y--){
  for(int u=0;u<W*ZOOM;u++)row[u]=pixels[y][u/ZOOM];
  for(int k=0;k<ZOOM;k++)fwrite(row,sizeof row,1,f);
 }
 int bad=ferror(f);if(fclose(f)||bad)return 53;
 return 0;
}
