#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <random>
#include <algorithm>
#include <stdexcept>
#include <cstring>
#include <cwctype>
#include <functional>
#include "WebView2.h"
using namespace std;
using namespace Gdiplus;

#define WM_LOG (WM_APP+1)
#define WM_ME (WM_APP+2)
#define WM_DONE (WM_APP+3)
#define WM_RES (WM_APP+4)
#define WM_CNTC (WM_APP+5)
#define WM_PRG (WM_APP+6)
#define WM_JS (WM_APP+7)
#define WM_DRG (WM_APP+8)

const int WW=640,WH=780;
HWND hw,hb;
float sc=1;
atomic<bool> stopf(false);
wstring dir;
string tok;
double cfg[6]={1,3,40,20,40,30};
bool fmt=true,img=false;
const char*defids="";

struct Ch{string id;wstring nm;int st=0,cnt=-1;bool on=true;};
vector<Ch> chs;
vector<pair<wstring,wstring>> lines;
int mest=0;
bool run=false,bk=true;
wstring me;
struct Pg{int k=0,n=0;wstring nm;int d=0,t=0;};
Pg pg;
Bitmap*bubi;
ICoreWebView2Controller*ctl;
ICoreWebView2*wv;
bool rdy=false;
wstring tdir,shp;
const int M=64;
struct Bu{float x,y,r;int sz,v;vector<UINT32> px;};
vector<Bu> bus;
vector<RECT> drn;
DWORD t00;

wstring w(const string&s){
    if(s.empty())return L"";
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),0,0);
    wstring r(n,0);
    MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&r[0],n);
    return r;
}
string u8(const wstring&s){
    if(s.empty())return "";
    int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),0,0,0,0);
    string r(n,0);
    WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),&r[0],n,0,0);
    return r;
}
void lg(wstring s){
    SYSTEMTIME t;GetLocalTime(&t);
    wchar_t b[16];swprintf(b,16,L"%02d:%02d:%02d",t.wHour,t.wMinute,t.wSecond);
    PostMessageW(hw,WM_LOG,0,(LPARAM)new pair<wstring,wstring>(b,s));
}
wstring gt(HWND h){int n=GetWindowTextLengthW(h);wstring s(n+1,0);GetWindowTextW(h,&s[0],n+1);s.resize(n);return s;}

struct J{
    int t=0;string s;double n=0;
    vector<pair<string,J>> o;vector<J> a;
    const J&operator[](const string&k)const{static J z;for(auto&p:o)if(p.first==k)return p.second;return z;}
};
struct P{
    const string&s;size_t i;
    P(const string&x):s(x),i(0){}
    char c(){return i<s.size()?s[i]:0;}
    void ws(){while(i<s.size()&&isspace((unsigned char)s[i]))i++;}
    void put(string&r,unsigned cp){
        if(cp<0x80)r+=(char)cp;
        else if(cp<0x800){r+=(char)(0xC0|cp>>6);r+=(char)(0x80|(cp&63));}
        else if(cp<0x10000){r+=(char)(0xE0|cp>>12);r+=(char)(0x80|(cp>>6&63));r+=(char)(0x80|(cp&63));}
        else{r+=(char)(0xF0|cp>>18);r+=(char)(0x80|(cp>>12&63));r+=(char)(0x80|(cp>>6&63));r+=(char)(0x80|(cp&63));}
    }
    string str(){
        string r;i++;
        while(i<s.size()&&s[i]!='"'){
            if(s[i]=='\\'&&i+1<s.size()){
                i++;char e=s[i];
                if(e=='n')r+='\n';else if(e=='t')r+='\t';else if(e=='r')r+='\r';else if(e=='b'||e=='f'){}
                else if(e=='u'&&i+4<s.size()){
                    unsigned cp=stoul(s.substr(i+1,4),0,16);i+=4;
                    if(cp>=0xD800&&cp<0xDC00&&i+6<s.size()&&s[i+1]=='\\'&&s[i+2]=='u'){
                        unsigned lo=stoul(s.substr(i+3,4),0,16);cp=0x10000+((cp-0xD800)<<10)+(lo-0xDC00);i+=6;
                    }
                    put(r,cp);
                }else r+=e;
            }else r+=s[i];
            i++;
        }
        i++;return r;
    }
    J val(){
        ws();J j;char ch=c();
        if(ch=='{'){
            j.t=5;i++;ws();
            if(c()=='}'){i++;return j;}
            while(i<s.size()){
                ws();string k=str();ws();i++;
                j.o.emplace_back(move(k),val());ws();
                if(c()==','){i++;continue;}
                i++;break;
            }
        }else if(ch=='['){
            j.t=4;i++;ws();
            if(c()==']'){i++;return j;}
            while(i<s.size()){
                j.a.push_back(val());ws();
                if(c()==','){i++;continue;}
                i++;break;
            }
        }else if(ch=='"'){j.t=3;j.s=str();}
        else if(ch=='t'){j.t=1;j.n=1;i+=4;}
        else if(ch=='f'){j.t=1;i+=5;}
        else if(ch=='n'){i+=4;}
        else if(ch){
            j.t=2;size_t b=i;
            while(i<s.size()&&(isdigit((unsigned char)s[i])||strchr("+-.eE",s[i])))i++;
            j.n=atof(s.substr(b,i-b).c_str());
            if(i==b)i++;
        }
        return j;
    }
};
J parse(const string&s){P p(s);return p.val();}

