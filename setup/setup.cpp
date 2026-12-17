#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shlwapi.h>
#include <commctrl.h>
#include <urlmon.h>
#include <string>
using namespace std;

const wchar_t*NM=L"dm confession killer";
wstring rk=L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\dmck";
bool tst=false;
wstring tdsk,tstart;

bool res(int id,void*&p,DWORD&n){
    HRSRC r=FindResourceW(0,MAKEINTRESOURCEW(id),MAKEINTRESOURCEW(10));
    if(!r)return false;
    n=SizeofResource(0,r);p=LockResource(LoadResource(0,r));
    return p!=0;
}
bool put(int id,const wstring&to){
    void*p;DWORD n;
    if(!res(id,p,n))return false;
    HANDLE f=CreateFileW(to.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD w=0;BOOL ok=WriteFile(f,p,n,&w,0);
    CloseHandle(f);
    return ok&&w==n;
}
bool ex(const wstring&p){return GetFileAttributesW(p.c_str())!=INVALID_FILE_ATTRIBUTES;}
wstring kf(REFKNOWNFOLDERID id){
    PWSTR s=0;wstring r;
    if(SUCCEEDED(SHGetKnownFolderPath(id,0,0,&s))){r=s;CoTaskMemFree(s);}
    return r;
}
void lnk(const wstring&at,const wstring&target,const wstring&wd,const wstring&icon){
    IShellLinkW*l;
    if(FAILED(CoCreateInstance(CLSID_ShellLink,0,CLSCTX_INPROC_SERVER,IID_IShellLinkW,(void**)&l)))return;
    l->SetPath(target.c_str());l->SetWorkingDirectory(wd.c_str());
    if(!icon.empty())l->SetIconLocation(icon.c_str(),0);
    IPersistFile*pf;
    if(SUCCEEDED(l->QueryInterface(IID_IPersistFile,(void**)&pf))){pf->Save(at.c_str(),TRUE);pf->Release();}
    l->Release();
}
wstring rs(HKEY h,const wstring&k,const wchar_t*v){
    wchar_t b[512];DWORD n=sizeof b;
    if(RegGetValueW(h,k.c_str(),v,RRF_RT_REG_SZ,0,b,&n)==ERROR_SUCCESS)return b;
    return L"";
}
bool hasWv(){
    const wchar_t*g=L"\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
    wstring a=rs(HKEY_LOCAL_MACHINE,wstring(L"SOFTWARE\\WOW6432Node")+g,L"pv"),b=rs(HKEY_LOCAL_MACHINE,wstring(L"SOFTWARE")+g,L"pv"),c=rs(HKEY_CURRENT_USER,wstring(L"Software")+g,L"pv");
    for(auto&x:{a,b,c})if(!x.empty()&&x!=L"0.0.0.0")return true;
    return false;
}
int td(const wstring&main,const wstring&txt,const TASKDIALOG_BUTTON*bt,int nb,const wchar_t*chk,BOOL*cv,PCWSTR icon=TD_INFORMATION_ICON){
    TASKDIALOGCONFIG c={sizeof c};
    c.hInstance=GetModuleHandleW(0);
    c.dwFlags=TDF_ALLOW_DIALOG_CANCELLATION|TDF_POSITION_RELATIVE_TO_WINDOW|(cv&&*cv?TDF_VERIFICATION_FLAG_CHECKED:0);
    c.pszWindowTitle=NM;c.pszMainIcon=icon;
    c.pszMainInstruction=main.c_str();c.pszContent=txt.c_str();
    c.pButtons=bt;c.cButtons=nb;c.dwCommonButtons=TDCBF_CANCEL_BUTTON;
    c.pszVerificationText=chk;
    int b=0;TaskDialogIndirect(&c,&b,0,cv);
    return b;
}
wstring pick(const wstring&cur){
    IFileOpenDialog*d;wstring r=cur;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,0,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&d))))return r;
    DWORD o;d->GetOptions(&o);d->SetOptions(o|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
    d->SetTitle(L"куда накатить софт");
    if(SUCCEEDED(d->Show(0))){
        IShellItem*it;
        if(SUCCEEDED(d->GetResult(&it))){PWSTR s;if(SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH,&s))){r=wstring(s)+L"\\"+NM;CoTaskMemFree(s);}it->Release();}
    }
    d->Release();
    return r;
}
bool getwv(){
    wchar_t t[MAX_PATH];GetTempPathW(MAX_PATH,t);
    wstring f=wstring(t)+L"MicrosoftEdgeWebview2Setup.exe";
    HCURSOR oc=SetCursor(LoadCursor(0,IDC_WAIT));
    HRESULT h=URLDownloadToFileW(0,L"https://go.microsoft.com/fwlink/p/?LinkId=2124703",f.c_str(),0,0);
    SetCursor(oc);
    if(FAILED(h))return false;
    SHELLEXECUTEINFOW se={sizeof se};
    se.fMask=SEE_MASK_NOCLOSEPROCESS;se.lpFile=f.c_str();se.lpParameters=L"/silent /install";se.nShow=SW_HIDE;
    if(!ShellExecuteExW(&se)||!se.hProcess)return false;
    WaitForSingleObject(se.hProcess,INFINITE);
    DWORD ec=1;GetExitCodeProcess(se.hProcess,&ec);CloseHandle(se.hProcess);
    DeleteFileW(f.c_str());
    return hasWv()||ec==0;
}

