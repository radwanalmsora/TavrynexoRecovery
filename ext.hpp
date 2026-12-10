#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <commdlg.h>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"shlwapi.lib")
#pragma comment(lib,"comdlg32.lib")
#pragma comment(lib,"advapi32.lib")
enum{xAdv,xOpt,xPreview,xInfo,xHeader,xZero,xAuto,xImage,xImaging,xOk};
const wchar_t*X[5][10]={
{L"النمط المتقدم",L"خيارات",L"معاينة",L"معلومات",L"رأس الملف",L"إظهار الملفات ذات الحجم صفر",L"إظهار المعالج عند التشغيل",L"إنشاء صورة VHD أولا (على قرص آخر)",L"إنشاء صورة القرص",L"موافق"},
{L"Advanced mode",L"Options",L"Preview",L"Info",L"Header",L"Show zero-byte files",L"Show wizard at startup",L"Create a VHD image first (on another drive)",L"Creating drive image",L"OK"},
{L"高级模式",L"选项",L"预览",L"信息",L"文件头",L"显示零字节文件",L"启动时显示向导",L"先创建 VHD 映像（保存到其他驱动器）",L"正在创建驱动器映像",L"确定"},
{L"Mode avancé",L"Options",L"Aperçu",L"Infos",L"En-tête",L"Afficher les fichiers vides",L"Assistant au démarrage",L"Créer d’abord une image VHD (autre lecteur)",L"Création de l’image",L"OK"},
{L"Erweiterter Modus",L"Optionen",L"Vorschau",L"Info",L"Dateikopf",L"Leere Dateien anzeigen",L"Assistent beim Start",L"Zuerst VHD-Abbild erstellen (anderes Laufwerk)",L"Abbild wird erstellt",L"OK"}};
const wchar_t*Y(int i){return X[lang][i];}
std::wstring ini(){wchar_t p[MAX_PATH];GetModuleFileNameW(0,p,MAX_PATH);return fs::path(p).replace_extension(L".ini").wstring();}
void settings(bool save){std::pair<const wchar_t*,int*>v[]={{L"lang",&lang},{L"wizard",&autoWiz},{L"deep",&optDeep},{L"tree",&optTree},{L"zero",&optZero},{L"advanced",&adv},{L"system",&optSys},{L"live",&optLive},{L"removable",&optRem},{L"menu",&optCtx}};
 auto f=ini();for(auto&p:v){if(save)WritePrivateProfileStringW(L"s",p.first,std::to_wstring(*p.second).c_str(),f.c_str());else*p.second=GetPrivateProfileIntW(L"s",p.first,*p.second,f.c_str());}
 if(lang<0||lang>4)lang=0;deepOn=optDeep;tree=optTree;}
bool otherVolume(const std::wstring&file,wchar_t d){wchar_t root[MAX_PATH],a[64],b[64];std::wstring src=std::wstring(1,d)+L":\\";
 return GetVolumePathNameW(file.c_str(),root,MAX_PATH)&&GetVolumeNameForVolumeMountPointW(root,a,64)&&GetVolumeNameForVolumeMountPointW(src.c_str(),b,64)&&wcscmp(a,b);}
bool askImage(){wchar_t f[MAX_PATH]=L"disk_image.vhd";OPENFILENAMEW o{sizeof o};o.hwndOwner=W;o.lpstrFilter=L"VHD\0*.vhd\0";o.lpstrFile=f;o.nMaxFile=MAX_PATH;o.lpstrDefExt=L"vhd";o.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&o))return false;if(!otherVolume(f,drives[drive][0])){MessageBoxW(W,S(iSAMEDRIVE),L"Tavrynexo",MB_ICONWARNING);return false;}image=f;return true;}
// Fixed-size VHD: raw volume bytes followed by the 512-byte footer.
bool makeImage(const std::wstring&file,const Progress&prog){std::ofstream o(fs::path(file),std::ios::binary);Buf b(1<<20);
 for(u64 at=0;at<vol.size&&!stop;at+=b.size()){size_t n=(size_t)std::min<u64>(b.size(),vol.size-at);if(!vol.read(at,b.data(),n))memset(b.data(),0,n);if(!o.write((char*)b.data(),n))return false;prog(int(at*100/vol.size));}
 u8 f[512]={};auto be_=[&](int off,u64 v,int n){while(n--){f[off+n]=(u8)v;v>>=8;}};
 memcpy(f,"conectix",8);be_(8,2,4);be_(12,0x10000,4);be_(16,~0ull,8);memcpy(f+28,"tvrx",4);be_(32,0x10000,4);memcpy(f+36,"Wi2k",4);be_(40,vol.size,8);be_(48,vol.size,8);
 be_(56,std::min<u64>(vol.size/512/(16*255),65535),2);f[58]=16;f[59]=255;be_(60,2,4);u64 sum=0;for(u8 c:f)sum+=c;be_(64,~sum,4);o.write((char*)f,512);o.close();return !stop&&o.good();}