struct Ses{HINTERNET ss=0,cn=0;~Ses(){if(cn)WinHttpCloseHandle(cn);if(ss)WinHttpCloseHandle(ss);}};
thread_local Ses*sp=0;thread_local const string*ttk=0;
int req(const wchar_t*m,const wstring&path,const string&body,string&out){
    out.clear();int st=0;
    if(!sp||!ttk)return 0;
    Ses&ses=*sp;
    if(!ses.ss){ses.ss=WinHttpOpen(L"Mozilla/5.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);if(ses.ss)WinHttpSetTimeouts(ses.ss,15000,15000,30000,30000);}
    if(!ses.ss)return 0;
    if(!ses.cn)ses.cn=WinHttpConnect(ses.ss,L"discord.com",INTERNET_DEFAULT_HTTPS_PORT,0);
    HINTERNET cn=ses.cn;
    HINTERNET r=cn?WinHttpOpenRequest(cn,m,(L"/api/v9"+path).c_str(),0,0,0,WINHTTP_FLAG_SECURE):0;
    if(r){
        wstring h=L"Authorization: "+w(*ttk)+L"\r\n";
        if(!body.empty())h+=L"Content-Type: application/json\r\n";
        BOOL ok=WinHttpSendRequest(r,h.c_str(),(DWORD)-1,body.empty()?0:(LPVOID)body.data(),(DWORD)body.size(),(DWORD)body.size(),0);
        if(ok)ok=WinHttpReceiveResponse(r,0);
        if(ok){
            DWORD sc=0,sz=sizeof(sc);
            WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&sc,&sz,0);
            st=sc;
            DWORD av=0;
            while(WinHttpQueryDataAvailable(r,&av)&&av){
                string b(av,0);DWORD rd=0;
                WinHttpReadData(r,&b[0],av,&rd);
                out.append(b,0,rd);
            }
        }
        WinHttpCloseHandle(r);
    }
    if(!st&&ses.cn){WinHttpCloseHandle(ses.cn);ses.cn=0;}
    return st;
}

struct Stp{};
void zz(double sec){for(double t=0;t<sec;t+=0.1){if(stopf)throw Stp();Sleep(100);}}

J api(const wchar_t*m,const wstring&p,const string&b=""){
    for(int tr=0;;tr++){
        if(stopf)throw Stp();
        string o;int st=req(m,p,b,o);
        if(st==429){
            double ra=parse(o)["retry_after"].n;
            if(ra<=0)ra=5;
            ra=ra*1.5+2;
            lg(L"дискорд просит подождать, жду "+to_wstring((int)ra)+L" с");
            zz(ra);continue;
        }
        if(st==0||st>=500){
            if(tr>=6)throw runtime_error("дискорд не отвечает, проверь инет");
            lg(L"нет ответа, пробую ещё раз");
            zz(5);continue;
        }
        if((st==404||st==403)&&!wcscmp(m,L"DELETE")){if(st==403)lg(L"одно сообщение удалить нельзя (403), пропускаю");return J();}
        if(st>=400)throw st;
        return parse(o);
    }
}

wstring nm(const J&c){
    if(c["name"].t==3&&!c["name"].s.empty())return w(c["name"].s);
    wstring r;
    for(auto&x:c["recipients"].a){
        if(!r.empty())r+=L", ";
        r+=w(x["global_name"].t==3?x["global_name"].s:x["username"].s);
    }
    return r.empty()?w(c["id"].s):r;
}

wstring tms(const string&ts){
    SYSTEMTIME u={},l={};
    if(sscanf(ts.c_str(),"%hu-%hu-%huT%hu:%hu:%hu",&u.wYear,&u.wMonth,&u.wDay,&u.wHour,&u.wMinute,&u.wSecond)!=6)return w(ts);
    if(!SystemTimeToTzSpecificLocalTime(0,&u,&l))l=u;
    wchar_t b[32];swprintf(b,32,L"%02d.%02d.%04d %02d:%02d",l.wDay,l.wMonth,l.wYear,l.wHour,l.wMinute);
    return b;
}
wstring fixn(wstring s){
    for(auto&c:s)if(c<32||wcschr(L"\\/:*?\"<>|",c))c=L'_';
    if(s.size()>60)s.resize(60);
    return s;
}
string he(const string&s){
    string r;
    for(char c:s){if(c=='<')r+="&lt;";else if(c=='>')r+="&gt;";else if(c=='&')r+="&amp;";else if(c=='"')r+="&quot;";else if(c=='\n')r+="<br>";else r+=c;}
    return r;
}
bool dl(const string&url,const wstring&to){
    wstring u=w(url);
    URL_COMPONENTS uc={sizeof(uc)};
    wchar_t host[256],path[4096];
    uc.lpszHostName=host;uc.dwHostNameLength=256;uc.lpszUrlPath=path;uc.dwUrlPathLength=4096;
    wchar_t ex[4096]=L"";uc.lpszExtraInfo=ex;uc.dwExtraInfoLength=4096;
    if(!WinHttpCrackUrl(u.c_str(),0,0,&uc))return false;
    wstring pp=wstring(path)+ex;
    bool ok=false;
    HINTERNET ss=WinHttpOpen(L"Mozilla/5.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);
    if(!ss)return false;
    WinHttpSetTimeouts(ss,15000,15000,30000,60000);
    HINTERNET cn=WinHttpConnect(ss,host,uc.nPort,0);
    HINTERNET r=cn?WinHttpOpenRequest(cn,L"GET",pp.c_str(),0,0,0,uc.nScheme==INTERNET_SCHEME_HTTPS?WINHTTP_FLAG_SECURE:0):0;
    if(r&&WinHttpSendRequest(r,0,0,0,0,0,0)&&WinHttpReceiveResponse(r,0)){
        DWORD sc=0,sz=sizeof(sc);
        WinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&sc,&sz,0);
        if(sc==200){
            FILE*fp=_wfopen(to.c_str(),L"wb");
            if(fp){
                DWORD av=0;ok=true;
                while(WinHttpQueryDataAvailable(r,&av)&&av){
                    string b(av,0);DWORD rd=0;
                    WinHttpReadData(r,&b[0],av,&rd);
                    fwrite(b.data(),1,rd,fp);
                }
                fclose(fp);
            }
        }
    }
    if(r)WinHttpCloseHandle(r);
    if(cn)WinHttpCloseHandle(cn);
    WinHttpCloseHandle(ss);
    return ok;
}
bool isimg(const J&x){
    if(x["content_type"].s.rfind("image/",0)==0)return true;
    string f=x["filename"].s;for(auto&c:f)c=tolower(c);
    for(auto e:{".png",".jpg",".jpeg",".gif",".webp",".bmp"})if(f.size()>strlen(e)&&f.compare(f.size()-strlen(e),strlen(e),e)==0)return true;
    return false;
}
bool bkp(const J&c,const vector<J>&ms,wstring&fn,bool ht,bool pics){
    CreateDirectoryW((dir+L"история").c_str(),0);
    SYSTEMTIME t;GetLocalTime(&t);
    wchar_t b[64];swprintf(b,64,L"_%04d-%02d-%02d_%02d-%02d-%02d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
    wstring base=L"история\\"+fixn(nm(c))+b,fd,file;
    if(pics){fd=base+L"\\";CreateDirectoryW((dir+base).c_str(),0);file=fd+(ht?L"чат.html":L"чат.txt");fn=base;}
    else{file=base+(ht?L".html":L".txt");fn=file;}
    string cn=u8(nm(c)),o;
    int got=0,nimg=0;
    if(ht)o="<!doctype html><html><head><meta charset=utf-8><title>"+he(cn)+"</title><style>body{background:#0b0809;color:#ecdcd0;font:14px 'Segoe UI',sans-serif;margin:0;padding:24px 32px}h1{color:#e0484e;font-size:20px;margin:0 0 4px}.s{color:#a58b82;margin-bottom:20px}.m{padding:6px 0;border-bottom:1px solid #1d1416}.t{color:#96080f;font-weight:700;margin-right:8px}.a{font-weight:700;margin-right:6px}.x{white-space:pre-wrap}img{display:block;max-width:420px;max-height:360px;margin:6px 0;border:1px solid #3a1418}a{color:#e0484e}</style></head><body><h1>"+he(cn)+"</h1><div class=s>id "+c["id"].s+" &middot; сообщений: "+to_string(ms.size())+"</div>\n";
    else o="\xEF\xBB\xBF"+u8(L"чат: "+nm(c)+L" (id "+w(c["id"].s)+L")\r\nсообщений: "+to_wstring(ms.size())+L"\r\n\r\n");
    for(size_t i=ms.size();i-->0;){
        auto&m=ms[i];
        auto&a=m["author"];
        string au=a["global_name"].t==3?a["global_name"].s:a["username"].s,tm=u8(tms(m["timestamp"].s));
        string tx,hx;
        for(char ch:m["content"].s){if(ch=='\n')tx+="\r\n    ";else tx+=ch;}
        hx=he(m["content"].s);
        int ai=0;
        for(auto&x:m["attachments"].a){
            ai++;
            string loc;
            if(pics&&isimg(x)){
                wchar_t nb[32];swprintf(nb,32,L"%05d_%d_",(int)(ms.size()-i),ai);
                wstring ln=nb+fixn(w(x["filename"].s));
                if(dl(x["url"].s,dir+fd+ln)){loc=u8(ln);got++;}
                nimg++;
                zz(0.3);
            }
            if(!loc.empty()){tx+=(tx.empty()?"":" ")+string("[картинка: ")+loc+"]";hx+="<img src=\""+he(loc)+"\">";}
            else{tx+=(tx.empty()?"":" ")+string("[файл: ")+x["url"].s+"]";hx+=" <a href=\""+he(x["url"].s)+"\">"+he(x["filename"].s)+"</a>";}
        }
        for(auto&x:m["sticker_items"].a){tx+=(tx.empty()?"":" ")+string("[стикер: ")+x["name"].s+"]";hx+=" [стикер: "+he(x["name"].s)+"]";}
        if(tx.empty()){tx="[без текста]";hx="<i>без текста</i>";}
        if(ht)o+="<div class=m><span class=t>"+he(tm)+"</span><span class=a>"+he(au)+"</span><span class=x>"+hx+"</span></div>\n";
        else o+="["+tm+"] "+au+": "+tx+"\r\n";
    }
    if(ht)o+="</body></html>\n";
    if(pics&&nimg)lg(nm(c)+L": картинок скачано "+to_wstring(got)+L" из "+to_wstring(nimg));
    FILE*fp=_wfopen((dir+file).c_str(),L"wb");
    if(!fp)return false;
    bool ok=fwrite(o.data(),1,o.size(),fp)==o.size();
    fclose(fp);
    return ok;
}

bool fnd(const J&dms,const string&id,J&f){
    for(auto&c:dms.a)if(c["id"].s==id){f=c;return true;}
    for(auto&c:dms.a){
        if((int)c["type"].n!=1)continue;
        for(auto&r:c["recipients"].a)if(r["id"].s==id){f=c;return true;}
    }
    try{f=api(L"POST",L"/users/@me/channels","{\"recipient_id\":\""+id+"\"}");return !f["id"].s.empty();}
    catch(int){return false;}
}

struct Rs{string id;wstring nm;int st;};
void res(vector<string> ids,bool wme,string tk){
    Ses se;sp=&se;ttk=&tk;
    try{
        if(wme){
            try{
                J m=api(L"GET",L"/users/@me");
                PostMessageW(hw,WM_ME,1,(LPARAM)new wstring(w(m["global_name"].t==3?m["global_name"].s:m["username"].s)));
            }catch(int e){PostMessageW(hw,WM_ME,2,0);if(e==401){lg(L"ошибка: токен неверный или устарел (401)");return;}}
        }
        if(ids.empty())return;
        J dms=api(L"GET",L"/users/@me/channels");
        for(auto&id:ids){
            J f;
            if(fnd(dms,id,f))PostMessageW(hw,WM_RES,0,(LPARAM)new Rs{id,nm(f),1});
            else PostMessageW(hw,WM_RES,0,(LPARAM)new Rs{id,L"",2});
        }
    }
    catch(Stp&){}
    catch(int e){lg(L"не получилось найти чаты, ошибка "+to_wstring(e));}
    catch(exception&e){lg(L"ошибка: "+w(e.what()));}
}

void prg(int k,int n,const wstring&s,int d,int t){PostMessageW(hw,WM_PRG,0,(LPARAM)new Pg{k,n,s,d,t});}
struct Cc{string id;int n;};

void work(vector<string> ids,int md,bool bk,bool ht,bool pics,string tk){
    Ses se;sp=&se;ttk=&tk;
    int tot=0,all=0,sv=0;
    DWORD t0=GetTickCount();
    const wchar_t*nmd[3]={L"подсчёт",L"экспорт",L"удаление"};
    mt19937 rng(GetTickCount());
    auto rnd=[&](double a,double b){return uniform_real_distribution<double>(a,b)(rng);};
    try{
        J m=api(L"GET",L"/users/@me");
        string my=m["id"].s;
        J dms=api(L"GET",L"/users/@me/channels");
        vector<pair<string,J>> ch;
        for(auto&id:ids){
            J f;
            if(!fnd(dms,id,f)){lg(L"не нашла чат "+w(id)+L", пропускаю");PostMessageW(hw,WM_RES,0,(LPARAM)new Rs{id,L"",2});continue;}
            bool dup=false;
            for(auto&x:ch)if(x.second["id"].s==f["id"].s)dup=true;
            if(!dup)ch.push_back({id,f});
        }
        if(ch.empty()){lg(L"нечего делать, ни один чат не нашёлся");PostMessageW(hw,WM_DONE,0,0);return;}
        lg(wstring(nmd[md])+L" начинается, чатов: "+to_wstring(ch.size()));
        int n=(int)ch.size();
        for(int k=0;k<n;k++){
            auto&c=ch[k].second;
            string cid=c["id"].s,bef;
            wstring cn=nm(c);
            prg(k+1,n,cn,0,0);
            lg(cn+L": загружаю сообщения");
            vector<J> ms;
            vector<string> mine;
            bool keep=md==1||(md==2&&bk);
            size_t total=0;
            while(true){
                J b=api(L"GET",w("/channels/"+cid+"/messages?limit=100"+(bef.empty()?"":"&before="+bef)));
                if(b.a.empty())break;
                bef=b.a.back()["id"].s;
                total+=b.a.size();
                for(auto&x:b.a){
                    int ty=(int)x["type"].n;
                    if(x["author"]["id"].s==my&&(ty==0||ty==19||ty==20||ty==21))mine.push_back(x["id"].s);
                    if(keep)ms.push_back(move(x));
                }
                zz(0.7);
            }
            all+=mine.size();
            PostMessageW(hw,WM_CNTC,0,(LPARAM)new Cc{ch[k].first,(int)mine.size()});
            lg(cn+L": найдено "+to_wstring(mine.size())+L" моих сообщений из "+to_wstring(total));
            if(md!=2)prg(k+1,n,cn,(int)mine.size(),(int)mine.size());
            if(md==1||(md==2&&bk)){
                wstring fn;
                if(bkp(c,ms,fn,ht,pics)){sv++;lg(cn+L": лог сохранён в "+fn);}
                else{
                    lg(cn+L": не получилось сохранить лог");
                    if(md==2){lg(cn+L": чат пропущен, чтобы ничего не потерять");continue;}
                }
            }
            if(md!=2)continue;
            if(mine.empty()){lg(cn+L": удалять нечего");continue;}
            int del=0;
            prg(k+1,n,cn,0,(int)mine.size());
            for(auto&id:mine){
                api(L"DELETE",w("/channels/"+cid+"/messages/"+id));
                del++;tot++;
                prg(k+1,n,cn,del,(int)mine.size());
                if(del%10==0||del==(int)mine.size())lg(L"удалено "+to_wstring(del)+L" из "+to_wstring(mine.size()));
                zz(rnd(cfg[0],cfg[1]));
                if(cfg[2]>=1&&tot%(int)cfg[2]==0){
                    double p=rnd(cfg[3],cfg[4]);
                    lg(L"перерыв "+to_wstring((int)p)+L" с");
                    zz(p);
                }
            }
            PostMessageW(hw,WM_CNTC,0,(LPARAM)new Cc{ch[k].first,(int)mine.size()-del});
            lg(cn+L": удалено "+to_wstring(del));
            if(k+1<n){
                lg(L"пауза перед следующим чатом "+to_wstring((int)cfg[5])+L" с");
                zz(cfg[5]);
            }
        }
        DWORD sec=(GetTickCount()-t0)/1000;
        wchar_t dur[32];swprintf(dur,32,L"%u:%02u:%02u",sec/3600,sec/60%60,sec%60);
        if(md==0)lg(L"подсчёт завершён, всего моих сообщений: "+to_wstring(all));
        else if(md==1)lg(L"экспорт завершён, чатов: "+to_wstring(sv)+L" из "+to_wstring(n));
        else{
            lg(L"удаление завершено");
            lg(L"удалено "+to_wstring(tot)+L" из "+to_wstring(all)+(bk?L", логов сохранено: "+to_wstring(sv):L"")+L", время "+dur);
        }
    }
    catch(Stp&){lg(wstring(nmd[md])+L" остановлено"+(md==2?L", успела удалить: "+to_wstring(tot):L""));}
    catch(int e){lg(e==401?wstring(L"ошибка: токен неверный или устарел (401)"):L"ошибка дискорда: "+to_wstring(e));}
    catch(exception&e){lg(L"ошибка: "+w(e.what()));}
    PostMessageW(hw,WM_DONE,0,0);
}

string rd(const wstring&f){
    string s;
    FILE*fp=_wfopen((dir+f).c_str(),L"rb");
    if(!fp)return s;
    char b[4096];size_t n;
    while((n=fread(b,1,sizeof b,fp))>0)s.append(b,n);
    fclose(fp);
    if(s.size()>=3&&(unsigned char)s[0]==0xEF&&(unsigned char)s[1]==0xBB)s=s.substr(3);
    return s;
}
string rtok(){
    string s=rd(L"token.txt"),r;
    for(char c:s)if(!isspace((unsigned char)c)&&c!='"')r+=c;
    return r;
}

void save(){
    FILE*fp=_wfopen((dir+L"settings.txt").c_str(),L"wb");
    if(!fp)return;
    fprintf(fp,"%g %g %g %g %g %g %d %d %d\n",cfg[0],cfg[1],cfg[2],cfg[3],cfg[4],cfg[5],(int)fmt,(int)img,(int)bk);
    for(auto&c:chs)fprintf(fp,"%s\n",c.id.c_str());
    fclose(fp);
}
void load(){
    string s=rd(L"settings.txt"),ids=defids;
    size_t p=s.find('\n');
    if(!s.empty()&&p!=string::npos){
        double t[6];int f1=1,f2=0,f3=1;
        if(sscanf(s.substr(0,p).c_str(),"%lf %lf %lf %lf %lf %lf %d %d %d",&t[0],&t[1],&t[2],&t[3],&t[4],&t[5],&f1,&f2,&f3)>=6){for(int i=0;i<6;i++)cfg[i]=t[i];fmt=f1;img=f2;bk=f3;}
        ids=s.substr(p+1);
    }
    string cur;
    for(char c:ids+"\n"){
        if(c>='0'&&c<='9')cur+=c;
        else if(!cur.empty()){
            bool d=false;for(auto&x:chs)if(x.id==cur)d=true;
            if(!d){Ch x;x.id=cur;chs.push_back(x);}
            cur.clear();
        }
    }
}

wstring f2(double a,double b){
    wchar_t s[64];
    if(a==b)swprintf(s,64,L"%g",a);else swprintf(s,64,L"%g – %g",a,b);
    return s;
}
vector<double> nums(const wstring&s){
    vector<double> r;wstring cur;
    for(wchar_t c:s+L" "){
        if((c>=L'0'&&c<=L'9')||c==L'.'||c==L',')cur+=(c==L','?L'.':c);
        else if(!cur.empty()){r.push_back(_wtof(cur.c_str()));cur.clear();}
    }
    return r;
}

template<class I,class A,class B> struct H:I{
    LONG rc=1;function<HRESULT(A,B)> f;
    H(function<HRESULT(A,B)> x):f(x){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**p)override{*p=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&rc);}
    ULONG STDMETHODCALLTYPE Release()override{LONG r=InterlockedDecrement(&rc);if(!r)delete this;return r;}
    HRESULT STDMETHODCALLTYPE Invoke(A a,B b)override{return f(a,b);}
};

template<class I> struct H1:I{
    LONG rc=1;function<HRESULT(HRESULT)> f;
    H1(function<HRESULT(HRESULT)> x):f(x){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**p)override{*p=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&rc);}
    ULONG STDMETHODCALLTYPE Release()override{LONG r=InterlockedDecrement(&rc);if(!r)delete this;return r;}
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT a)override{return f(a);}
};

