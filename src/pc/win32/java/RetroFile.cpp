#if defined(OPTICRAFT_RETRO_ANSI_IO)
#include "java/File.h"
#include "pc/win32/RetroAnsiIo.h"
#include <fstream>
#include <memory>

namespace {
class RetroFile final : public File {
public:
    explicit RetroFile(const jstring& p) { path=retroAnsi::canonical(p); }
    bool createNewFile() const override { return retroAnsi::createNewFile(path); }
    bool remove() const override { return retroAnsi::remove(path); }
    bool renameTo(const File& to) const override { return retroAnsi::rename(path,to.toString()); }
    bool exists() const override { return retroAnsi::exists(path); }
    bool isDirectory() const override { return retroAnsi::isDirectory(path); }
    bool isFile() const override { return retroAnsi::isFile(path); }
    long_t lastModified() const override { return retroAnsi::lastModified(path); }
    long_t length() const override { auto n=retroAnsi::fileSize(path);return n<0?0:n; }
    std::vector<std::unique_ptr<File>> listFiles() const override {
        std::vector<retroAnsi::Entry> entries;
        std::vector<std::unique_ptr<File>> files;
        if(retroAnsi::list(path,entries))
            for(const auto& item:entries) files.emplace_back(new RetroFile(retroAnsi::join(path,item.name)));
        return files;
    }
    File* getParentFile() const override {
        const auto up=retroAnsi::parent(path);
        return new RetroFile(up==static_cast<const std::string&>(path)?std::string():up);
    }
    bool mkdir() const override { return retroAnsi::makeDirectory(path); }
    std::istream* toStreamIn() const override {
        if(!retroAnsi::isFile(path)) return nullptr;
        auto stream=std::make_unique<std::ifstream>(path.c_str(),std::ios::binary);
        return *stream?stream.release():nullptr;
    }
    std::ostream* toStreamOut() const override {
        if(!retroAnsi::validPath(path)) return nullptr;
        auto stream=std::make_unique<std::ofstream>(path.c_str(),std::ios::binary);
        return *stream?stream.release():nullptr;
    }
};
}
File* File::open(const jstring& p) { return new RetroFile(p); }
File* File::open(const File& p,const jstring& child) { return new RetroFile(retroAnsi::join(p.toString(),child)); }
File* File::openResourceDirectory() { return new RetroFile(retroAnsi::join(retroAnsi::executableDirectory(),"assets")); }
// Portable install, no shell DLL/CSIDL_APPDATA needed on Win9x.
File* File::openWorkingDirectory(const jstring& name) { return new RetroFile(retroAnsi::join(retroAnsi::executableDirectory(),name)); }
#endif
