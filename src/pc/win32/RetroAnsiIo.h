#pragma once
// Win9x I/O subset. Intentionally restrict paths to ASCII so a UTF-8 world
// name is never silently interpreted as a different name in an ANSI code page.
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace retroAnsi {
inline bool validPath(const std::string& p) {
    if (p.empty() || p.size() >= MAX_PATH) return false;
    for (std::size_t i=0;i<p.size();++i) {
        const unsigned char c=p[i];
        if(c==':' && (i!=1 || p.size()<3 ||
            !((p[0]>='A' && p[0]<='Z') || (p[0]>='a' && p[0]<='z')) ||
            (p[2]!='\\' && p[2]!='/'))) return false;
        if (c < 32 || c > 126 || c=='*' || c=='?' || c=='<' || c=='>' || c=='|' || c=='"')
            return false;
    }
    return true;
}
inline bool separator(char c) { return c=='\\' || c=='/'; }
inline std::string parent(const std::string& p) {
    const auto i=p.find_last_of("/\\");
    if(i==std::string::npos) return {};
    if(i==2 && p.size()>=3 && p[1]==':') return p.substr(0,3);
    if(i==0) return p.substr(0,1);
    return p.substr(0,i);
}
inline std::string join(const std::string& p,const std::string& child) {
    if(p.empty()) return {};
    const auto i=child.find_first_not_of("/\\");
    if(i==std::string::npos) return p;
    return p+(separator(p.back())?"":"\\")+child.substr(i);
}
inline std::string canonical(const std::string& p) {
    if(!validPath(p)) return {};
    char output[MAX_PATH]{};
    const DWORD n=GetFullPathNameA(p.c_str(),MAX_PATH,output,nullptr);
    if(!n || n>=MAX_PATH) return {};
    std::string result(output,n);
    if(!validPath(result)) return {};
    // Keep C:\ as a drive root; C: instead would mean the drive's cwd.
    while(result.size()>3 && separator(result.back())) result.pop_back();
    return result;
}
inline std::string executableDirectory() {
    char path[MAX_PATH]{};
    const DWORD n=GetModuleFileNameA(nullptr,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return {};
    const std::string full(path,n);
    return validPath(full)?parent(full):std::string();
}
inline DWORD attributes(const std::string& path) {
    return validPath(path)?GetFileAttributesA(path.c_str()):INVALID_FILE_ATTRIBUTES;
}
inline bool exists(const std::string& path) { return attributes(path)!=INVALID_FILE_ATTRIBUTES; }
inline bool isDirectory(const std::string& path) {
    DWORD a=attributes(path);
    return a!=INVALID_FILE_ATTRIBUTES && (a&FILE_ATTRIBUTE_DIRECTORY)!=0;
}
inline bool isFile(const std::string& path) {
    DWORD a=attributes(path);
    return a!=INVALID_FILE_ATTRIBUTES && !(a&FILE_ATTRIBUTE_DIRECTORY);
}
inline bool makeDirectory(const std::string& path) {
    return validPath(path) && CreateDirectoryA(path.c_str(),nullptr)!=0;
}
inline bool mkdirs(const std::string& path) {
    std::string p=canonical(path);
    if(p.empty()) return false;
    std::vector<std::string> missing;
    while(!isDirectory(p)) {
        if(exists(p)) return false;
        missing.push_back(p);
        auto up=parent(p);
        if(up.empty() || up==p) return false;
        p=up;
    }
    for(auto it=missing.rbegin();it!=missing.rend();++it)
        if(!makeDirectory(*it) && !isDirectory(*it)) return false;
    return true;
}
inline bool createNewFile(const std::string& path) {
    if(!validPath(path)) return false;
    HANDLE h=CreateFileA(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return false;
    return CloseHandle(h)!=0;
}
inline bool remove(const std::string& path) {
    if(!validPath(path)) return false;
    return isDirectory(path)?RemoveDirectoryA(path.c_str())!=0:DeleteFileA(path.c_str())!=0;
}
inline bool rename(const std::string& from,const std::string& to) {
    // Win9x MoveFileA never replaces an existing file. Never delete a
    // destination to imitate replacement: a failed save must keep old data.
    return validPath(from) && validPath(to) && MoveFileA(from.c_str(),to.c_str())!=0;
}
inline std::int64_t fileSize(const std::string& path) {
    if(!isFile(path)) return -1;
    HANDLE h=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return -1;
    DWORD high=0;
    SetLastError(NO_ERROR);
    DWORD low=GetFileSize(h,&high);
    const bool ok=low!=INVALID_FILE_SIZE || GetLastError()==NO_ERROR;
    CloseHandle(h);
    const std::uint64_t bytes=(std::uint64_t(high)<<32)|low;
    if(!ok || bytes>0x7fffffffffffffffULL) return -1;
    return static_cast<std::int64_t>(bytes);
}
inline std::int64_t lastModified(const std::string& path) {
    if(!validPath(path)) return 0;
    HANDLE h=CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE) return 0;
    FILETIME time{};
    const bool ok=GetFileTime(h,nullptr,nullptr,&time)!=0;
    CloseHandle(h);
    if(!ok) return 0;
    const auto ms=((std::uint64_t(time.dwHighDateTime)<<32)|time.dwLowDateTime)/10000;
    constexpr std::uint64_t epoch=11644473600000ULL;
    return ms>=epoch?static_cast<std::int64_t>(ms-epoch):0;
}
struct Entry { std::string name; bool directory; };
inline bool list(const std::string& path,std::vector<Entry>& out) {
    out.clear();
    if(!isDirectory(path)) return false;
    const auto pattern=join(path,"*");
    if(pattern.size()>=MAX_PATH) return false;
    WIN32_FIND_DATAA item{};
    HANDLE h=FindFirstFileA(pattern.c_str(),&item);
    if(h==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
    bool ok=true;
    do {
        std::string child=item.cFileName;
        if(child=="." || child=="..") continue;
        if(!validPath(child) || !validPath(join(path,child))) { ok=false;break; }
        out.push_back({child,(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0});
    } while(FindNextFileA(h,&item));
    if(ok && GetLastError()!=ERROR_NO_MORE_FILES) ok=false;
    FindClose(h);
    if(!ok) out.clear(); // Never return a partial directory as a successful list.
    return ok;
}
}