bool res2(int id,void*&p,DWORD&n){
    HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
    if(!r)return false;
    n=SizeofResource(0,r);p=LockResource(LoadResource(0,r));
    return p!=0;
}
bool dump(int id,const wstring&to,bool force){
    void*p;DWORD n;
    if(!res2(id,p,n))return false;
    if(!force){
        WIN32_FILE_ATTRIBUTE_DATA fa;
        if(GetFileAttributesExW(to.c_str(),GetFileExInfoStandard,&fa)&&fa.nFileSizeLow==n)return true;
    }
    FILE*fp=_wfopen(to.c_str(),L"wb");
    if(!fp)return false;
    fwrite(p,1,n,fp);fclose(fp);
    return true;
}
Bitmap*ld(int id){
    void*p;DWORD n;
    if(!res2(id,p,n))return new Bitmap(1,1,PixelFormat32bppPARGB);
    IStream*s=SHCreateMemStream((BYTE*)p,n);
    Bitmap*b=Bitmap::FromStream(s);
    Bitmap*o=new Bitmap(b->GetWidth(),b->GetHeight(),PixelFormat32bppPARGB);
    {Graphics g(o);g.DrawImage(b,0,0,b->GetWidth(),b->GetHeight());}
    delete b;s->Release();
    return o;
}