int inst(wstring d,bool desk){
    if(d.back()!=L'\\')d+=L"\\";
    SHCreateDirectoryExW(0,d.c_str(),0);
    if(!ex(d))return 1;
    if(!put(1,d+L"clear-dm.exe"))return 2;
    put(2,d+L"инструкция.txt");
    if(!ex(d+L"token.txt")){HANDLE f=CreateFileW((d+L"token.txt").c_str(),GENERIC_WRITE,0,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);}
    wchar_t me[MAX_PATH];GetModuleFileNameW(0,me,MAX_PATH);
    if(_wcsicmp(me,(d+L"uninstall.exe").c_str()))CopyFileW(me,(d+L"uninstall.exe").c_str(),FALSE);
    wstring sm=(tst?tstart:kf(FOLDERID_Programs))+L"\\"+NM;
    SHCreateDirectoryExW(0,sm.c_str(),0);
    wstring exe=d+L"clear-dm.exe";
    lnk(sm+L"\\"+NM+L".lnk",exe,d,exe);
    lnk(sm+L"\\инструкция.lnk",d+L"инструкция.txt",d,L"");
    lnk(sm+L"\\token.txt.lnk",d+L"token.txt",d,L"");
    lnk(sm+L"\\удалить "+NM+L".lnk",d+L"uninstall.exe",d,L"");
    if(desk)lnk((tst?tdsk:kf(FOLDERID_Desktop))+L"\\"+NM+L".lnk",exe,d,exe);
    HKEY k;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,rk.c_str(),0,0,0,KEY_WRITE,0,&k,0)==ERROR_SUCCESS){
        auto sz=[&](const wchar_t*n,const wstring&v){RegSetValueExW(k,n,0,REG_SZ,(const BYTE*)v.c_str(),(DWORD)(v.size()+1)*2);};
        auto dw=[&](const wchar_t*n,DWORD v){RegSetValueExW(k,n,0,REG_DWORD,(const BYTE*)&v,4);};
        sz(L"DisplayName",NM);sz(L"DisplayIcon",exe);sz(L"Publisher",L"truejesusxd");sz(L"DisplayVersion",L"1.2");
        sz(L"InstallLocation",d);sz(L"UninstallString",L"\""+d+L"uninstall.exe\" /uninstall");
        sz(L"DesktopLink",desk?L"1":L"0");
        dw(L"NoModify",1);dw(L"NoRepair",1);dw(L"EstimatedSize",3600);
        RegCloseKey(k);
    }
    return 0;
}

