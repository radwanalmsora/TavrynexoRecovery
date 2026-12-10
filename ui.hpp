#pragma once
const wchar_t*U[5][22]={
{L"مرحبا بك مع Tavrynexo",L"سيساعدك هذا المعالج في استرداد ملفاتك المحذوفة. أجب على بضعة أسئلة بسيطة.",L"التالي",L"الخلف",L"بدء",L"رسائل",L"ما نوع الملفات؟",L"أين كانت الملفات؟",L"القرص كاملا",L"المستندات",L"سلة المحذوفات",L"جاهز للبحث. حدد الملفات بعد الفحص ثم اضغط استرداد.",L"المعالج",L"البحث عن الملفات المحذوفة",L"الفحص العميق",L"الوقت المتبقي (ثانية): ",L"آخر تعديل",L"التعليق",L"لا توجد عناقيد مكتوب عليها",L"مكتوب فوق جزء منه",L"مكتوب فوقه أو غير مدعوم",L"عثر عليه بالفحص العميق"},
{L"Welcome to Tavrynexo",L"This wizard helps you recover deleted files. Just answer a few simple questions.",L"Next",L"Back",L"Start",L"Emails",L"What type of files?",L"Where were the files?",L"Whole drive",L"Documents",L"Recycle Bin",L"Ready to search. After the scan, tick files and press Recover.",L"Wizard",L"Searching for deleted files",L"Deep scan",L"Seconds remaining: ",L"Last modified",L"Comment",L"No overwritten clusters",L"Partly overwritten",L"Overwritten or unsupported",L"Found by deep scan"},
{L"欢迎使用 Tavrynexo",L"本向导帮助您恢复已删除的文件，只需回答几个简单问题。",L"下一步",L"上一步",L"开始",L"邮件",L"要恢复哪类文件？",L"文件原来在哪里？",L"整个驱动器",L"文档",L"回收站",L"准备就绪。扫描后勾选文件，然后点击恢复。",L"向导",L"正在查找已删除的文件",L"深度扫描",L"剩余秒数：",L"修改时间",L"备注",L"未发现被覆盖的簇",L"部分被覆盖",L"已覆盖或不支持",L"深度扫描发现"},
{L"Bienvenue dans Tavrynexo",L"Cet assistant vous aide à récupérer vos fichiers supprimés. Répondez à quelques questions.",L"Suivant",L"Retour",L"Démarrer",L"E-mails",L"Quel type de fichiers ?",L"Où étaient les fichiers ?",L"Lecteur entier",L"Documents",L"Corbeille",L"Prêt. Après l’analyse, cochez les fichiers puis Récupérer.",L"Assistant",L"Recherche des fichiers supprimés",L"Analyse approfondie",L"Secondes restantes : ",L"Modifié le",L"Commentaire",L"Aucun cluster écrasé",L"Partiellement écrasé",L"Écrasé ou non pris en charge",L"Trouvé par analyse approfondie"},
{L"Willkommen bei Tavrynexo",L"Dieser Assistent hilft, gelöschte Dateien wiederherzustellen. Beantworten Sie einige Fragen.",L"Weiter",L"Zurück",L"Start",L"E-Mails",L"Welche Dateiart?",L"Wo waren die Dateien?",L"Ganzes Laufwerk",L"Dokumente",L"Papierkorb",L"Bereit. Nach dem Scan Dateien ankreuzen und Wiederherstellen.",L"Assistent",L"Suche nach gelöschten Dateien",L"Tiefenscan",L"Sekunden übrig: ",L"Geändert",L"Kommentar",L"Keine Cluster überschrieben",L"Teilweise überschrieben",L"Überschrieben oder nicht unterstützt",L"Per Tiefenscan gefunden"}};
const wchar_t*V(int i){return U[lang][i];}
HWND Wz,Sc,scText,scBar,scLeft;int page=0;ULONGLONG t0;int lastStage=0;
HFONT font(int h,int weight){return CreateFontW(-h,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");}
HWND put(const wchar_t*c,const wchar_t*t,DWORD s,int id,int x,int y,int cx,int cy){HWND h=mk(c,t,s,id);MoveWindow(h,x,y,cx,cy,1);return h;}
// Anti-aliased status badges: tick, exclamation mark, cross.
HBITMAP badge(int state){BITMAPINFO bi{{sizeof(BITMAPINFOHEADER),16,-16,1,32}};DWORD*px;HBITMAP bm=CreateDIBSection(0,&bi,0,(void**)&px,0,0);
 auto seg=[](double x,double y,double ax,double ay,double bx,double by){double dx=bx-ax,dy=by-ay,t=((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy);t=t<0?0:t>1?1:t;return hypot(x-ax-t*dx,y-ay-t*dy)<1.1;};
 int col[3][3]={{220,53,69},{245,148,20},{25,160,90}};
 for(int y=0;y<16;y++)for(int x=0;x<16;x++){int in=0,white=0;for(int k=0;k<16;k++){double X=x+(k%4+.5)/4,Y=y+(k/4+.5)/4;if(hypot(X-8,Y-8)>7.5)continue;in++;
    white+=state==2?seg(X,Y,4.5,8.5,7,11)||seg(X,Y,7,11,11.5,5.5):state==1?seg(X,Y,8,4.5,8,8.5)||seg(X,Y,8,11.5,8,11.6):seg(X,Y,5.5,5.5,10.5,10.5)||seg(X,Y,10.5,5.5,5.5,10.5);}
  DWORD v=(DWORD)(in*255/16)<<24;for(int c=0;c<3;c++)v|=(DWORD)((col[state][c]*(in-white)+255*white)/16)<<(16-8*c);px[y*16+x]=v;}
 return bm;}
const wchar_t*Y(int);bool askImage();
void closeWizard(){EnableWindow(W,1);DestroyWindow(Wz);Wz=0;}
void wizardPage(){for(HWND c;(c=GetWindow(Wz,GW_CHILD));)DestroyWindow(c);P=Wz;
 static HFONT big=font(22,600);
 HWND ic=put(L"STATIC",L"",SS_ICON,0,396,16,96,96);SendMessage(ic,STM_SETICON,(WPARAM)LoadImageW(GetModuleHandle(0),MAKEINTRESOURCEW(1),IMAGE_ICON,96,96,LR_SHARED),0);
 const wchar_t*head=V(page==0?wHello:page==1?wTypeQ:page==2?wPlaceQ:wStart);
 SendMessage(put(L"STATIC",head,0,0,24,30,360,70),WM_SETFONT,(WPARAM)big,1);
 if(page==0){put(L"STATIC",V(wIntro),0,0,24,130,460,70);HWND c=put(L"COMBOBOX",L"",CBS_DROPDOWNLIST,202,24,220,160,200);
  for(auto n:{L"العربية",L"English",L"中文",L"Français",L"Deutsch"})SendMessageW(c,CB_ADDSTRING,0,(LPARAM)n);SendMessage(c,CB_SETCURSEL,lang,0);}
 if(page==1)for(int i=0;i<7;i++){HWND r=put(L"BUTTON",i<6?S(iALL+i):V(wMail),BS_AUTORADIOBUTTON,100+i,40,125+i*32,420,26);if(i==filter)SendMessage(r,BM_SETCHECK,1,0);}
 if(page==2){HWND c=put(L"COMBOBOX",L"",CBS_DROPDOWNLIST,200,40,130,200,300);for(auto&d:drives)SendMessageW(c,CB_ADDSTRING,0,(LPARAM)d.c_str());SendMessage(c,CB_SETCURSEL,drive,0);
  for(int i=0;i<3;i++){HWND r=put(L"BUTTON",V(wWhole+i),BS_AUTORADIOBUTTON,110+i,40,180+i*36,420,26);if(i==place)SendMessage(r,BM_SETCHECK,1,0);}}
 if(page==3){put(L"STATIC",V(wReady),0,0,24,140,460,60);SendMessage(put(L"BUTTON",S(iDEEP),BS_AUTOCHECKBOX,201,40,220,400,26),BM_SETCHECK,deepOn,0);put(L"BUTTON",Y(7),BS_AUTOCHECKBOX,203,40,260,430,26);}
 put(L"BUTTON",V(page==3?wStart:wNext),BS_DEFPUSHBUTTON,1,280,380,100,30);if(page)put(L"BUTTON",V(wBack),0,3,170,380,100,30);put(L"BUTTON",S(iCANCEL),0,2,390,380,100,30);
 P=0;InvalidateRect(Wz,0,1);}
LRESULT CALLBACK wizProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CLOSE){closeWizard();return 0;}
 if(m==WM_CTLCOLORSTATIC)return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
 if(m==WM_COMMAND){int id=LOWORD(w);
  if(id>=100&&id<107)filter=id-100;if(id>=110&&id<113)place=id-110;
  if(id==200&&HIWORD(w)==CBN_SELCHANGE)drive=(int)SendMessage((HWND)l,CB_GETCURSEL,0,0);
  if(id==201)deepOn=SendMessage((HWND)l,BM_GETCHECK,0,0)==BST_CHECKED;
  if(id==202&&HIWORD(w)==CBN_SELCHANGE){lang=(int)SendMessage((HWND)l,CB_GETCURSEL,0,0);build();SetWindowLongPtr(Wz,GWL_EXSTYLE,lang?0:WS_EX_LAYOUTRTL);wizardPage();}
  if(id==2)closeWizard();if(id==3){page--;wizardPage();}
  if(id==1){if(page<3){page++;wizardPage();}else{bool img=IsDlgButtonChecked(h,203);closeWizard();build();if(!img||askImage())startScan();}}
  return 0;}
 return DefWindowProcW(h,m,w,l);}
LRESULT CALLBACK scanProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(w)==2)){stop=true;return 0;}
 if(m==WM_CTLCOLORSTATIC)return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
 return DefWindowProcW(h,m,w,l);}