string je(const wstring&x){
    string s=u8(x),r="\"";
    for(unsigned char c:s){
        if(c=='"')r+="\\\"";else if(c=='\\')r+="\\\\";else if(c=='\n')r+="\\n";else if(c=='\r'){}else if(c<32){char b[8];sprintf(b,"\\u%04x",c);r+=b;}else r+=c;
    }
    return r+"\"";
}
void snd(const string&j){if(wv&&rdy)wv->PostWebMessageAsJson(w(j).c_str());}
void rf(){
    if(!rdy)return;
    string j="{\"t\":\"st\",\"run\":"+to_string(run)+",\"mest\":"+to_string(mest)+",\"me\":"+je(me)+",\"tok\":"+to_string(!tok.empty())+",\"chs\":[";
    for(size_t i=0;i<chs.size();i++){
        auto&c=chs[i];
        if(i)j+=",";
        j+="{\"id\":"+je(w(c.id))+",\"nm\":"+je(c.nm)+",\"st\":"+to_string(c.st)+",\"cnt\":"+to_string(c.cnt)+",\"on\":"+to_string(c.on)+"}";
    }
    j+="],\"bk\":"+to_string(bk)+",\"fmt\":"+to_string(fmt)+",\"img\":"+to_string(img)+",\"cf\":["+je(f2(cfg[0],cfg[1]))+","+je(f2(cfg[2],cfg[2]))+","+je(f2(cfg[3],cfg[4]))+","+je(f2(cfg[5],cfg[5]))+"]";
    j+=",\"pg\":{\"k\":"+to_string(pg.k)+",\"n\":"+to_string(pg.n)+",\"nm\":"+je(pg.nm)+",\"d\":"+to_string(pg.d)+",\"t\":"+to_string(pg.t)+"}}";
    snd(j);
}