void rmtree(const wstring&p){
    wstring z=p+L'\0';
    SHFILEOPSTRUCTW op={};op.wFunc=FO_DELETE;op.pFrom=z.c_str();op.fFlags=FOF_ALLOWUNDO|FOF_NOCONFIRMATION|FOF_SILENT|FOF_NOERRORUI;
    SHFileOperationW(&op);
}
int un(bool ask){
    wstring d=rs(HKEY_CURRENT_USER,rk,L"InstallLocation");
    if(d.empty()){wchar_t me[MAX_PATH];GetModuleFileNameW(0,me,MAX_PATH);d=me;d=d.substr(0,d.find_last_of(L'\\')+1);}
    BOOL all=TRUE;
    if(ask){
        TASKDIALOG_BUTTON b[]={{200,L"Удалить"}};
        if(td(wstring(L"внатуре удалить ")+NM+L"?",L"папка: "+d,b,1,L"удалить ещё token.txt, настройки и историю чатов (в корзину)",&all,TD_WARNING_ICON)!=200)return 1;
    }
    for(int i=0;i<20&&!DeleteFileW((d+L"clear-dm.exe").c_str())&&ex(d+L"clear-dm.exe");i++){
        if(ask&&i==0&&MessageBoxW(0,L"программа сейчас открыта. закрой её и нажми ОК",NM,MB_OKCANCEL|MB_ICONWARNING)!=IDOK)return 1;
        Sleep(500);
    }
    DeleteFileW((d+L"инструкция.txt").c_str());
    if(all){rmtree(d+L"token.txt");rmtree(d+L"settings.txt");rmtree(d+L"история");rmtree(d+L"бекап");}
    rmtree((tst?tstart:kf(FOLDERID_Programs))+L"\\"+NM);
    DeleteFileW(((tst?tdsk:kf(FOLDERID_Desktop))+L"\\"+NM+L".lnk").c_str());
    RegDeleteTreeW(HKEY_CURRENT_USER,rk.c_str());
    wstring cmd=L"/c ping -n 3 127.0.0.1 >nul & del /f /q \""+d+L"uninstall.exe\" & rmdir \""+d.substr(0,d.size()-1)+L"\"";
    wchar_t sys[MAX_PATH];GetSystemDirectoryW(sys,MAX_PATH);
    ShellExecuteW(0,0,(wstring(sys)+L"\\cmd.exe").c_str(),cmd.c_str(),0,SW_HIDE);
    if(ask)MessageBoxW(0,all?L"удалено полностью":L"программа удалена. token.txt, настройки и история остались в папке",NM,MB_ICONINFORMATION);
    return 0;
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
    CoInitializeEx(0,COINIT_APARTMENTTHREADED);
    int ac;LPWSTR*av=CommandLineToArgvW(GetCommandLineW(),&ac);
    if(ac>2&&!wcscmp(av[1],L"/T")){
        tst=true;rk+=L"_test";wstring d=av[2];
        tdsk=d+L"_desk";tstart=d+L"_start";SHCreateDirectoryExW(0,tdsk.c_str(),0);SHCreateDirectoryExW(0,tstart.c_str(),0);
        if(ac>3&&!wcscmp(av[3],L"/uninstall"))return un(false);
        return inst(d,true);
    }
    if(ac>1&&!wcscmp(av[1],L"/uninstall"))return un(true);
    wstring d=kf(FOLDERID_LocalAppData)+L"\\Programs\\"+NM;
    wstring old=rs(HKEY_CURRENT_USER,rk,L"InstallLocation");
    if(!old.empty()){d=old;if(d.back()==L'\\')d.pop_back();}
    BOOL desk=TRUE;
    while(true){
        TASKDIALOG_BUTTON b[]={{100,L"Установить"},{101,L"Другая папка…"}};
        wstring tx=L"папка: "+d+L"\nвнутри: программа, инструкция, файл token.txt для токена, говна нет даже не ищите. если нет компонента Microsoft WebView2 - он скачается.";
        if(!old.empty())tx+=L"\nпрограмма уже стоит - обновление, token.txt и настройки не тронутся.";
        int r=td(wstring(L"установка dm-clear"),tx,b,2,L"ярлык на рабочем столе",&desk);
        if(r==101){d=pick(d);continue;}
        if(r!=100)return 1;
        break;
    }
    int e=inst(d,desk);
    if(e==2){MessageBoxW(0,L"не получилось записать clear-dm.exe. если программа открыта - закрой её и запусти установку ещё раз",NM,MB_ICONERROR);return 2;}
    if(e){MessageBoxW(0,L"не получилось создать папку. выбери другую",NM,MB_ICONERROR);return 1;}
    if(!hasWv()){
        if(MessageBoxW(0,L"для интерфейса нужен Microsoft WebView2 Runtime (его нет на этом компьютере).\nскачать с сайта microsoft и поставить? (~2 МБ загрузчик, дальше он докачает сам)",NM,MB_YESNO|MB_ICONQUESTION)==IDYES){
            if(!getwv())MessageBoxW(0,L"WebView2 поставить не получилось. скачай \"Evergreen Bootstrapper\" вручную: https://developer.microsoft.com/microsoft-edge/webview2/",NM,MB_ICONWARNING);
        }
    }
    if(d.back()!=L'\\')d+=L"\\";
    TASKDIALOG_BUTTON b[]={{300,L"Открыть инструкцию и token.txt"},{301,L"Запустить программу"},{302,L"В папку программы"}};
    int r=td(L"готово",L"установлено в: "+d+L"\n\nсначала вставь токен в token.txt (как его достать - в инструкции), потом запускай.",b,3,0,0);
    if(r==300){
        ShellExecuteW(0,L"open",(d+L"инструкция.txt").c_str(),0,d.c_str(),SW_SHOWNORMAL);
        ShellExecuteW(0,L"open",L"notepad.exe",(L"\""+d+L"token.txt\"").c_str(),d.c_str(),SW_SHOWNORMAL);
    }else if(r==301)ShellExecuteW(0,L"open",(d+L"clear-dm.exe").c_str(),0,d.c_str(),SW_SHOWNORMAL);
    else if(r==302)ShellExecuteW(0,L"explore",d.c_str(),0,0,SW_SHOWNORMAL);
    return 0;
}