HWND tab,pic,info;
void preview(){if(!adv||busy||!tab)return;int r=ListView_GetNextItem(list,-1,LVNI_SELECTED),t=TabCtrl_GetCurSel(tab);
 ShowWindow(pic,t==0?SW_SHOW:SW_HIDE);ShowWindow(info,t==0?SW_HIDE:SW_SHOW);
 HBITMAP old=(HBITMAP)SendMessage(pic,STM_SETIMAGE,IMAGE_BITMAP,0);if(old)DeleteObject(old);SetWindowTextW(info,L"");if(r<0)return;
 LVITEMW v{LVIF_PARAM};v.iItem=r;ListView_GetItem(list,&v);Item&it=items[v.lParam];
 if(t==1){SetWindowTextW(info,(it.name+L"\r\n"+it.path+L"\r\n"+std::to_wstring(it.size)+L" B\r\n"+it.by).c_str());return;}
 size_t limit=t==0?20<<20:512;Buf d;vol.copy(it,[&](const u8*p,size_t n){d.insert(d.end(),p,p+(std::min)(n,limit-d.size()));return d.size()<limit;});if(d.empty())return;
 if(t==2){std::wstring s;wchar_t h[8];for(size_t i=0;i<d.size();i++){swprintf_s(h,L"%02X ",d[i]);s+=h;if(i%8==7)s+=L"\r\n";}SetWindowTextW(info,s.c_str());return;}
 IStream*st=SHCreateMemStream(d.data(),(UINT)d.size());if(!st)return;
 {Gdiplus::Image img(st);if(img.GetLastStatus()==Gdiplus::Ok&&img.GetWidth()){RECT rc;GetClientRect(pic,&rc);
   double k=(std::min)((double)rc.right/img.GetWidth(),(double)rc.bottom/img.GetHeight());if(k>1)k=1;
   Gdiplus::Bitmap out((std::max)(1,int(img.GetWidth()*k)),(std::max)(1,int(img.GetHeight()*k)));Gdiplus::Graphics g(&out);g.Clear(Gdiplus::Color::White);g.DrawImage(&img,0,0,out.GetWidth(),out.GetHeight());
   HBITMAP bm=0;out.GetHBITMAP(Gdiplus::Color::White,&bm);SendMessage(pic,STM_SETIMAGE,IMAGE_BITMAP,(LPARAM)bm);if((HBITMAP)SendMessage(pic,STM_GETIMAGE,IMAGE_BITMAP,0)!=bm)DeleteObject(bm);}}
 st->Release();}
HWND Op;
LRESULT CALLBACK optProc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_CTLCOLORSTATIC)return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
 int id=LOWORD(w);if(m==WM_CLOSE||(m==WM_COMMAND&&(id==1||id==2))){
  if(m==WM_COMMAND&&id==1){auto on=[&](int c){return (int)IsDlgButtonChecked(h,c);};autoWiz=on(50);optDeep=on(51);optTree=on(52);optZero=on(53);lang=(int)SendDlgItemMessageW(h,54,CB_GETCURSEL,0,0);optSys=on(55);optLive=on(56);optRem=on(57);optCtx=on(58);shellMenu(optCtx);loadDrives();deepOn=optDeep;tree=optTree;settings(true);}
  EnableWindow(W,1);DestroyWindow(h);Op=0;build();return 0;}
 return DefWindowProcW(h,m,w,l);}
void openOptions(){Op=popup(L"TavOptions",optProc,420,430);P=Op;
 HWND c=put(L"COMBOBOX",L"",CBS_DROPDOWNLIST,54,20,16,180,200);for(auto n:{L"العربية",L"English",L"中文",L"Français",L"Deutsch"})SendMessageW(c,CB_ADDSTRING,0,(LPARAM)n);SendMessage(c,CB_SETCURSEL,lang,0);
 const wchar_t*t[]={Y(xAuto),S(iDEEP),S(iTREE),Y(xZero)};int val[]={autoWiz,optDeep,optTree,optZero};
 for(int i=0;i<4;i++){put(L"BUTTON",t[i],BS_AUTOCHECKBOX,50+i,20,60+i*34,380,26);CheckDlgButton(Op,50+i,val[i]);}
 int more[]={optSys,optLive,optRem,optCtx};for(int i=0;i<4;i++){put(L"BUTTON",Z(5+i),BS_AUTOCHECKBOX,55+i,20,196+i*34,390,26);CheckDlgButton(Op,55+i,more[i]);}
 put(L"BUTTON",Y(xOk),BS_DEFPUSHBUTTON,1,180,380,100,30);put(L"BUTTON",S(iCANCEL),0,2,300,380,100,30);P=0;}