void add(const wstring&s){
    if(run)return;
    string id;
    for(wchar_t c:s)if(c>=L'0'&&c<=L'9')id+=(char)c;
    if(id.size()<15){MessageBoxW(hw,L"айди должен быть только из цифр",L"ошибка",MB_ICONERROR);return;}
    snd("{\"t\":\"clrin\"}");
    for(auto&c:chs)if(c.id==id)return;
    Ch c;c.id=id;chs.push_back(c);
    save();
    if(!tok.empty())thread(res,vector<string>{id},false,tok).detach();
    rf();
}

bool rdcfg(const vector<wstring>&v,bool loud){
    if(v.size()<4)return false;
    vector<double> a=nums(v[0]),b=nums(v[1]),c=nums(v[2]),d=nums(v[3]);
    if(a.empty()||b.empty()||c.empty()||d.empty()){if(loud)MessageBoxW(hw,L"в дилеях должны быть числа",L"ошибка",MB_ICONERROR);return false;}
    cfg[0]=a[0];cfg[1]=a.size()>1?a[1]:a[0];
    cfg[2]=b[0];
    cfg[3]=c[0];cfg[4]=c.size()>1?c[1]:c[0];
    cfg[5]=d[0];
    if(cfg[1]<cfg[0])swap(cfg[0],cfg[1]);
    if(cfg[4]<cfg[3])swap(cfg[3],cfg[4]);
    return true;
}