HWND popup(const wchar_t*cls,WNDPROC f,int cx,int cy){WNDCLASSW c{};c.lpfnWndProc=f;c.hInstance=GetModuleHandle(0);c.lpszClassName=cls;c.hCursor=LoadCursor(0,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassW(&c);
 RECT r{0,0,cx,cy},o;AdjustWindowRect(&r,WS_CAPTION|WS_SYSMENU,0);GetWindowRect(W,&o);
 HWND h=CreateWindowExW(lang?0:WS_EX_LAYOUTRTL,cls,L"Tavrynexo Recovery",WS_CAPTION|WS_SYSMENU|WS_VISIBLE,(o.left+o.right-cx)/2,(o.top+o.bottom-cy)/2,r.right-r.left,r.bottom-r.top,W,0,c.hInstance,0);EnableWindow(W,0);return h;}
void openWizard(){page=0;Wz=popup(L"TavWizard",wizProc,510,430);wizardPage();}
void showScan(){Sc=popup(L"TavScan",scanProc,440,170);P=Sc;lastStage=-1;
 scText=put(L"STATIC",L"",SS_CENTER,0,16,14,408,44);scBar=put(PROGRESS_CLASSW,L"",0,0,16,66,408,22);scLeft=put(L"STATIC",L"",SS_CENTER,0,16,98,408,20);put(L"BUTTON",S(iCANCEL),0,2,170,128,100,28);P=0;}
void updateScan(WPARAM w,LPARAM found){int pc=w&255,stage=(w>>8)&15,total=(int)(w>>12);if(stage!=lastStage){lastStage=stage;t0=GetTickCount64();}
 std::wstring s=std::to_wstring(stage)+L" / "+std::to_wstring(total)+L" — "+(stage==0?Y(8):stage==1&&vol.cluster?V(wStage1):V(wStage2))+L"\n"+std::to_wstring(pc)+L"%  ("+std::to_wstring(found)+L")";
 SetWindowTextW(scText,s.c_str());SendMessage(scBar,PBM_SETPOS,pc,0);
 if(pc)SetWindowTextW(scLeft,(V(wLeft)+std::to_wstring((GetTickCount64()-t0)*(100-pc)/pc/1000)).c_str());}
void closeScan(){if(Sc){EnableWindow(W,1);DestroyWindow(Sc);Sc=0;}}
