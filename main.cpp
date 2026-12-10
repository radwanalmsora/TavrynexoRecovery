#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <thread>
#include <fstream>
#include <filesystem>
#include <cwctype>
#include <cmath>
#include "core.hpp"
#include "fat.hpp"
#pragma comment(lib,"comctl32.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
namespace fs=std::filesystem;
enum{iSCAN,iRECOVER,iDEEP,iNAME,iPATH,iSIZE,iSTATE,iGOOD,iPOOR,iLOST,iALL,iPICS,iMUSIC,iDOCS,iVIDEO,iZIPS,iCANCEL,iDONE,iSAMEDRIVE,iFAIL,iTREE,iALLSEL};
const wchar_t*T[5][22]={
{L"فحص",L"استرداد",L"فحص عميق",L"اسم الملف",L"المسار",L"الحجم (بايت)",L"الحالة",L"ممتازة",L"ضعيفة",L"غير قابلة للاسترداد",L"كل الملفات",L"صور",L"صوتيات",L"مستندات",L"فيديو",L"مضغوطة",L"إلغاء",L"اكتمل. العدد: ",L"اختر قرصًا آخر غير القرص المفحوص",L"تعذر فتح القرص",L"استعادة تركيب المجلدات",L"تحديد الكل"},
{L"Scan",L"Recover",L"Deep scan",L"File name",L"Path",L"Size (bytes)",L"State",L"Excellent",L"Poor",L"Unrecoverable",L"All files",L"Pictures",L"Music",L"Documents",L"Video",L"Compressed",L"Cancel",L"Done. Count: ",L"Choose a drive other than the scanned one",L"Cannot open drive",L"Restore folder structure",L"Select all"},
{L"扫描",L"恢复",L"深度扫描",L"文件名",L"路径",L"大小（字节）",L"状态",L"极好",L"较差",L"无法恢复",L"所有文件",L"图片",L"音乐",L"文档",L"视频",L"压缩文件",L"取消",L"完成，数量：",L"请选择扫描盘以外的驱动器",L"无法打开驱动器",L"还原文件夹结构",L"全选"},
{L"Analyser",L"Récupérer",L"Analyse approfondie",L"Nom",L"Chemin",L"Taille (octets)",L"État",L"Excellent",L"Faible",L"Irrécupérable",L"Tous les fichiers",L"Images",L"Musique",L"Documents",L"Vidéos",L"Archives",L"Annuler",L"Terminé. Nombre : ",L"Choisissez un autre lecteur que celui analysé",L"Impossible d'ouvrir le lecteur",L"Restaurer les dossiers",L"Tout cocher"},
{L"Scannen",L"Wiederherstellen",L"Tiefenscan",L"Dateiname",L"Pfad",L"Größe (Bytes)",L"Zustand",L"Sehr gut",L"Schlecht",L"Nicht rettbar",L"Alle Dateien",L"Bilder",L"Musik",L"Dokumente",L"Videos",L"Archive",L"Abbrechen",L"Fertig. Anzahl: ",L"Anderes Laufwerk als das gescannte wählen",L"Laufwerk nicht lesbar",L"Ordnerstruktur wiederherstellen",L"Alles markieren"}};
int lang=0,drive=0,filter=0;bool deepOn=false,tree=false,all=false,busy=false;
HWND W,cDrive,cType,cLang,cSearch,bScan,bRec,cDeep,cTree,cAll,list,bar,status;
std::vector<Item>items;std::vector<std::wstring>drives;Volume vol;HANDLE disk=INVALID_HANDLE_VALUE;wchar_t scanned=0;
std::thread worker;std::atomic<bool>stop{false};
const wchar_t*S(int i){return T[lang][i];}
HWND P=0,bWiz,bAdv,bOpt;int place=0;std::atomic<int>stage{1},stages{1};
enum{aAdv,aOpt,aPreview};
int autoWiz=1,optDeep=0,optTree=0,optZero=0,adv=0;std::wstring image;int optSys=0,optLive=0,optRem=1,optCtx=0;bool imaged=false;
const wchar_t*Z(int);void loadDrives();void shellMenu(bool);void contextMenu();
extern HWND Op,tab,pic,info;const wchar_t*Y(int);void preview();void settings(bool);void openOptions();void showScan();void closeScan();void openWizard();
const wchar_t*V(int);
enum{wHello,wIntro,wNext,wBack,wStart,wMail,wTypeQ,wPlaceQ,wWhole,wDocs,wBin,wReady,wWizard,wStage1,wStage2,wLeft,wDate,wNote,wFree,wPart,wOver,wSig};
bool openDisk(wchar_t d,const std::wstring&file=L""){imaged=!file.empty();if(disk!=INVALID_HANDLE_VALUE)CloseHandle(disk);
 std::wstring p=file.empty()?std::wstring(L"\\\\.\\")+d+L":":file;disk=CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);
 if(disk==INVALID_HANDLE_VALUE)return false;GET_LENGTH_INFORMATION li;DWORD n;
 if(file.empty()){if(!DeviceIoControl(disk,IOCTL_DISK_GET_LENGTH_INFO,0,0,&li,sizeof li,&n,0))return false;}
 else{if(!GetFileSizeEx(disk,&li.Length))return false;li.Length.QuadPart-=512;}
 vol=Volume();vol.size=li.Length.QuadPart;
 vol.read=[](u64 off,void*dst,size_t len){u64 a=off&~4095ull;size_t need=(size_t)((off+len+4095&~4095ull)-a);
  static Buf t;t.resize(need+4096);u8*p=(u8*)(((uintptr_t)t.data()+4095)&~(uintptr_t)4095);
  LARGE_INTEGER q;q.QuadPart=a;DWORD got=0;if(!SetFilePointerEx(disk,q,0,FILE_BEGIN)||!ReadFile(disk,p,(DWORD)need,&got,0)||got<off-a+len)return false;
  memcpy(dst,p+(off-a),len);return true;};
 return true;}