void go(int md,const vector<wstring>&cf){
    if(run){stopf=true;lg(L"останавливаю…");return;}
    tok=rtok();
    if(tok.empty()){MessageBoxW(hw,L"положи токен в файл token.txt рядом с программой",L"нет токена",MB_ICONERROR);rf();return;}
    vector<string> ids;
    for(auto&c:chs)if(c.on&&c.st!=2)ids.push_back(c.id);
    if(ids.empty()){MessageBoxW(hw,L"не выбран ни один чат",L"ошибка",MB_ICONERROR);return;}
    if(!rdcfg(cf,true)){rf();return;}
    save();rf();
    if(md==2&&MessageBoxW(hw,(L"будут удалены ВСЕ твои сообщения в "+to_wstring(ids.size())+L" чатах.\n"+(bk?wstring(L"перед ликвидацией лог каждого чата сохранится в папку история (")+(fmt?L"html":L"txt")+(img?L", с картинками":L"")+L").\n":wstring(L"лог НЕ сохранится.\n"))+L"это необратимо. продолжить?").c_str(),L"точно?",MB_YESNO|MB_ICONWARNING)!=IDYES)return;
    stopf=false;run=true;
    pg=Pg();
    thread(work,ids,md,bk,fmt,img,tok).detach();
    rf();
}

void onjs(const string&s){
    J m=parse(s);
    string t=m["t"].s;
    if(t=="ready"){
        rdy=true;rf();
        if(!shp.empty())SetTimer(hw,2,3000,0);
        string j="{\"t\":\"logs\",\"l\":[";
        size_t st=lines.size()>500?lines.size()-500:0;
        for(size_t i=st;i<lines.size();i++){if(i>st)j+=",";j+="["+je(lines[i].first)+","+je(lines[i].second)+"]";}
        snd(j+"]}");
        return;
    }
    if(t=="err"){lg(L"ошибка интерфейса: "+w(m["v"].s));return;}
    if(t=="drag"){PostMessageW(hw,WM_DRG,0,0);return;}
    if(t=="min"){ShowWindow(hw,SW_MINIMIZE);return;}
    if(t=="close"){PostMessageW(hw,WM_CLOSE,0,0);return;}
    vector<wstring> cf;for(auto&x:m["c"].a)cf.push_back(w(x.s));
    if(t=="go"){go((int)m["md"].n,cf);return;}
    if(run){rf();return;}
    int i=(int)m["i"].n;
    if(t=="add")add(w(m["v"].s));
    else if(t=="rm"&&i>=0&&i<(int)chs.size())chs.erase(chs.begin()+i);
    else if(t=="tog"&&i>=0&&i<(int)chs.size())chs[i].on=!chs[i].on;
    else if(t=="all"){for(auto&c:chs)if(c.st!=2)c.on=true;}
    else if(t=="none"){for(auto&c:chs)c.on=false;}
    else if(t=="clr"){if(!chs.empty()&&MessageBoxW(hw,L"очистить весь список чатов?",L"dm confession killer",MB_YESNO)==IDYES)chs.clear();}
    else if(t=="bk")bk=!bk;
    else if(t=="fmt")fmt=!fmt;
    else if(t=="img")img=!img;
    else if(t=="cfg")rdcfg(cf,false);
    save();
    rf();
}

HDC bdc;HBITMAP bbm;UINT32*bbits;int bw,bh;
void mkbus(){
    mt19937 rg(1337);
    auto rn=[&](float a,float b){return uniform_real_distribution<float>(a,b)(rg);};
    int n=40,T=bubi->GetHeight(),nv=bubi->GetWidth()/T;
    vector<int> bag;
    for(int i=0;i<n;i++){
        float r=rn(0,1);r=3.f+powf(r,2.2f)*27;
        float u=(i+rn(.1f,.9f))/n*2*(WW+WH),x,y,o=rn(-18,r*.45f);
        if(u<WW){x=u;y=-o;}
        else if(u<WW+WH){x=WW+o;y=u-WW;}
        else if(u<2*WW+WH){x=2*WW+WH-u;y=WH+o;}
        else{x=-o;y=2*(WW+WH)-u;}
        if(bag.empty()){for(int j=0;j<nv;j++)bag.push_back(j);shuffle(bag.begin(),bag.end(),rg);}
        int v=bag.back();bag.pop_back();
        Bu b;b.x=x;b.y=y;b.r=r;b.v=v;
        b.sz=(int)ceilf(T*r/58.f*sc)+2;
        float k=rn(.72f,1.08f),dk=k;
        Bitmap bm(b.sz,b.sz,PixelFormat32bppPARGB);
        {
            Graphics g(&bm);
            g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
            g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
            ColorMatrix cm={{{k,0,0,0,0},{0,dk*dk,0,0,0},{0,0,dk*dk,0,0},{0,0,0,1,0},{0,0,0,0,1}}};
            ImageAttributes ia;ia.SetColorMatrix(&cm);
            g.DrawImage(bubi,Rect(0,0,b.sz,b.sz),v*T,0,T,T,UnitPixel,&ia);
        }
        BitmapData bd;Rect rr(0,0,b.sz,b.sz);
        bm.LockBits(&rr,ImageLockModeRead,PixelFormat32bppPARGB,&bd);
        b.px.resize(b.sz*b.sz);
        for(int yy=0;yy<b.sz;yy++)memcpy(&b.px[yy*b.sz],(BYTE*)bd.Scan0+yy*bd.Stride,b.sz*4);
        bm.UnlockBits(&bd);
        bus.push_back(move(b));
    }
    delete bubi;bubi=0;
}
void bub(){
    if(!hb)return;
    if(IsIconic(hw)||!IsWindowVisible(hw))return;
    float t=(GetTickCount()-t00)/1000.f;
    for(auto&r:drn)for(int y=r.top;y<r.bottom;y++)memset(bbits+y*bw+r.left,0,(r.right-r.left)*4);
    drn.clear();
    int i=0;
    for(auto&b:bus){
        float x=b.x+M+sinf(t*.55f+i*1.1f)*2.5f,y=b.y+M+sinf(t*.9f+i*1.7f)*(2.f+b.r*.25f);
        i++;
        int x0=(int)(x*sc-b.sz/2),y0=(int)(y*sc-b.sz/2);
        int ax=max(0,x0),ay=max(0,y0),bx=min(bw,x0+b.sz),by=min(bh,y0+b.sz);
        if(ax>=bx||ay>=by)continue;
        drn.push_back({ax,ay,bx,by});
        for(int yy=ay;yy<by;yy++){
            const UINT32*s=&b.px[(yy-y0)*b.sz+(ax-x0)];UINT32*d=bbits+yy*bw+ax;
            for(int xx=ax;xx<bx;xx++,s++,d++){
                UINT32 sp=*s,a=sp>>24;
                if(!a)continue;
                if(a==255){*d=sp;continue;}
                UINT32 dp=*d,ia=255-a;
                UINT32 rb=((dp&0xFF00FF)*ia+0x800080)>>8&0xFF00FF,ag=((dp>>8&0xFF00FF)*ia+0x800080)&0xFF00FF00;
                *d=sp+(rb|ag);
            }
        }
    }
    RECT wr;GetWindowRect(hw,&wr);
    POINT pp={wr.left-(int)(M*sc),wr.top-(int)(M*sc)},z0={0,0};SIZE sz={bw,bh};
    BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    UpdateLayeredWindow(hb,0,&pp,&sz,bdc,&z0,0,&bf,ULW_ALPHA);
}
void mkbub(){
    bw=(int)((WW+2*M)*sc);bh=(int)((WH+2*M)*sc);
    mkbus();
    BITMAPINFO bi={};bi.bmiHeader.biSize=sizeof(bi.bmiHeader);bi.bmiHeader.biWidth=bw;bi.bmiHeader.biHeight=-bh;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    bdc=CreateCompatibleDC(0);
    void*pb;
    bbm=CreateDIBSection(0,&bi,DIB_RGB_COLORS,&pb,0,0);bbits=(UINT32*)pb;
    memset(bbits,0,bw*bh*4);
    SelectObject(bdc,bbm);
    hb=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"cdmbub",L"",WS_POPUP,0,0,bw,bh,hw,0,GetModuleHandleW(0),0);
    t00=GetTickCount();
    bub();
    ShowWindow(hb,SW_SHOWNOACTIVATE);
    SetTimer(hw,1,50,0);
}

