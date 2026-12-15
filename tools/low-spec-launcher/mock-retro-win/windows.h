#pragma once
// Portable test double. Deliberately exposes only the Win9x-era calls used
// by the retro I/O code, with synthetic in-memory filesystem and DLL exports.
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
using DWORD=std::uint32_t;
using UINT=unsigned;
using BOOL=int;
using SIZE_T=std::uint32_t;
using HANDLE=void*;
using HMODULE=void*;
using FARPROC=void(*)();
#define WINAPI
constexpr DWORD MAX_PATH=260, INVALID_FILE_ATTRIBUTES=0xffffffffU, INVALID_FILE_SIZE=0xffffffffU;
constexpr DWORD GENERIC_READ=0x80000000U, GENERIC_WRITE=0x40000000U, FILE_SHARE_READ=1, CREATE_NEW=1,
OPEN_EXISTING=3, FILE_ATTRIBUTE_DIRECTORY=0x10, FILE_ATTRIBUTE_NORMAL=0x80, NO_ERROR=0, ERROR_FILE_NOT_FOUND=2, ERROR_NO_MORE_FILES=18;
inline HANDLE const INVALID_HANDLE_VALUE=reinterpret_cast<HANDLE>(-1);
struct FILETIME{DWORD dwLowDateTime,dwHighDateTime;};
struct WIN32_FIND_DATAA { DWORD dwFileAttributes;char cFileName[MAX_PATH]; };
struct MEMORYSTATUS { DWORD dwLength,dwMemoryLoad,dwTotalPhys,dwAvailPhys,dwTotalPageFile,dwAvailPageFile,dwTotalVirtual,dwAvailVirtual; };
namespace mockretro {
struct Node { bool directory;std::uint64_t bytes;std::uint64_t time=116444736010000000ULL; };
inline std::map<std::string,Node> nodes{{"C:\\",{true,0}},{"C:\\Game",{true,0}}};
inline DWORD lastError=0;
inline unsigned opened=0,closed=0,freeLib=0;
inline bool fileTimeFails=false,sizeFails=false,listFails=false;
inline bool dllAvailable=true;
inline FARPROC exportFunction=nullptr;
inline std::string loadedPath,requestedExport;
inline std::string moduleName="C:\\Game\\OptiCraft.exe";
inline std::string norm(std::string p) {
    std::replace(p.begin(),p.end(),'/','\\');
    if(p.size()<2 || p[1]!=':') p="C:\\Game\\"+p;
    while(p.size()>3 && p.back()=='\\')p.pop_back();
    return p;
}
struct FileHandle {std::string path;};
struct FindHandle {std::vector<std::pair<std::string,bool>> items;std::size_t pos=0;};
inline void item(FindHandle* h,WIN32_FIND_DATAA* out) {
    const auto& p=h->items[h->pos];out->dwFileAttributes=p.second?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL;
    std::strcpy(out->cFileName,p.first.c_str());
}
}
inline DWORD GetFullPathNameA(const char* p,DWORD max,char* out,char**) {
    auto s=mockretro::norm(p);if(s.size()>=max)return static_cast<DWORD>(s.size()+1);
    std::strcpy(out,s.c_str());return static_cast<DWORD>(s.size());
}
inline DWORD GetModuleFileNameA(HMODULE,char* out,DWORD max) {
    auto& s=mockretro::moduleName;if(s.size()>=max)return max;
    std::strcpy(out,s.c_str());return static_cast<DWORD>(s.size());
}
inline DWORD GetFileAttributesA(const char* p) {
    auto i=mockretro::nodes.find(mockretro::norm(p));return i==mockretro::nodes.end()?INVALID_FILE_ATTRIBUTES:i->second.directory?FILE_ATTRIBUTE_DIRECTORY:FILE_ATTRIBUTE_NORMAL;
}
inline BOOL CreateDirectoryA(const char* p,void*) { return mockretro::nodes.emplace(mockretro::norm(p),mockretro::Node{true,0}).second; }
inline BOOL RemoveDirectoryA(const char* p) {
    auto key=mockretro::norm(p);for(auto& x:mockretro::nodes)if(x.first.rfind(key+"\\",0)==0)return 0;
    return mockretro::nodes.erase(key)!=0;
}
inline BOOL DeleteFileA(const char* p) { return mockretro::nodes.erase(mockretro::norm(p))!=0; }
inline BOOL MoveFileA(const char* p,const char* q) {
    auto from=mockretro::nodes.find(mockretro::norm(p));auto dest=mockretro::norm(q);
    if(from==mockretro::nodes.end() || mockretro::nodes.count(dest))return 0;
    mockretro::nodes.emplace(dest,from->second);mockretro::nodes.erase(from);return 1;
}
inline HANDLE CreateFileA(const char* p,DWORD,DWORD,void*,DWORD mode,DWORD,HANDLE) {
    auto key=mockretro::norm(p);
    if(mode==CREATE_NEW && !mockretro::nodes.emplace(key,mockretro::Node{false,0}).second) return INVALID_HANDLE_VALUE;
    if(!mockretro::nodes.count(key))return INVALID_HANDLE_VALUE;
    ++mockretro::opened;return new mockretro::FileHandle{key};
}
inline BOOL CloseHandle(HANDLE h) { delete static_cast<mockretro::FileHandle*>(h);++mockretro::closed;return 1; }
inline void SetLastError(DWORD e){mockretro::lastError=e;}
inline DWORD GetLastError(){return mockretro::lastError;}
inline DWORD GetFileSize(HANDLE h,DWORD* high) {
    if(mockretro::sizeFails) {SetLastError(5);return INVALID_FILE_SIZE;}
    auto bytes=mockretro::nodes[static_cast<mockretro::FileHandle*>(h)->path].bytes;
    *high=static_cast<DWORD>(bytes>>32);return static_cast<DWORD>(bytes);
}
inline BOOL GetFileTime(HANDLE h,FILETIME*,FILETIME*,FILETIME* out) {
    if(mockretro::fileTimeFails)return 0;
    auto t=mockretro::nodes[static_cast<mockretro::FileHandle*>(h)->path].time;
    out->dwHighDateTime=static_cast<DWORD>(t>>32);out->dwLowDateTime=static_cast<DWORD>(t);return 1;
}
inline HANDLE FindFirstFileA(const char* p,WIN32_FIND_DATAA* out) {
    std::string prefix(p);prefix.pop_back();auto h=new mockretro::FindHandle;
    h->items.emplace_back(".",true);h->items.emplace_back("..",true);
    for(auto& x:mockretro::nodes)if(x.first.rfind(prefix,0)==0) {
        auto rest=x.first.substr(prefix.size());if(!rest.empty() && rest.find('\\')==std::string::npos)h->items.emplace_back(rest,x.second.directory);
    }
    mockretro::item(h,out);return h;
}
inline BOOL FindNextFileA(HANDLE handle,WIN32_FIND_DATAA* out) {
    auto h=static_cast<mockretro::FindHandle*>(handle);
    if(++h->pos>=h->items.size()) {SetLastError(mockretro::listFails?5:ERROR_NO_MORE_FILES);return 0;}
    mockretro::item(h,out);return 1;
}
inline BOOL FindClose(HANDLE h){delete static_cast<mockretro::FindHandle*>(h);return 1;}
inline void GlobalMemoryStatus(MEMORYSTATUS* m){m->dwTotalPhys=64U*1024*1024;}
inline HMODULE GetModuleHandleA(const char*){return reinterpret_cast<HMODULE>(1);}
inline UINT GetSystemDirectoryA(char* out,UINT max){const char* p="C:\\WINDOWS\\SYSTEM";if(std::strlen(p)>=max)return max;std::strcpy(out,p);return std::strlen(p);}
inline HMODULE LoadLibraryA(const char* p){mockretro::loadedPath=p;return mockretro::dllAvailable?reinterpret_cast<HMODULE>(1):nullptr;}
inline FARPROC GetProcAddress(HMODULE,const char* name){mockretro::requestedExport=name;return mockretro::exportFunction;}
inline BOOL FreeLibrary(HMODULE){++mockretro::freeLib;return 1;}
inline HANDLE GetCurrentProcess(){return reinterpret_cast<HANDLE>(2);}
