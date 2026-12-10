#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
using u8=uint8_t; using u64=uint64_t; using Buf=std::vector<u8>;
struct Ext{u64 off,len;bool sparse;};
struct Item{std::wstring name,path,by;u64 size=0,time=0,parent=0;int state=2;std::vector<Ext>ext;Buf res;bool resident=false,local=false;};
using Reader=std::function<bool(u64,void*,size_t)>;
using Progress=std::function<void(int)>;
inline u64 le(const u8*p,int n){u64 v=0;while(n--)v=v<<8|p[n];return v;}
inline u64 be(const u8*p,int n){u64 v=0;for(int i=0;i<n;i++)v=v<<8|p[i];return v;}

struct Volume{
 Reader read;u64 size=0,cluster=0,rec=0,mftAt=0;Buf bitmap;bool zero=false,live=false;u64 heap=0;
 bool ntfs(){Buf b(4096);if(!read(0,b.data(),4096)||memcmp(&b[3],"NTFS",4))return false;
  u64 bps=le(&b[11],2),spc=b[13];if(spc>128)spc=1ull<<(256-spc);cluster=bps*spc;
  int r=(int8_t)b[64];rec=r<0?1ull<<-r:r*cluster;mftAt=le(&b[48],8)*cluster;return cluster&&rec>=512&&rec<=65536;}
 bool used(u64 c){return c/8<bitmap.size()&&(bitmap[c/8]>>(c%8)&1);}
 bool fix(u8*r){if(memcmp(r,"FILE",4))return false;u64 o=le(r+4,2),n=le(r+6,2);
  if(!n||o+n*2>rec||(n-1)*512>rec)return false;
  for(u64 i=1;i<n;i++){u8*e=r+i*512-2;if(memcmp(e,r+o,2))return false;memcpy(e,r+o+i*2,2);}return true;}
 void parse(const u8*r,Item&it,bool any=false){
  for(u64 a=le(r+20,2);a+24<=rec;){const u8*p=r+a;u64 type=le(p,4),len=le(p+4,4);
   if(type==0xFFFFFFFF||len<24||a+len>rec)break;
   if(type==0x30&&!p[8]){u64 o=le(p+20,2);const u8*v=p+o;
    if(o+66<=len&&o+66+v[64]*2<=len&&(it.name.empty()||v[65]!=2)){it.name.clear();
     for(int i=0;i<v[64];i++)it.name+=(wchar_t)le(v+66+i*2,2);it.parent=le(v,6);it.time=le(v+16,8);}}
   if(type==0x80&&!p[9]){
    if(le(p+12,2)&0x4001)it.state=0;
    if(!p[8]){u64 n=le(p+16,4),o=le(p+20,2);if(o+n<=len){it.resident=true;it.size=n;it.res.assign(p+o,p+o+n);}}
    else if(len>=64&&(any||!le(p+16,8))){it.size=le(p+48,8);int64_t lcn=0;
     for(u64 i=le(p+32,2);i<len&&p[i];){int l=p[i]&15,o=p[i]>>4;i++;if(!l||l>8||o>8||i+l+o>len)break;
      u64 n=le(p+i,l);i+=l;int64_t d=0;if(o){d=(int64_t)le(p+i,o);if(o<8&&(p[i+o-1]&128))d-=1ll<<(o*8);}i+=o;lcn+=d;
      it.ext.push_back({o?(u64)lcn*cluster:0,n*cluster,!o});}}}
   a+=len;}}
 bool copy(const Item&it,const std::function<bool(const u8*,size_t)>&out){
  if(it.resident)return out(it.res.data(),it.res.size());
  u64 left=it.size;Buf b(1<<20);
  for(auto&e:it.ext)for(u64 d=0;d<e.len&&left;){size_t n=(size_t)std::min<u64>({b.size(),e.len-d,left});
   if(e.sparse)memset(b.data(),0,n);else if(!read(e.off+d,b.data(),n))return false;
   if(!out(b.data(),n))return false;d+=n;left-=n;}
  return !left;}
 void quick(std::vector<Item>&res,std::atomic<bool>&stop,Progress prog){
  Buf r(rec);Item mft;if(!read(mftAt,r.data(),rec)||!fix(r.data()))return;parse(r.data(),mft);
  auto at=[&](u64 n,u8*dst){u64 pos=n*rec;for(auto&e:mft.ext){if(pos<e.len)return !e.sparse&&read(e.off+pos,dst,rec);pos-=e.len;}return false;};
  Item bm;if(at(6,r.data())&&fix(r.data())){parse(r.data(),bm);copy(bm,[&](const u8*p,size_t n){bitmap.insert(bitmap.end(),p,p+n);return true;});}
  std::map<u64,std::pair<std::wstring,u64>>dirs;
  struct Own{u64 from,to,rec;};std::vector<Own>owns;u64 total=mft.size/rec;
  for(u64 n=0;n<total&&!stop;n++){if(n%512==0)prog(int(n*100/total));
   if(!at(n,r.data())||!fix(r.data()))continue;
   u64 base=le(&r[32],6);int f=r[22];
   if(f&1){Item o;parse(r.data(),o,true);for(auto&e:o.ext)if(!e.sparse&&e.len)owns.push_back({e.off/cluster,(e.off+e.len)/cluster,base?base:n});}
   if(base)continue;
   Item it;parse(r.data(),it);if(it.name.empty())continue;
   if(f&2){dirs[n]={it.name,it.parent};continue;}
   if((f&1&&!live)||n<24||(!it.size&&!zero))continue;
   if(!(f&1)&&!it.resident&&it.state){u64 all=0,busy=0,cover=0;for(auto&e:it.ext){cover+=e.len;if(!e.sparse)for(u64 c=e.off/cluster,end=c+e.len/cluster;c<end;c++){all++;busy+=used(c);}}
    it.state=!cover||(all&&busy==all)?0:(busy||cover<it.size)?1:2;}
   res.push_back(std::move(it));}
  auto pathOf=[&](u64 p){std::wstring s;for(int d=0;d<64&&p!=5;d++){auto f=dirs.find(p);if(f==dirs.end())return L"?\\"+s;s=f->second.first+L"\\"+s;p=f->second.second;}return s;};
  // Name the existing file that now occupies a deleted file's clusters.
  std::sort(owns.begin(),owns.end(),[](const Own&a,const Own&b){return a.from<b.from;});
  std::map<u64,std::wstring>names;
  for(auto&it:res){it.path=pathOf(it.parent);if(stop||it.state==2||it.resident)continue;
   for(auto&e:it.ext){if(e.sparse)continue;u64 a=e.off/cluster,b=(e.off+e.len)/cluster;
    auto i=std::upper_bound(owns.begin(),owns.end(),a,[](u64 v,const Own&o){return v<o.from;});
    if(i!=owns.begin()&&(i-1)->to>a)--i;
    if(i==owns.end()||i->from>=b)continue;
    auto&nm=names[i->rec];if(nm.empty()&&at(i->rec,r.data())&&fix(r.data())){Item o;parse(r.data(),o);if(!o.name.empty())nm=pathOf(o.parent)+o.name;}
    it.by=nm;break;}}}
 // Length from the file's own structure; 0 means not a recognised file.
 u64 measure(u64 at,const u8*h,const wchar_t*&ext){
  auto get=[&](u64 o,u8*d,size_t n){return o+n<=size-at&&read(at+o,d,n);};
  auto find=[&](u64 from,const char*m,size_t k,u64 max)->u64{Buf b(65536);
   for(u64 o=from;o<max&&o<size-at;o+=b.size()-k){size_t n=(size_t)std::min<u64>(b.size(),size-at-o);if(!get(o,b.data(),n))break;
    auto i=std::search(b.begin(),b.begin()+n,m,m+k);if(i!=b.begin()+n)return o+(i-b.begin())+k;}return 0;};
  u8 t[12];
  if(!memcmp(h,"\xFF\xD8\xFF",3)){ext=L"jpg";u64 o=2;while(get(o,t,4)&&t[0]==255){u64 l=be(t+2,2);if(t[1]==0xDA)return find(o+2+l,"\xFF\xD9",2,64<<20);o+=2+l;}return 0;}
  if(!memcmp(h,"\x89PNG\r\n\x1a\n",8)){ext=L"png";u64 o=8;while(get(o,t,8)&&o<(64<<20)){u64 l=be(t,4);o+=12+l;if(!memcmp(t+4,"IEND",4))return o;}return 0;}
  if(!memcmp(h,"%PDF-",5)){ext=L"pdf";return find(5,"%%EOF",5,32<<20);}
  if(!memcmp(h,"PK\3\4",4)){ext=L"zip";u64 e=find(4,"PK\5\6",4,256<<20);return e&&get(e+16,t,2)?e+18+le(t,2):0;}
  if(!memcmp(h,"RIFF",4)){ext=!memcmp(h+8,"WAVE",4)?L"wav":!memcmp(h+8,"AVI ",4)?L"avi":!memcmp(h+8,"WEBP",4)?L"webp":nullptr;return ext?le(h+4,4)+8:0;}
  if(!memcmp(h+4,"ftyp",4)){ext=L"mp4";u64 o=0;while(get(o,t,8)){static const char*k[]={"ftyp","moov","mdat","free","skip","wide","uuid","udta","meta","moof","mfra","sidx","pdin"};
    bool ok=false;for(auto s:k)ok|=!memcmp(t+4,s,4);u64 l=be(t,4);if(l==1){u8 x[8];if(!get(o+8,x,8))break;l=be(x,8);}if(!ok||l<8||l>size-at-o)break;o+=l;}return o>32?o:0;}
  return 0;}
 void deep(std::vector<Item>&res,std::atomic<bool>&stop,Progress prog){
  Buf b(1<<20);u64 skip=0,count=0;
  for(u64 base=0;base<size&&!stop;base+=b.size()){prog(int(base*100/size));size_t n=(size_t)std::min<u64>(b.size(),size-base);if(!read(base,b.data(),n))continue;
   for(u64 i=0;i+512<=n&&!stop;i+=512){u64 at=base+i;if(at<skip||(cluster&&at>=heap&&used((at-heap)/cluster)))continue;
    const wchar_t*x=nullptr;u64 len=measure(at,&b[i],x);if(!len||len>size-at)continue;
    Item it;it.name=L"found_"+std::to_wstring(++count)+L"."+x;it.size=len;it.state=1;it.ext={{at,len,false}};res.push_back(it);skip=at+len;}}}
};