wstring furl(const wstring&p){
    wchar_t sp[MAX_PATH*2];
    wstring q=p;
    if(GetShortPathNameW(p.c_str(),sp,MAX_PATH*2))q=sp;
    string u="file:///";
    for(unsigned char c:u8(q)){
        if(c=='\\')u+='/';
        else if(isalnum(c)||strchr("/:._-~",c))u+=c;
        else{char b[4];sprintf(b,"%%%02X",c);u+=b;}
    }
    return w(u);
}

void mkwv(){
    typedef HRESULT(WINAPI*CF)(PCWSTR,PCWSTR,ICoreWebView2EnvironmentOptions*,ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*);
    wstring dl=tdir+L"WebView2Loader.dll";
    dump(12,dl,false);
    dump(10,tdir+L"app.html",true);
    SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",L"--autoplay-policy=no-user-gesture-required");
    HMODULE m=LoadLibraryW(dl.c_str());
    CF cf=m?(CF)GetProcAddress(m,"CreateCoreWebView2EnvironmentWithOptions"):0;
    HRESULT r=cf?cf(0,(tdir+(shp.empty()?L"wv":L"wvt")).c_str(),0,new H<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler,HRESULT,ICoreWebView2Environment*>([](HRESULT e,ICoreWebView2Environment*env)->HRESULT{
        if(FAILED(e)||!env){MessageBoxW(hw,L"не получилось запустить WebView2",L"ошибка",MB_ICONERROR);return S_OK;}
        env->CreateCoreWebView2Controller(hw,new H<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler,HRESULT,ICoreWebView2Controller*>([](HRESULT e,ICoreWebView2Controller*c)->HRESULT{
            if(FAILED(e)||!c){MessageBoxW(hw,L"не получилось создать окно WebView2",L"ошибка",MB_ICONERROR);return S_OK;}
            ctl=c;ctl->AddRef();
            ctl->get_CoreWebView2(&wv);
            ICoreWebView2Settings*st;
            if(SUCCEEDED(wv->get_Settings(&st))){
                st->put_AreDefaultContextMenusEnabled(FALSE);
                st->put_AreDevToolsEnabled(FALSE);
                st->put_IsZoomControlEnabled(FALSE);
                st->put_IsStatusBarEnabled(FALSE);
                st->Release();
            }
            RECT rc;GetClientRect(hw,&rc);ctl->put_Bounds(rc);
            EventRegistrationToken tk;
            wv->add_WebMessageReceived(new H<ICoreWebView2WebMessageReceivedEventHandler,ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*>([](ICoreWebView2*,ICoreWebView2WebMessageReceivedEventArgs*a)->HRESULT{
                LPWSTR s=0;
                if(SUCCEEDED(a->get_WebMessageAsJson(&s))&&s){PostMessageW(hw,WM_JS,0,(LPARAM)new string(u8(s)));CoTaskMemFree(s);}
                return S_OK;}),&tk);
            wv->add_NavigationStarting(new H<ICoreWebView2NavigationStartingEventHandler,ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*>([](ICoreWebView2*,ICoreWebView2NavigationStartingEventArgs*a)->HRESULT{
                LPWSTR u=0;a->get_Uri(&u);
                if(u){if(wcsncmp(u,L"file:",5))a->put_Cancel(TRUE);else rdy=false;CoTaskMemFree(u);}
                return S_OK;}),&tk);
            wv->add_ProcessFailed(new H<ICoreWebView2ProcessFailedEventHandler,ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*>([](ICoreWebView2*,ICoreWebView2ProcessFailedEventArgs*a)->HRESULT{
                COREWEBVIEW2_PROCESS_FAILED_KIND k;a->get_ProcessFailedKind(&k);lg(L"сбой WebView2: "+to_wstring((int)k));return S_OK;}),&tk);
            wv->add_NavigationCompleted(new H<ICoreWebView2NavigationCompletedEventHandler,ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs*>([](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs*a)->HRESULT{
                BOOL ok;a->get_IsSuccess(&ok);if(!ok){COREWEBVIEW2_WEB_ERROR_STATUS e;a->get_WebErrorStatus(&e);lg(L"страница не загрузилась: "+to_wstring((int)e));}return S_OK;}),&tk);
            wv->Navigate(furl(tdir+L"app.html").c_str());
            ctl->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
            return S_OK;}));
        return S_OK;})):E_FAIL;
    if(FAILED(r))MessageBoxW(hw,L"не найден WebView2 Runtime. его можно поставить с сайта microsoft (Evergreen Runtime)",L"ошибка",MB_ICONERROR);
}

