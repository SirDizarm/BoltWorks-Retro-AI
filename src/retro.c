/* Copyright (c) 2026 Daniel Rydin. MIT. Engine notices are in source/LICENSE-engine.txt. */
#define TESTING
#include "run.c"
#include <windows.h>
#include <shellapi.h>
#include <psapi.h>
#include <cpuid.h>

#include <commdlg.h>
#include "parts.h"
#include "forward.h"
#include "art.h"
int xp_rea_scan(const wchar_t*,const wchar_t*);
enum { GO=100, STOP, OPEN_PAGE, OPEN_FOLDER, PROMPT, OUTPUT, STATUS, BIG, ART, GAME, REA, SPLIT, WATCH, ART_PROMPT, FILTER, EDIT_STORY, EDIT_ART };
static HWND app, prompt_box, output_box, status_box, image_box, art_box, keyword, board_box[9];
static HANDLE child;
static wchar_t exe_path[MAX_PATH], home_path[MAX_PATH], job_path[MAX_PATH], selected[MAX_PATH];
static DWORD started;
static int sequence, finished, action;
static HBITMAP image;
static int join_path(wchar_t *out, const wchar_t *dir, const wchar_t *name) {
    if(wcslen(dir)+wcslen(name)+2>=MAX_PATH)return 0;
    swprintf(out,MAX_PATH,L"%ls\\%ls",dir,name); return 1;
}
static void set_status(const wchar_t *text) {if(status_box)SetWindowTextW(status_box,text);}
static void fail(const wchar_t *text) {
    wchar_t buffer[700]; swprintf(buffer,700,L"%ls\r\nWindows error: %lu\r\nCopy this EXE into a writable folder with a short path, then try again.",text,GetLastError());
    MessageBoxW(app,buffer,L"BoltWorks Retro AI",MB_OK|MB_ICONERROR);set_status(text);
}
static int save_bytes(const wchar_t *path,const void *bytes,DWORD size) {
    HANDLE f=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    DWORD done=0; if(f==INVALID_HANDLE_VALUE)return 0;
    int ok=WriteFile(f,bytes,size,&done,NULL)&&done==size;CloseHandle(f);return ok;
}
static void hardware_report(void) {
    wchar_t path[MAX_PATH]; join_path(path,job_path,L"REPORT.TXT");
    OSVERSIONINFOEXW os; MEMORYSTATUSEX mem; SYSTEM_INFO sys;
    memset(&os,0,sizeof(os));os.dwOSVersionInfoSize=sizeof(os);GetVersionExW((OSVERSIONINFOW*)&os);
    memset(&mem,0,sizeof(mem));mem.dwLength=sizeof(mem);GlobalMemoryStatusEx(&mem);GetSystemInfo(&sys);
    unsigned a,b,c,d;char brand[49]={0};
    if(__get_cpuid_max(0x80000000,NULL)>=0x80000004)for(unsigned i=0;i<3;i++){__cpuid(0x80000002+i,a,b,c,d);memcpy(brand+16*i,&a,4);memcpy(brand+16*i+4,&b,4);memcpy(brand+16*i+8,&c,4);memcpy(brand+16*i+12,&d,4);}
    const char *requirements="Native 32-bit XP 5.1 target; x87 maths; no SSE2, .NET or GPU required.";
    const char *description=action==BIG?"TinyStories 15M Q4, 15 streamed parts":action==ART?"Retro neural sprites":action==REA?"Read-only Mini REA":"TinyStories 260K";
    char text[2200];int n=snprintf(text,sizeof(text),"BoltWorks Retro AI 0.1.1\r\n%s\r\nOS reported: %lu.%lu build %lu, service pack %u.%u\r\nCPU: %s\r\nProcessor count: %lu; CPU type: %lu; SSE2 reported: %s\r\nRAM total: %.1f MiB; available: %.1f MiB\r\nModel: %s\r\nOnly selected input files are read. No network access.\r\nResults are written beside this app.\r\nThe page can also be generated on newer Windows: this report must actually show XP 5.1 for an XP claim.\r\n",requirements,(unsigned long)os.dwMajorVersion,(unsigned long)os.dwMinorVersion,(unsigned long)os.dwBuildNumber,os.wServicePackMajor,os.wServicePackMinor,brand,(unsigned long)sys.dwNumberOfProcessors,(unsigned long)sys.dwProcessorType,IsProcessorFeaturePresent(PF_XMMI64_INSTRUCTIONS_AVAILABLE)?"yes":"no",mem.ullTotalPhys/1048576.0,mem.ullAvailPhys/1048576.0,description);
    save_bytes(path,text,(DWORD)n);
}
static int create_job(void) {
    SYSTEMTIME now;GetLocalTime(&now);
    for(int tries=0;tries<50;tries++){
        wchar_t name[100];swprintf(name,100,L"XP-RUN-%04u%02u%02u-%02u%02u%02u-%lu-%d",now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,(unsigned long)GetCurrentProcessId(),++sequence);
        if(!join_path(job_path,home_path,name))return 0;
        if(CreateDirectoryW(job_path,NULL)){hardware_report();return 1;}
        if(GetLastError()!=ERROR_ALREADY_EXISTS)return 0;
    }return 0;
}
static int unpack(int id,const wchar_t *name) {
    HMODULE mod=GetModuleHandleW(NULL);HRSRC r=FindResourceW(mod,MAKEINTRESOURCEW(id),RT_RCDATA);
    HGLOBAL data=r?LoadResource(mod,r):NULL; wchar_t path[MAX_PATH];
    return data&&join_path(path,job_path,name)&&save_bytes(path,LockResource(data),SizeofResource(mod,r));
}
static int embedded_transformer(Transformer *t) {
    HMODULE mod=GetModuleHandleW(NULL);HRSRC r=FindResourceW(mod,MAKEINTRESOURCEW(201),RT_RCDATA);
    HGLOBAL data=r?LoadResource(mod,r):NULL;const unsigned char *bytes=data?LockResource(data):NULL;
    if(!bytes||SizeofResource(mod,r)<sizeof(Config))return 0;
    memset(t,0,sizeof(*t));memcpy(&t->config,bytes,sizeof(Config));
    Config *p=&t->config;int shared=p->vocab_size>0;p->vocab_size=abs(p->vocab_size);
    if(p->dim<1||p->dim>512||p->hidden_dim<1||p->hidden_dim>4096||p->n_layers<1||p->n_layers>16||p->n_heads<1||p->dim%p->n_heads||p->n_kv_heads<1||p->n_heads%p->n_kv_heads||p->vocab_size<256||p->vocab_size>32768||p->seq_len<2||p->seq_len>2048)return 0;
    /* Only the trusted build-time resource is accepted; no arbitrary model parsing here. */
    size_t kv=(size_t)p->dim*p->n_kv_heads/p->n_heads;
    size_t floats=(size_t)p->vocab_size*p->dim+(size_t)p->n_layers*(2*p->dim+2*p->dim*p->dim+2*p->dim*kv+3*p->dim*p->hidden_dim)+p->dim+(size_t)p->seq_len*(p->dim/p->n_heads);
    if(!shared)floats+=(size_t)p->vocab_size*p->dim;
    if(sizeof(Config)+floats*sizeof(float)!=SizeofResource(mod,r))return 0;
    memory_map_weights(&t->weights,p,(float*)(bytes+sizeof(Config)),shared);malloc_run_state(&t->state,p);return 1;
}
static void html_escape(FILE *f,const char *s) {
    while(*s){switch(*s){case '&':fputs("&amp;",f);break;case '<':fputs("&lt;",f);break;case '>':fputs("&gt;",f);break;case '"':fputs("&quot;",f);break;case '\'':fputs("&#39;",f);break;default:if((unsigned char)*s>=32||*s=='\n'||*s=='\r'||*s=='\t')fputc((unsigned char)*s,f);}s++;}
}
static int worker(int big) {
    FILE *log=fopen("MODEL.LOG","wb");if(!log)return 20;
    trace=log;
    setvbuf(log,NULL,_IONBF,0);fputs("Loading story model. Inference uses CPU x87; no SSE2.\n",log);
    FILE *request=fopen("PROMPT.TXT","rb");if(!request){fclose(log);return 21;}
    char prompt[512]={0};size_t len=fread(prompt,1,sizeof(prompt)-1,request);fclose(request);prompt[len]=0;
    Transformer transformer;Tokenizer tokenizer;Sampler sampler;
    if(big){
        if(!open_parts(home_path))return 44;
        memset(&transformer,0,sizeof transformer);
        transformer.config=(Config){D,H,L,6,6,V,128};
        malloc_run_state(&transformer.state,&transformer.config);
    }else if(!embedded_transformer(&transformer)){fputs("Invalid embedded model. Copy the original EXE again.\n",log);fclose(log);return 25;}
    build_tokenizer(&tokenizer,"TOK.BIN",transformer.config.vocab_size);
    build_sampler(&sampler,transformer.config.vocab_size,0.8f,0.9f,42);
    FILE *out=fopen("TEXT.TXT","wb");if(!out){fclose(log);return 22;}setvbuf(out,NULL,_IONBF,0);
    fputs(prompt,out);char story[16000];size_t used=strlen(prompt);memcpy(story,prompt,used+1);
    int tokens[1024],count=0;encode(&tokenizer,prompt,1,0,tokens,&count);
    if(count<1||count>=transformer.config.seq_len){fputs("Prompt too long.\n",log);fclose(out);fclose(log);return 23;}
    DWORD start=GetTickCount();int token=tokens[0],generated=0;
    int limit=count-1+(big?80:128);if(limit>transformer.config.seq_len)limit=transformer.config.seq_len;
    for(int pos=0;pos<limit;pos++){
        float *logits=big?split_forward(&transformer,token,pos):forward(&transformer,token,pos);
        int next=pos<count-1?tokens[pos+1]:sample(&sampler,logits);
        if(next==1||next==2)break;
        if(pos>=count-1){char *piece=decode(&tokenizer,token,next);size_t n=strlen(piece);if(used+n>=sizeof(story)-1)break;memcpy(story+used,piece,n);used+=n;story[used]=0;fwrite(piece,1,n,out);generated++;if(generated%8==0)fprintf(log,"Generated %d tokens; %.1f seconds\n",generated,(GetTickCount()-start)/1000.0);}
        token=next;
    }
    int ok=!ferror(out);if(fclose(out)!=0)ok=0;
    PROCESS_MEMORY_COUNTERS memory;memset(&memory,0,sizeof(memory));memory.cb=sizeof(memory);GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory));
    if(big)fprintf(log,"Part reads including verification: %u\n",reads);
    double seconds=(GetTickCount()-start)/1000.0;
    fprintf(log,"Generated continuation tokens: %d\nInference seconds: %.3f\nPeak process working set: %.2f MiB\n",generated,seconds,memory.PeakWorkingSetSize/1048576.0);
    FILE *page=fopen("PAGE.HTM","wb");if(!page)ok=0;
    if(page){fprintf(page,"<!DOCTYPE html><html><head><meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\"><title>Local AI story demo</title><style>body{background:#e8eef5;color:#182a3a;font-family:Arial,sans-serif;margin:32px}#page{max-width:760px;background:white;padding:28px;border:2px solid #547da3}h1{color:#235d87}p{line-height:1.6}.story{white-space:pre-wrap;font-size:18px}.note{font-size:13px;color:#425870}</style></head><body><div id=\"page\"><h1>A story from a tiny local AI</h1><p class=\"note\">BoltWorks Retro AI &middot; offline CPU inference &middot;  %s </p><p class=\"story\">",big?"TinyStories 15M Q4":"TinyStories 260K");html_escape(page,story);fprintf(page,"</p><p class=\"note\">%d generated tokens in %.2f seconds. The AI continued the supplied opening; the application supplied this HTML layout. This is a story-model demonstration, not AI-generated website code. See REPORT.TXT for the actual host OS and hardware.</p></div></body></html>",generated,seconds);if(ferror(page))ok=0;if(fclose(page)!=0)ok=0;}
    free_sampler(&sampler);free_tokenizer(&tokenizer);free_run_state(&transformer.state);
    fprintf(log,"Result: %s\n",ok&&generated>0?"complete":"failed");fclose(log);return ok&&generated>0?0:24;
}
static void show_text(void) {
    wchar_t path[MAX_PATH];join_path(path,job_path,L"TEXT.TXT");HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE)return;
    char bytes[17000];DWORD n=0;ReadFile(f,bytes,sizeof(bytes)-1,&n,NULL);CloseHandle(f);bytes[n]=0;

    if(n==0){join_path(path,job_path,L"MODEL.LOG");f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);if(f!=INVALID_HANDLE_VALUE){ReadFile(f,bytes,sizeof(bytes)-1,&n,NULL);CloseHandle(f);bytes[n]=0;}}

    wchar_t text[17000];int size=MultiByteToWideChar(CP_UTF8,0,bytes,(int)n,text,16999);text[size]=0;SetWindowTextW(output_box,text);
}
static HWND control(const wchar_t *type,const wchar_t *label,DWORD style,int x,int y,int w,int h,int id) {
    HWND item=CreateWindowExW(type[0]=='E'?WS_EX_CLIENTEDGE:0,type,label,WS_CHILD|WS_VISIBLE|style,x,y,w,h,app,(HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
    SendMessageW(item,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);return item;
}
static char board[10],turn;
static int auto_play;
static void panel(int which){
 KillTimer(app,2);
 ShowWindow(output_box,which==0?SW_SHOW:SW_HIDE);
 ShowWindow(image_box,which==1?SW_SHOW:SW_HIDE);
 for(int i=0;i<9;i++)ShowWindow(board_box[i],which==2?SW_SHOW:SW_HIDE);
}
static void move_at(int pos){
 if(pos<0||pos>=9||board[pos]!='.'||winner(board))return;
 board[pos]=turn;
 SetWindowTextW(board_box[pos],turn=='X'?L"X":L"O");
 turn=turn=='X'?'O':'X';
 char w=winner(board);
 if(w){KillTimer(app,2);set_status(w=='-'?L"Draw. Choose Play or Watch for another game.":w=='X'?L"X wins!":L"O wins!");}
 else if(auto_play||turn=='O'){set_status(L"Neural player thinking...");SetTimer(app,2,850,NULL);}
 else set_status(L"Your move. You are X.");
}
static void set_busy(int busy){
 int ids[]={GO,BIG,GAME,WATCH,ART,REA,SPLIT};
 for(int i=0;i<7;i++)EnableWindow(GetDlgItem(app,ids[i]),!busy);
 EnableWindow(GetDlgItem(app,STOP),busy);
 EnableWindow(GetDlgItem(app,OPEN_PAGE),!busy&&finished);
}
static void complete(int cancel){
 DWORD code;
 if(cancel){TerminateProcess(child,125);WaitForSingleObject(child,3000);}
 GetExitCodeProcess(child,&code);CloseHandle(child);child=NULL;KillTimer(app,1);
 double seconds=(GetTickCount()-started)/1000.;
 wchar_t p[MAX_PATH],msg[600];char line[180];
 int n=snprintf(line,sizeof line,"Worker exit %lu\r\nElapsed %.2f seconds\r\n",(unsigned long)code,seconds);
 join_path(p,job_path,L"RESULTS.TXT");save_bytes(p,line,n);
 finished=!code;
 show_text();
 if(!code&&action==ART){
  join_path(p,job_path,L"SCENE.BMP");
  HBITMAP next=LoadImageW(NULL,p,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  if(next){SendMessageW(image_box,STM_SETIMAGE,IMAGE_BITMAP,(LPARAM)next);if(image)DeleteObject(image);image=next;panel(1);}
 }
 swprintf(msg,600,L"%ls in %.2f seconds. %ls",cancel?L"Stopped":code?L"Failed":L"Done",seconds,job_path);
 set_status(code==44?L"Missing or damaged STORY15 files. Copy all 15 parts beside RETRO.EXE in STORY15.":code==51?L"Try a house, tree, flower, rocket, car, cat, rabbit, robot, boat, castle, fish or smiley.":msg);
 set_busy(0);
}
static int choose(int id){
 OPENFILENAMEW p={0};selected[0]=0;p.lStructSize=sizeof p;p.hwndOwner=app;
 p.lpstrFilter=id==REA?L"Program or library\0*.exe;*.dll\0":L"TinyStories 15M original (stories15M.bin)\0*.bin\0";
 p.lpstrFile=selected;p.nMaxFile=MAX_PATH;p.Flags=OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_DONTADDTORECENT;
 return GetOpenFileNameW(&p);
}
static void begin(int id){
 if(child)return;
 if((id==REA||id==SPLIT)&&!choose(id))return;
 if(id==SPLIT){
  if(!SetCurrentDirectoryW(home_path))return;
  int rc=split_model(selected);
  set_status(rc==42?L"STORY15 already exists. Use a fresh folder to split again.":rc?L"Check space and use the original TinyStories 15M binary only.":L"Created STORY15 beside RETRO.EXE. Copy both to the laptop.");return;
 }
 action=id;finished=0;set_busy(0);panel(0);SetWindowTextW(output_box,L"");
 if(!create_job()){fail(L"Cannot create run folder.");return;}
 wchar_t s[128],file[MAX_PATH];char bytes[512];
 GetWindowTextW(id==ART?art_box:id==REA?keyword:prompt_box,s,128);
 int n=WideCharToMultiByte(CP_UTF8,0,s,-1,bytes,sizeof bytes,NULL,NULL);
 join_path(file,job_path,L"PROMPT.TXT");
 if(n<=1&&id!=REA){set_status(L"Enter a short prompt in the matching box first.");return;}
 if(!n||!save_bytes(file,bytes,n-1)){fail(L"Could not save prompt.");return;}
 wchar_t command[900];
 swprintf(command,900,L"\"%ls\" --run %d \"%ls\" \"%ls\"",exe_path,id,job_path,id==REA?selected:L"none");
 STARTUPINFOW si={0};si.cb=sizeof si;PROCESS_INFORMATION pi={0};started=GetTickCount();
 if(!CreateProcessW(exe_path,command,NULL,NULL,FALSE,CREATE_NO_WINDOW,NULL,job_path,&si,&pi)){fail(L"Worker failed.");return;}
 child=pi.hProcess;CloseHandle(pi.hThread);set_busy(1);SetTimer(app,1,400,NULL);
 set_status(id==BIG?L"Verifying and streaming STORY15. Keep the files connected. Stop is available.":L"Running locally...");
}
static void select_prompt(HWND edit){
 SetFocus(edit);
 SendMessageW(edit,EM_SETSEL,0,-1);
 if(!child)set_status(L"Type to replace the selection. F2 edits the story, F3 edits the picture. Up to 120 characters.");
}
// This is an ordinary top-level window. Route shortcuts here and let the
// native edit controls receive normal keyboard messages directly.
static void dispatch_input(MSG *e){
 if(e->message==WM_KEYDOWN){
  HWND focus=GetFocus();
  if(e->wParam==VK_F2||e->wParam==VK_F3){
   select_prompt(e->wParam==VK_F2?prompt_box:art_box);return;
  }
  if(e->wParam==VK_TAB){
   HWND next=GetNextDlgTabItem(app,focus,GetKeyState(VK_SHIFT)<0);
   if(next)SetFocus(next);
   return;
  }
  if(e->wParam=='A'&&GetKeyState(VK_CONTROL)<0 &&
     (focus==prompt_box||focus==art_box||focus==keyword||focus==output_box)){
   SendMessageW(focus,EM_SETSEL,0,-1);return;
  }
  if(e->wParam==VK_RETURN && focus && GetParent(focus)==app){
   if(focus==prompt_box||focus==art_box||focus==keyword){
    if(!child)begin(focus==prompt_box?GO:focus==art_box?ART:REA);
   }else if(focus!=output_box)SendMessageW(focus,BM_CLICK,0,0);
   return;
  }
 }
 TranslateMessage(e);DispatchMessageW(e);
}
static LRESULT CALLBACK ui(HWND h,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_CREATE:{
  app=h;
  control(L"STATIC",L"BOLTWORKS  /  RETRO AI      0.1.1    |      Local CPU     +     x87     |     Daniel Rydin",0,14,9,680,18,0);
  control(L"BUTTON",L"Edit story",WS_TABSTOP,14,31,76,28,EDIT_STORY);
  prompt_box=control(L"EDIT",L"Once upon a time, a little rabbit found a key.",WS_TABSTOP|ES_AUTOHSCROLL,94,33,334,24,PROMPT);
  control(L"BUTTON",L"Tiny story",WS_TABSTOP,436,31,96,28,GO);
  control(L"BUTTON",L"Split story 15M",WS_TABSTOP,538,31,158,28,BIG);
  control(L"BUTTON",L"Edit art",WS_TABSTOP,14,62,76,28,EDIT_ART);
  art_box=control(L"EDIT",L"A red car and two green trees at sunset",WS_TABSTOP|ES_AUTOHSCROLL,94,64,334,24,ART_PROMPT);
  control(L"BUTTON",L"Draw from text",WS_TABSTOP,436,62,126,28,ART);
  control(L"BUTTON",L"Pack 15M file...",WS_TABSTOP,568,62,128,28,SPLIT);
  keyword=control(L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,14,95,142,24,FILTER);
  control(L"BUTTON",L"REA: search EXE",WS_TABSTOP,161,93,136,28,REA);
  control(L"BUTTON",L"Play tic-tac-toe",WS_TABSTOP,303,93,134,28,GAME);
  control(L"BUTTON",L"Watch AI vs AI",WS_TABSTOP,443,93,119,28,WATCH);
  control(L"BUTTON",L"Stop worker",WS_TABSTOP,568,93,128,28,STOP);
  SendMessageW(prompt_box,EM_SETLIMITTEXT,120,0);
  SendMessageW(art_box,EM_SETLIMITTEXT,120,0);
  SendMessageW(keyword,EM_SETLIMITTEXT,120,0);
  output_box=control(L"EDIT",L"Start with Tiny story. Split story 15M reads the prepared STORY15 folder.\r\n\r\nPixel art: name up to four subjects in order. Try colors, sizes, snow, sea or night.\r\nHouse, tree, flower, rocket, car, cat, rabbit, robot, boat, castle, fish, smiley.\r\n\r\nREA: enter a keyword in the small box, then choose a file to read. A blank box finds phrases.\r\n\r\nNo network or setup required. Run from a writable folder.",WS_TABSTOP|ES_READONLY|ES_MULTILINE|WS_VSCROLL,14,128,682,320,OUTPUT);
  image_box=control(L"STATIC",L"",SS_BITMAP,67,128,576,320,0);
  HFONT font=CreateFontW(-48,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Arial");
  for(int i=0;i<9;i++){board_box[i]=control(L"BUTTON",L"",WS_TABSTOP,204+i%3*102,136+i/3*102,99,99,300+i);SendMessageW(board_box[i],WM_SETFONT,(WPARAM)font,TRUE);}
  control(L"BUTTON",L"Open result",WS_TABSTOP,14,458,119,28,OPEN_PAGE);
  control(L"BUTTON",L"Output folder",WS_TABSTOP,140,458,119,28,OPEN_FOLDER);
  status_box=control(L"STATIC",L"Click Edit story (F2) or Edit art (F3), then type your own prompt.",0,269,455,428,56,STATUS);
  panel(0);set_busy(0);return 0;}
 case WM_TIMER:
  if(wp==1&&child){DWORD rc=0;show_text();GetExitCodeProcess(child,&rc);if(rc!=STILL_ACTIVE)complete(0);}
  if(wp==2&&!child&&(action==GAME||action==WATCH)){KillTimer(h,2);move_at(play(board,turn));}return 0;
 case WM_COMMAND:{
  if(HIWORD(wp)!=BN_CLICKED)return 0;
  int id=LOWORD(wp);
  if(id==EDIT_STORY||id==EDIT_ART){select_prompt(id==EDIT_STORY?prompt_box:art_box);return 0;}
  if(id==STOP&&child)complete(1);
  else if(id==OPEN_FOLDER)ShellExecuteW(h,L"open",job_path[0]?job_path:home_path,NULL,NULL,SW_SHOWNORMAL);
  else if(id==OPEN_PAGE&&finished){wchar_t file[MAX_PATH];join_path(file,job_path,action==ART?L"SCENE.BMP":action==REA?L"TEXT.TXT":L"PAGE.HTM");ShellExecuteW(h,L"open",file,NULL,NULL,SW_SHOWNORMAL);}
  else if(id==GAME||id==WATCH){
   action=id;finished=0;set_busy(0);panel(2);strcpy(board,".........");turn='X';auto_play=id==WATCH;
   for(int i=0;i<9;i++)SetWindowTextW(board_box[i],L"");
   set_status(auto_play?L"Watching two neural players.":L"You are X. Pick a square.");
   if(auto_play)SetTimer(h,2,850,NULL);
  }else if(id>=300&&id<309&&action==GAME&&turn=='X')move_at(id-300);
  else if(id==GO||id==BIG||id==ART||id==SPLIT||id==REA)begin(id);
  return 0;}
 case WM_CLOSE:if(child){if(MessageBoxW(h,L"Stop the active job and close?",L"Retro AI",MB_YESNO)!=IDYES)return 0;complete(1);}DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,LPWSTR cmd,int show){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
 if(!GetModuleFileNameW(NULL,exe_path,MAX_PATH)||wcslen(exe_path)>MAX_PATH-85)return 30;
 wcscpy(home_path,exe_path);*wcsrchr(home_path,L'\\')=0;
 int argc;wchar_t **args=CommandLineToArgvW(GetCommandLineW(),&argc);
 if(argc==3&&!wcscmp(args[1],L"--pack"))return split_model(args[2]);
 if(argc==2&&!wcscmp(args[1],L"--game-test")){
  strcpy(board,".........");turn='X';
  while(!winner(board)){int i=play(board,turn);if(i<0||board[i]!='.')return 71;board[i]=turn;turn=turn=='X'?'O':'X';}
  return winner(board)=='-'?0:72;
 }
 if(argc==5&&!wcscmp(args[1],L"--run")){
  int id=_wtoi(args[2]);if(wcslen(args[3])>=MAX_PATH-20||!SetCurrentDirectoryW(args[3]))return 31;
  wcscpy(job_path,args[3]);
  if(id==ART||id==REA){
   char q[512]={0};FILE *f=fopen("PROMPT.TXT","rb");if(!f)return 32;
   fread(q,1,511,f);fclose(f);
   if(id==ART)return paint(q);
   wchar_t query[512];if(!MultiByteToWideChar(CP_UTF8,0,q,-1,query,512))return 33;
   if(!freopen("TEXT.TXT","w",stdout))return 34;
   return xp_rea_scan(args[4],query);
  }
  if(!unpack(id==BIG?203:202,L"TOK.BIN"))return 35;
  return worker(id==BIG);
 }
 WNDCLASSW c={0};c.lpfnWndProc=ui;c.hInstance=inst;c.lpszClassName=L"BWR01";c.hCursor=LoadCursor(NULL,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 RegisterClassW(&c);
 HWND h=CreateWindowW(c.lpszClassName,L"BoltWorks Retro AI 0.1.1",WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,722,545,NULL,NULL,inst,NULL);
 if(!h)return 60;
 // Exercise the real GUI and child-process path without taking keyboard focus.
 if(argc==2&&!wcscmp(args[1],L"--check-ui")){
  MSG e;
  int tests[]={BIG,ART,GO};
  for(int i=0;i<3;i++){
   HWND edit=tests[i]==ART?art_box:prompt_box;
   const wchar_t *phrase=i==0?L"A tiny dog found a hat.":i==1?L"Blue castle in snow":L"The happy frog jumped.";
   if(!IsWindowEnabled(edit)||(GetWindowLongW(edit,GWL_STYLE)&ES_READONLY))return 83;
   SendMessageW(h,WM_COMMAND,tests[i]==ART?EDIT_ART:EDIT_STORY,0);
   for(const wchar_t *c=phrase;*c;c++)SendMessageW(edit,WM_CHAR,*c,1);
   SendMessageW(edit,WM_CHAR,'!',1);SendMessageW(edit,WM_CHAR,VK_BACK,1);
   wchar_t check[128];GetWindowTextW(edit,check,128);
   if(wcscmp(check,phrase))return 84;
   SendMessageW(h,WM_COMMAND,tests[i],0);if(!child)return 80;
   while(child){
    while(PeekMessageW(&e,NULL,0,0,PM_REMOVE))DispatchMessageW(&e);
    if(GetTickCount()-started>90000){complete(1);return 81;}
    Sleep(20);
   }
   if(!finished||(action==ART&&!image))return 82;
  }
  DestroyWindow(h);return 0;
 }
 ShowWindow(h,show);SetFocus(prompt_box);
 MSG msg;while(GetMessageW(&msg,NULL,0,0)>0)dispatch_input(&msg);return 0;
}

