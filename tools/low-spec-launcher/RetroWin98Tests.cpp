#include "pc/win32/RetroAnsiIo.h"
#include "pc/win32/RetroMemoryWin.h"
#include "java/File.h"
#include <cstdlib>
#include <iostream>
#include <memory>

void check(bool ok){if(!ok)std::abort();}
using namespace retroWinMemory;
BOOL WINAPI mem64(MemoryStatus64* m){m->totalPhys=2ULL<<30;return 1;}
BOOL WINAPI memBad(MemoryStatus64*){return 0;}
BOOL WINAPI procFull(HANDLE,ProcessCounters* p,DWORD n){if(n!=sizeof(*p))return 0;p->workingSet=100;p->privateUsage=90;return 1;}
BOOL WINAPI procOld(HANDLE,ProcessCounters* p,DWORD n){if(n!=sizeof(*p)-sizeof(p->privateUsage))return 0;p->workingSet=80;return 1;}
int main(){
    check(retroAnsi::canonical("C:\\")=="C:\\" && retroAnsi::parent("C:\\file")=="C:\\");
    check(retroAnsi::executableDirectory()=="C:\\Game");
    check(!retroAnsi::validPath("") && !retroAnsi::validPath("C:bad") && !retroAnsi::validPath("foo?") && !retroAnsi::validPath(std::string("a\0b",3)));
    check(!retroAnsi::validPath("mundo\xc3\xa9") && !retroAnsi::validPath(std::string(260,'a')));
    std::unique_ptr<File> dir(File::open("C:\\Game\\world\\region"));
    check(dir->mkdirs() && dir->isDirectory());
    std::unique_ptr<File> file(File::open(*dir,"r.0.0.mcr"));
    check(file->createNewFile() && !file->createNewFile() && file->isFile());
    mockretro::nodes[file->toString()].bytes=0xffffffffULL;
    check(file->length()==0xffffffffULL && file->lastModified()==1000);
    mockretro::nodes[file->toString()].bytes=0x100000001ULL;
    check(file->length()==0x100000001ULL);
    mockretro::sizeFails=true;check(retroAnsi::fileSize(file->toString())==-1);mockretro::sizeFails=false;
    mockretro::fileTimeFails=true;check(file->lastModified()==0);mockretro::fileTimeFails=false;
    check(mockretro::opened==mockretro::closed);
    auto list=dir->listFiles();check(list.size()==1 && list[0]->getName()=="r.0.0.mcr");
    std::unique_ptr<File> dest(File::open(*dir,"level.dat"));
    check(dest->createNewFile());
    check(!file->renameTo(*dest) && file->exists() && dest->exists());
    check(dest->remove() && file->renameTo(*dest) && !file->exists() && dest->exists());
    mockretro::listFails=true;check(dir->listFiles().empty());mockretro::listFails=false;
    mockretro::nodes[dir->toString()+"\\bad\xff"]={false,0};
    check(dir->listFiles().empty()); // no partial list can be mistaken for a successful traversal.
    check(totalPhysicalWith(nullptr)==64ULL*1024*1024 && totalPhysicalWith(memBad)==64ULL*1024*1024 && totalPhysicalWith(mem64)==2ULL<<30);
    auto x=processWith(nullptr);check(x.workingSet==-1 && x.privateBytes==-1);
    x=processWith(procFull);check(x.workingSet==100 && x.privateBytes==90);
    x=processWith(procOld);check(x.workingSet==80 && x.privateBytes==-1);
    check(!loadSystemFunction<ProcessInfoFn>("psapi.dll","GetProcessMemoryInfo") && mockretro::freeLib==1);
    mockretro::exportFunction=reinterpret_cast<FARPROC>(procOld);
    check(loadSystemFunction<ProcessInfoFn>("psapi.dll","GetProcessMemoryInfo")==procOld);
    check(mockretro::loadedPath=="C:\\WINDOWS\\SYSTEM\\psapi.dll" && mockretro::requestedExport=="GetProcessMemoryInfo");
    mockretro::dllAvailable=false;check(!loadSystemFunction<ProcessInfoFn>("d3d9.dll","Direct3DCreate9"));
    std::cout<<"Win98 ANSI I/O, file handles, optional runtime calls: PASS\n";
}
