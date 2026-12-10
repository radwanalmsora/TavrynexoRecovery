#pragma once
#include <set>
#include "core.hpp"
inline u64 dosTime(u64 v){int y=1980+(int)(v>>25),m=(v>>21)&15,d=(v>>16)&31;if(!m||!d)return 0;y-=m<=2;
 u64 era=y/400,yoe=y-era*400,doy=(153*(m+(m>2?-3:9))+2)/5+d-1,days=era*146097+yoe*365+yoe/4-yoe/100+doy-584694;
 return (days*86400+((v>>11)&31)*3600+((v>>5)&63)*60+(v&31)*2)*10000000;}
// FAT32 and exFAT. Deleted files are assumed contiguous (their FAT chain is gone).
inline bool fatScan(Volume&v,std::vector<Item>&res,std::atomic<bool>&stop){
 Buf b(4096);if(!v.read(0,b.data(),4096))return false;bool ex=!memcmp(&b[3],"EXFAT   ",8);if(!ex&&memcmp(&b[82],"FAT32",5))return false;
 u64 bps=ex?1ull<<(b[108]&31):le(&b[11],2),cs=ex?bps<<(b[109]&31):bps*b[13];if(bps<512||!cs||cs>(32<<20))return false;
 u64 fat=(ex?le(&b[80],4):le(&b[14],2))*bps,heap=ex?le(&b[88],4)*bps:fat+b[16]*le(&b[36],4)*bps,root=le(&b[ex?96:44],4);
 u64 count=ex?le(&b[92],4):(v.size-heap)/cs;if(heap>=v.size||count>v.size/cs)return false;
 Buf table((size_t)((count+2)*4));for(u64 o=0;o<table.size();o+=1<<20)if(!v.read(fat+o,&table[o],(size_t)std::min<u64>(1<<20,table.size()-o)))return false;
 v.cluster=cs;v.heap=heap;
 auto valid=[&](u64 c){return c>=2&&c<count+2;};
 auto chain=[&](u64 c,u64 len){Buf d;for(u64 i=0;valid(c)&&i<65536&&d.size()<(32<<20);i++){size_t at=d.size();d.resize(at+cs);if(!v.read(heap+(c-2)*cs,&d[at],cs))break;
   if(len){if(d.size()>=len)break;c++;}else c=le(&table[c*4],4)&0x0FFFFFFF;}return d;};
 v.bitmap.assign((size_t)(count/8+1),0);
 if(ex){Buf r=chain(root,0);for(size_t i=0;i+32<=r.size();i+=32)if(r[i]==0x81){Buf m=chain(le(&r[i+20],4),0);m.resize((size_t)(count/8+1));v.bitmap=m;break;}}
 else for(u64 c=2;c<count+2;c++)if(le(&table[c*4],4)&0x0FFFFFFF)v.bitmap[(c-2)/8]|=1<<((c-2)%8);
 std::set<u64>seen;
 std::function<void(u64,u64,std::wstring,bool,int)>walk=[&](u64 first,u64 len,std::wstring path,bool gone,int depth){
  if(stop||depth>32||!valid(first)||!seen.insert(first).second)return;Buf d=chain(first,len?len:gone?cs:0);std::wstring lfn;
  auto add=[&](std::wstring name,u64 c,u64 size,bool dir,bool del,u64 time,bool flat){
   if(dir){walk(c,flat?(size?size:cs):0,path+name+L"\\",del,depth+1);return;}
   if((!del&&!v.live)||(!size&&!v.zero)||(size&&!valid(c)))return;Item it;it.name=name;it.path=path;it.size=size;it.time=time;it.local=true;
   if(size){u64 n=(size+cs-1)/cs,busy=0;if(n>count+2-c)return;if(del){for(u64 k=0;k<n;k++)busy+=v.used(c-2+k);it.state=busy==n?0:busy?1:2;}
    if(del||flat)it.ext={{heap+(c-2)*cs,n*cs,false}};else{u64 x=c;for(u64 k=0;k<n&&valid(x);k++){it.ext.push_back({heap+(x-2)*cs,cs,false});x=le(&table[x*4],4)&0x0FFFFFFF;}}}
   res.push_back(it);};
  for(size_t i=0;i+32<=d.size()&&!stop;i+=32){u8*e=&d[i];if(!e[0])break;
   if(ex){if((e[0]&0x7F)!=5)continue;int n=e[1];if(n<2||i+32*(n+1)>d.size()||(e[32]&0x7F)!=0x40)continue;u8*s=e+32;std::wstring name;
    for(int k=2;k<=n;k++)for(int j=0;j<15&&name.size()<s[3];j++)name+=(wchar_t)le(e+32*k+2+j*2,2);
    add(name,le(s+20,4),le(s+24,8),e[4]&16,gone||!(e[0]&128),dosTime(le(e+12,4)),s[1]&2);i+=32*n;continue;}
   if(e[11]==15){std::wstring p;for(int o:{1,3,5,7,9,14,16,18,20,22,24,28,30}){u64 c=le(e+o,2);if(!c||c==0xFFFF)break;p+=(wchar_t)c;}lfn=p+lfn;continue;}
   std::wstring name=lfn;lfn.clear();if((e[11]&8)||e[0]=='.')continue;
   if(name.empty()){for(int k=0;k<11;k++){if(k==8&&e[8]!=' ')name+=L'.';if(e[k]!=' ')name+=(wchar_t)(k==0&&e[0]==0xE5?'_':e[k]);}}
   add(name,le(e+20,2)<<16|le(e+26,2),le(e+28,4),e[11]&16,gone||e[0]==0xE5,dosTime(le(e+22,4)),false);}};
 walk(root,0,L"",false,0);return true;}