bool matches(const Item&it){
 static const wchar_t*k[]={L"",L" jpg jpeg png gif bmp webp tif raw heic ",L" mp3 wav flac aac ogg m4a ",L" pdf doc docx xls xlsx ppt pptx txt odt ",L" mp4 avi mkv mov wmv ",L" zip rar 7z gz tar ",L" eml msg pst ost dbx mbox "};
 auto d=it.name.rfind(L'.');std::wstring e=d==std::wstring::npos?L"":it.name.substr(d+1),q(256,0),n=it.path+it.name;
 for(auto&c:e)c=towlower(c);for(auto&c:n)c=towlower(c);
 q.resize(GetWindowTextW(cSearch,&q[0],256));for(auto&c:q)c=towlower(c);
 if(place&&n.find(place==1?L"documents\\":L"$recycle.bin\\")==std::wstring::npos)return false;
 if(!optSys&&place!=2&&(it.name[0]==L'$'||it.path.rfind(L"$Extend",0)==0||it.path.rfind(L"System Volume",0)==0))return false;
 return (!filter||wcsstr(k[filter],(L" "+e+L" ").c_str()))&&n.find(q)!=std::wstring::npos;}
void fill(){SendMessage(list,WM_SETREDRAW,0,0);ListView_DeleteAllItems(list);int row=0;
 for(size_t i=0;i<items.size();i++){Item&it=items[i];if(!matches(it))continue;
  LVITEMW v{LVIF_TEXT|LVIF_IMAGE|LVIF_PARAM};v.iItem=row;v.pszText=&it.name[0];v.iImage=it.state;v.lParam=i;ListView_InsertItem(list,&v);
  std::wstring sz=std::to_wstring((it.size+1023)/1024)+L" KB",date;FILETIME ft{(DWORD)it.time,(DWORD)(it.time>>32)},lt;SYSTEMTIME t;
  if(it.time&&(it.local?(lt=ft,true):FileTimeToLocalFileTime(&ft,&lt)!=0)&&FileTimeToSystemTime(&lt,&t)){wchar_t d[40];swprintf_s(d,L"%04d-%02d-%02d %02d:%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);date=d;}
  std::wstring note=V(it.name.rfind(L"found_",0)==0&&it.path.empty()?wSig:it.state==2?wFree:it.state?wPart:wOver);
  if(!it.by.empty())note+=L": \""+std::wstring(1,scanned)+L":\\"+it.by+L"\"";
  const wchar_t*col[]={it.path.c_str(),date.c_str(),sz.c_str(),S(it.state==2?iGOOD:it.state?iPOOR:iLOST),note.c_str()};
  for(int c=0;c<5;c++)ListView_SetItemText(list,row,c+1,(LPWSTR)col[c]);row++;}
 SendMessage(list,WM_SETREDRAW,1,0);}
void setBusy(bool b){busy=b;SetWindowTextW(bScan,S(b?iCANCEL:iSCAN));for(HWND h:{bOpt,bWiz,cDrive,cType,cLang,cSearch,bRec,cDeep,cTree,cAll})EnableWindow(h,!b);}
bool makeImage(const std::wstring&,const Progress&);
void startScan(){if(drives.empty())return;if(worker.joinable())worker.join();
 items.clear();fill();scanned=drives[drive][0];deepOn=SendMessage(cDeep,BM_GETCHECK,0,0)==BST_CHECKED;
 if(!openDisk(scanned)){SetWindowTextW(status,S(iFAIL));return;}stop=false;setBusy(true);showScan();
 vol.zero=optZero;vol.live=optLive;std::wstring img=image;image.clear();
 worker=std::thread([img]{auto p=[](int v){PostMessage(W,WM_APP,v|stage<<8|stages<<12,items.size());};
  if(!img.empty()){stage=0;stages=1;if(!makeImage(img,p)||!openDisk(scanned,img)){PostMessage(W,WM_APP+1,0,0);return;}vol.zero=optZero;vol.live=optLive;}bool n=vol.ntfs();
  stage=1;stages=n&&deepOn?2:1;if(n)vol.quick(items,stop,p);else{n=fatScan(vol,items,stop);if(!n)vol.cluster=0;}if(deepOn||!n){stage=stages.load();vol.deep(items,stop,p);}PostMessage(W,WM_APP+1,items.size(),0);});}
std::wstring safe(std::wstring s){for(auto&c:s)if(c<32||wcschr(L"<>:\"/\\|?*",c))c=L'_';return s==L"."||s==L".."?L"_":s;}
void recover(){std::vector<size_t>sel;for(int r=-1;(r=ListView_GetNextItem(list,r,LVNI_ALL))>=0;)if(ListView_GetCheckState(list,r)){LVITEMW v{LVIF_PARAM};v.iItem=r;ListView_GetItem(list,&v);sel.push_back(v.lParam);}
 if(sel.empty())return;BROWSEINFOW bi{W};bi.ulFlags=BIF_NEWDIALOGSTYLE|BIF_RETURNONLYFSDIRS;auto id=SHBrowseForFolderW(&bi);if(!id)return;
 wchar_t dir[MAX_PATH],root[MAX_PATH],a[64],b[64];bool ok=SHGetPathFromIDListW(id,dir);CoTaskMemFree(id);
 std::wstring src=std::wstring(1,scanned)+L":\\";
 if(!ok||!GetVolumePathNameW(dir,root,MAX_PATH)||!GetVolumeNameForVolumeMountPointW(root,a,64)||!GetVolumeNameForVolumeMountPointW(src.c_str(),b,64)||!wcscmp(a,b)){MessageBoxW(W,S(iSAMEDRIVE),L"Tavrynexo",MB_ICONWARNING);return;}
 tree=SendMessage(cTree,BM_GETCHECK,0,0)==BST_CHECKED;if(worker.joinable())worker.join();stop=false;setBusy(true);
 worker=std::thread([sel,out=fs::path(dir)]{size_t good=0,i=0;for(size_t k:sel){if(stop)break;Item&it=items[k];std::error_code ec;fs::path d=out;
   if(tree){size_t s=0,e;while((e=it.path.find(L'\\',s))!=std::wstring::npos){d/=safe(it.path.substr(s,e-s));s=e+1;}}
   fs::create_directories(d,ec);fs::path f=d/safe(it.name);for(int n=1;fs::exists(f,ec);n++)f=d/(std::to_wstring(n)+L"_"+safe(it.name));
   std::ofstream o(f,std::ios::binary);if(o&&vol.copy(it,[&](const u8*p,size_t n){o.write((const char*)p,n);return o.good()&&!stop;}))good++;
   PostMessage(W,WM_APP,++i*100/sel.size(),0);}
  PostMessage(W,WM_APP+1,good,0);});}
HWND mk(const wchar_t*c,const wchar_t*t,DWORD s,int id){HWND h=CreateWindowExW(0,c,t,WS_CHILD|WS_VISIBLE|WS_TABSTOP|s,0,0,0,0,P?P:W,(HMENU)(INT_PTR)id,0,0);static HFONT ui=CreateFontW(-13,0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");SendMessage(h,WM_SETFONT,(WPARAM)ui,1);return h;}
void layout(){RECT r;GetClientRect(W,&r);int w=r.right,h=r.bottom;auto m=[](HWND c,int x,int y,int cx,int cy){MoveWindow(c,x,y,cx,cy,1);};
 m(cDrive,8,8,90,300);m(cType,106,8,140,300);m(cDeep,256,8,140,24);m(bScan,400,6,110,28);m(cLang,w-128,8,120,200);m(bWiz,518,6,100,28);
 m(cSearch,8,42,238,24);m(cAll,256,42,140,24);m(cTree,400,42,220,24);m(bRec,w-128,40,120,28);
 m(list,8,76,w-16-(adv?308:0),h-120);m(bAdv,628,6,130,28);m(bOpt,628,40,130,28);
 for(HWND c:{tab,pic,info})ShowWindow(c,adv?SW_SHOW:SW_HIDE);m(tab,w-308,76,300,26);m(pic,w-308,106,300,h-150);m(info,w-308,106,300,h-150);if(adv)preview();m(bar,8,h-36,w/2,22);m(status,w/2+16,h-34,w/2-24,22);}
HBITMAP badge(int);
void build(){for(HWND c;(c=GetWindow(W,GW_CHILD));)DestroyWindow(c);
 SetWindowLongPtr(W,GWL_EXSTYLE,lang?0:WS_EX_LAYOUTRTL);
 cDrive=mk(L"COMBOBOX",L"",CBS_DROPDOWNLIST,1);for(auto&d:drives)SendMessageW(cDrive,CB_ADDSTRING,0,(LPARAM)d.c_str());SendMessage(cDrive,CB_SETCURSEL,drive,0);
 cType=mk(L"COMBOBOX",L"",CBS_DROPDOWNLIST,2);for(int i=iALL;i<=iZIPS;i++)SendMessageW(cType,CB_ADDSTRING,0,(LPARAM)S(i));SendMessageW(cType,CB_ADDSTRING,0,(LPARAM)V(wMail));SendMessage(cType,CB_SETCURSEL,filter,0);
 cLang=mk(L"COMBOBOX",L"",CBS_DROPDOWNLIST,3);for(auto n:{L"العربية",L"English",L"中文",L"Français",L"Deutsch"})SendMessageW(cLang,CB_ADDSTRING,0,(LPARAM)n);SendMessage(cLang,CB_SETCURSEL,lang,0);
 cDeep=mk(L"BUTTON",S(iDEEP),BS_AUTOCHECKBOX,4);SendMessage(cDeep,BM_SETCHECK,deepOn,0);
 bWiz=mk(L"BUTTON",V(wWizard),0,13);bScan=mk(L"BUTTON",S(iSCAN),0,5);bRec=mk(L"BUTTON",S(iRECOVER),0,6);cSearch=mk(L"EDIT",L"",WS_BORDER|ES_AUTOHSCROLL,7);
 cAll=mk(L"BUTTON",S(iALLSEL),BS_AUTOCHECKBOX,8);cTree=mk(L"BUTTON",S(iTREE),BS_AUTOCHECKBOX,9);SendMessage(cTree,BM_SETCHECK,tree,0);
 list=mk(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SHAREIMAGELISTS|WS_BORDER,10);ListView_SetExtendedListViewStyle(list,LVS_EX_CHECKBOXES|LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
 static HIMAGELIST il=0;if(!il){il=ImageList_Create(16,16,ILC_COLOR32,3,0);
  for(int k=0;k<3;k++){HBITMAP bm=badge(k);ImageList_Add(il,bm,0);DeleteObject(bm);}}
 ListView_SetImageList(list,il,LVSIL_SMALL);
 const wchar_t*head[]={S(iNAME),S(iPATH),V(wDate),S(iSIZE),S(iSTATE),V(wNote)};int widths[]={230,250,130,90,110,200};for(int i=0;i<6;i++){LVCOLUMNW c{LVCF_TEXT|LVCF_WIDTH};c.cx=widths[i];c.pszText=(LPWSTR)head[i];ListView_InsertColumn(list,i,&c);}
 bAdv=mk(L"BUTTON",Y(aAdv),0,20);bOpt=mk(L"BUTTON",Y(aOpt),0,24);tab=mk(WC_TABCONTROLW,L"",0,21);
 for(int i=0;i<3;i++){TCITEMW t{TCIF_TEXT};t.pszText=(LPWSTR)Y(aPreview+i);TabCtrl_InsertItem(tab,i,&t);}
 pic=mk(L"STATIC",L"",SS_BITMAP|SS_CENTERIMAGE,22);info=mk(L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|WS_BORDER,23);for(HWND c:{pic,info})SetWindowLongPtr(c,GWL_EXSTYLE,0);
 bar=mk(PROGRESS_CLASSW,L"",0,11);status=mk(L"STATIC",L"",0,12);layout();fill();InvalidateRect(W,0,1);}
#include "ui.hpp"
#include "ext.hpp"
#include "more.hpp"
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){W=h;
 switch(m){
 case WM_CREATE:{loadDrives();build();return 0;}
 case WM_SIZE:if(list)layout();return 0;
 case WM_COMMAND:{int id=LOWORD(w),n=HIWORD(w);
  if(id==5){if(busy)stop=true;else startScan();}
  if(id==6)recover();
  if(id==13)openWizard();
  if(id==20){adv=!adv;settings(true);layout();InvalidateRect(W,0,1);}
  if(id==24&&!busy)openOptions();
  if(n==CBN_SELCHANGE){int s=(int)SendMessage((HWND)l,CB_GETCURSEL,0,0);if(id==1)drive=s;if(id==2){filter=s;fill();}if(id==3){lang=s;build();}}
  if(id==7&&n==EN_CHANGE&&list)fill();
  if(id==8){BOOL on=SendMessage(cAll,BM_GETCHECK,0,0)==BST_CHECKED;for(int r=0;r<ListView_GetItemCount(list);r++)ListView_SetCheckState(list,r,on);}
  return 0;}
 case WM_CONTEXTMENU:if((HWND)w==list)contextMenu();return 0;
 case WM_NOTIFY:{auto n=(NMHDR*)l;if((n->idFrom==21&&n->code==TCN_SELCHANGE)||(n->idFrom==10&&n->code==LVN_ITEMCHANGED&&(((NMLISTVIEW*)l)->uNewState&LVIS_SELECTED)))preview();return 0;}
 case WM_APP:if(Sc){updateScan(w,l);return 0;}SendMessage(bar,PBM_SETPOS,w,0);SetWindowTextW(status,(std::to_wstring(w)+L"%").c_str());return 0;
 case WM_APP+1:{bool wasScan=ListView_GetItemCount(list)==0;closeScan();setBusy(false);if(wasScan)fill();SendMessage(bar,PBM_SETPOS,100,0);SetWindowTextW(status,(S(iDONE)+std::to_wstring(w)).c_str());return 0;}
 case WM_DESTROY:stop=true;if(worker.joinable())worker.join();PostQuitMessage(0);return 0;}
 return DefWindowProcW(h,m,w,l);}
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,PWSTR,int show){settings(false);
 ULONG_PTR gp;Gdiplus::GdiplusStartupInput gi;Gdiplus::GdiplusStartup(&gp,&gi,0);CoInitialize(0);InitCommonControls();
 WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=hi;c.lpszClassName=L"Tavrynexo";c.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(1));c.hCursor=LoadCursor(0,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);RegisterClassW(&c);
 CreateWindowExW(0,c.lpszClassName,L"Tavrynexo Recovery",WS_OVERLAPPEDWINDOW|WS_VISIBLE|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1000,650,0,0,hi,0);
 std::wstring arg=GetCommandLineW();int argc=0;auto argv=CommandLineToArgvW(arg.c_str(),&argc);
 if(argc>1){std::wstring a=argv[1];if(a==L"recyclebin")place=2;else if(a.size()>1&&a[1]==L':'){for(size_t i=0;i<drives.size();i++)if(towupper(drives[i][0])==towupper(a[0]))drive=(int)i;build();if(a.size()>3)SetWindowTextW(cSearch,a.substr(3).c_str());}}
 else if(autoWiz)openWizard();LocalFree(argv);
 MSG m;while(GetMessageW(&m,0,0,0)>0){if(!IsDialogMessageW(Op?Op:Wz?Wz:Sc?Sc:W,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}return 0;}