LRESULT CALLBACK wp(HWND h,UINT msg,WPARAM wa,LPARAM la){
    switch(msg){
    case WM_CREATE:
        hw=h;
        bubi=ld(11);
        load();
        tok=rtok();
        {vector<string> ids;for(auto&c:chs)ids.push_back(c.id);
        if(!tok.empty())thread(res,ids,true,tok).detach();
        else lg(L"положи токен в файл token.txt рядом с программой");}
        return 0;
    case WM_TIMER:
        if(wa==2&&wv){
            KillTimer(h,2);
            {Bitmap bb(bw,bh,bw*4,PixelFormat32bppPARGB,(BYTE*)bbits);CLSID png;CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}",&png);bb.Save((shp+L".bub.png").c_str(),&png,0);}
            IStream*st=0;
            if(SUCCEEDED(SHCreateStreamOnFileEx(shp.c_str(),STGM_CREATE|STGM_WRITE,FILE_ATTRIBUTE_NORMAL,TRUE,0,&st)))
                wv->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG,st,new H1<ICoreWebView2CapturePreviewCompletedHandler>([st](HRESULT)->HRESULT{st->Release();PostMessageW(hw,WM_CLOSE,0,0);return S_OK;}));
            return 0;
        }
        bub();return 0;
    case WM_MOVE:bub();if(ctl)ctl->NotifyParentWindowPositionChanged();break;
    case WM_SIZE:if(ctl){RECT rc;GetClientRect(h,&rc);ctl->put_Bounds(rc);}if(ctl)ctl->put_IsVisible(wa!=SIZE_MINIMIZED);break;
    case WM_SETFOCUS:if(ctl)ctl->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);return 0;
    case WM_ERASEBKGND:{RECT rc;GetClientRect(h,&rc);FillRect((HDC)wa,&rc,(HBRUSH)GetStockObject(BLACK_BRUSH));return 1;}
    case WM_DRG:
        ReleaseCapture();
        SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0);
        return 0;
    case WM_JS:{
        string*s=(string*)la;
        onjs(*s);delete s;
        return 0;
    }
    case WM_LOG:{
        auto*s=(pair<wstring,wstring>*)la;
        lines.push_back(*s);
        if(!shp.empty()){FILE*f=_wfopen((shp+L".log").c_str(),L"ab");if(f){string q=u8(s->first+L" "+s->second+L"\n");fwrite(q.data(),1,q.size(),f);fclose(f);}}
        if(lines.size()>3000)lines.erase(lines.begin(),lines.begin()+500);
        snd("{\"t\":\"log\",\"a\":"+je(s->first)+",\"b\":"+je(s->second)+"}");
        delete s;
        return 0;
    }
    case WM_ME:
        mest=(int)wa;
        if(la){me=*(wstring*)la;delete (wstring*)la;}
        rf();return 0;
    case WM_RES:{
        Rs*r=(Rs*)la;
        for(auto&c:chs)if(c.id==r->id){c.st=r->st;c.nm=r->nm;if(r->st==2)c.on=false;}
        delete r;rf();return 0;
    }
    case WM_CNTC:{
        Cc*c=(Cc*)la;
        for(auto&x:chs)if(x.id==c->id)x.cnt=c->n;
        delete c;rf();return 0;
    }
    case WM_PRG:{
        Pg*p=(Pg*)la;pg=*p;delete p;rf();return 0;
    }
    case WM_DONE:
        run=false;rf();return 0;
    case WM_CLOSE:
        stopf=true;
        KillTimer(h,1);
        if(hb)DestroyWindow(hb);hb=0;
        if(ctl){ctl->Close();ctl->Release();ctl=0;wv=0;}
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h,msg,wa,la);
}

int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR,int sh){
    CoInitializeEx(0,COINIT_APARTMENTTHREADED);
    GdiplusStartupInput gi;ULONG_PTR gt0;
    GdiplusStartup(&gt0,&gi,0);
    wchar_t p[MAX_PATH];
    GetModuleFileNameW(0,p,MAX_PATH);
    dir=p;
    dir=dir.substr(0,dir.find_last_of(L"\\/")+1);
    {int ac;LPWSTR*av=CommandLineToArgvW(GetCommandLineW(),&ac);if(ac>2&&!wcscmp(av[1],L"--shot"))shp=av[2];LocalFree(av);}
    GetTempPathW(MAX_PATH,p);
    tdir=wstring(p)+L"dmck\\";
    CreateDirectoryW(tdir.c_str(),0);
    HDC sd=GetDC(0);sc=GetDeviceCaps(sd,LOGPIXELSX)/96.f;ReleaseDC(0,sd);
    WNDCLASSW wc={};
    wc.style=CS_DROPSHADOW;
    wc.lpfnWndProc=wp;
    wc.hInstance=hi;
    wc.hCursor=LoadCursor(0,IDC_ARROW);
    wc.lpszClassName=L"cleardm";
    wc.hIcon=LoadIconW(hi,MAKEINTRESOURCEW(100));
    RegisterClassW(&wc);
    WNDCLASSW wb={};wb.lpfnWndProc=DefWindowProcW;wb.hInstance=hi;wb.lpszClassName=L"cdmbub";RegisterClassW(&wb);
    int ww=(int)(WW*sc),wh=(int)(WH*sc);
    int x=(GetSystemMetrics(SM_CXSCREEN)-ww)/2,y=(GetSystemMetrics(SM_CYSCREEN)-wh)/2;
    HWND h=CreateWindowExW(WS_EX_APPWINDOW,L"cleardm",L"dm confession killer",WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN,x,max(0,y),ww,wh,0,0,hi,0);
    ShowWindow(h,sh);
    UpdateWindow(h);
    mkwv();
    mkbub();
    MSG m;
    while(GetMessageW(&m,0,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    GdiplusShutdown(gt0);
    return 0;
}
