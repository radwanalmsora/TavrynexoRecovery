#pragma once
const wchar_t*Zs[5][9]={
{L"حذف آمن للملفات المحددة (مرة)",L"حذف آمن (3 مرات)",L"حذف آمن (7 مرات)",L"سيتم مسح بيانات الملفات المحددة ذات الحالة الممتازة نهائيا ولا يمكن التراجع. متابعة؟",L"تعذر قفل القرص. أغلق البرامج التي تستخدمه. لا يمكن ذلك لقرص النظام.",L"إظهار ملفات النظام",L"بحث عن ملفات غير محذوفة",L"إظهار الأقراص القابلة للإزالة والضوئية",L"إضافة البحث إلى قائمة المستكشف"},
{L"Secure overwrite checked (1 pass)",L"Secure overwrite (3 passes)",L"Secure overwrite (7 passes)",L"Data of the checked Excellent files will be destroyed permanently. Continue?",L"Cannot lock the drive. Close programs using it. Not possible for the system drive.",L"Show system files",L"Include non-deleted files",L"Show removable and optical drives",L"Add search to Explorer menu"},
{L"安全擦除所选文件（1 次）",L"安全擦除（3 次）",L"安全擦除（7 次）",L"所选“极好”文件的数据将被永久销毁，是否继续？",L"无法锁定驱动器。请关闭占用它的程序。系统盘无法锁定。",L"显示系统文件",L"包括未删除的文件",L"显示可移动和光盘驱动器",L"添加到资源管理器菜单"},
{L"Effacer les fichiers cochés (1 passe)",L"Effacement sécurisé (3 passes)",L"Effacement sécurisé (7 passes)",L"Les données des fichiers cochés en état Excellent seront détruites. Continuer ?",L"Impossible de verrouiller le lecteur (impossible pour le lecteur système).",L"Afficher les fichiers système",L"Inclure les fichiers non supprimés",L"Afficher lecteurs amovibles et optiques",L"Ajouter au menu de l’Explorateur"},
{L"Markierte sicher überschreiben (1×)",L"Sicher überschreiben (3×)",L"Sicher überschreiben (7×)",L"Daten der markierten sehr guten Dateien werden endgültig vernichtet. Fortfahren?",L"Laufwerk kann nicht gesperrt werden (beim Systemlaufwerk unmöglich).",L"Systemdateien anzeigen",L"Nicht gelöschte Dateien einbeziehen",L"Wechsel- und optische Laufwerke anzeigen",L"Zum Explorer-Menü hinzufügen"}};
const wchar_t*Z(int i){return Zs[lang][i];}
void loadDrives(){drives.clear();wchar_t b[256];GetLogicalDriveStringsW(255,b);for(wchar_t*p=b;*p;p+=wcslen(p)+1){UINT t=GetDriveTypeW(p);
  if(t==DRIVE_FIXED||(optRem&&(t==DRIVE_REMOVABLE||t==DRIVE_CDROM)))drives.push_back(std::wstring(p,2));}if(drive>=(int)drives.size())drive=0;}
void shellMenu(bool on){wchar_t exe[MAX_PATH];GetModuleFileNameW(0,exe,MAX_PATH);std::wstring cmd=L"\""+std::wstring(exe)+L"\" %1";
 for(auto k:{L"Software\\Classes\\Directory\\shell\\Tavrynexo",L"Software\\Classes\\Drive\\shell\\Tavrynexo",L"Software\\Classes\\CLSID\\{645FF040-5081-101B-9F08-00AA002F954E}\\shell\\Tavrynexo"}){
  RegDeleteTreeW(HKEY_CURRENT_USER,k);if(!on)continue;std::wstring c=std::wstring(k)+L"\\command",run=wcsstr(k,L"CLSID")?L"\""+std::wstring(exe)+L"\" recyclebin":cmd;
  RegSetKeyValueW(HKEY_CURRENT_USER,k,0,REG_SZ,L"Tavrynexo Recovery",38);RegSetKeyValueW(HKEY_CURRENT_USER,c.c_str(),0,REG_SZ,run.c_str(),(DWORD)(run.size()+1)*2);}}
// Re-scans the locked volume first, so only clusters that are still free get written.
void wipe(int passes){std::vector<size_t>sel;for(int r=-1;(r=ListView_GetNextItem(list,r,LVNI_ALL))>=0;)if(ListView_GetCheckState(list,r)){LVITEMW v{LVIF_PARAM};v.iItem=r;ListView_GetItem(list,&v);sel.push_back(v.lParam);}
 if(busy||imaged||sel.empty()||MessageBoxW(W,Z(3),L"Tavrynexo",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)!=IDYES)return;
 if(worker.joinable())worker.join();stop=false;setBusy(true);
 worker=std::thread([sel,passes]{std::wstring p=std::wstring(L"\\\\.\\")+scanned+L":";DWORD n;size_t done=0;
  HANDLE h=CreateFileW(p.c_str(),GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0);
  if(h==INVALID_HANDLE_VALUE||!DeviceIoControl(h,FSCTL_LOCK_VOLUME,0,0,0,0,&n,0)){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);MessageBoxW(W,Z(4),L"Tavrynexo",MB_ICONERROR);}
  else{DeviceIoControl(h,FSCTL_DISMOUNT_VOLUME,0,0,0,0,&n,0);CloseHandle(disk);disk=h;
   Volume now;now.read=vol.read;now.size=vol.size;std::vector<Item>fresh;if(now.ntfs())now.quick(fresh,stop,[](int){});else fatScan(now,fresh,stop);
   u8*buf=(u8*)VirtualAlloc(0,1<<20,MEM_COMMIT,PAGE_READWRITE);
   for(size_t k:sel){Item&it=items[k];if(stop||it.resident||it.ext.empty())continue;
    Item*m=nullptr;for(auto&f:fresh)if(f.state==2&&f.name==it.name&&f.ext.size()==it.ext.size()&&f.ext[0].off==it.ext[0].off&&f.size==it.size){m=&f;break;}
    if(!m)continue;bool ok=true;
    for(int pass=passes;pass--;)for(auto&e:m->ext){if(e.sparse)continue;for(u64 d=0;d<e.len&&ok;d+=1<<20){DWORD len=(DWORD)(std::min<u64>)(1<<20,e.len-d),put=0;
       for(DWORD i=0;i<len;i++)buf[i]=pass?(u8)rand():0;LARGE_INTEGER q;q.QuadPart=e.off+d;ok=SetFilePointerEx(h,q,0,FILE_BEGIN)&&WriteFile(h,buf,len,&put,0)&&put==len;}
      FlushFileBuffers(h);}
    if(ok){it.state=0;done++;}}
   VirtualFree(buf,0,MEM_RELEASE);openDisk(scanned);if(!vol.ntfs())vol.cluster=0;}
  PostMessage(W,WM_APP+1,done,0);});}
void contextMenu(){if(busy)return;HMENU m=CreatePopupMenu();for(int i=0;i<3;i++)AppendMenuW(m,MF_STRING,i+1,Z(i));POINT p;GetCursorPos(&p);
 int c=TrackPopupMenu(m,TPM_RETURNCMD,p.x,p.y,0,W,0);DestroyMenu(m);if(c)wipe(c==1?1:c==2?3:7);}
