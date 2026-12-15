#include "net/minecraft/src/SoundManager.h"
#include <cstdlib>
#include <iostream>

// Isolate the genuine silent backend: a call to register an asset would
// allocate metadata in production, and is deliberately forbidden here.
Random::Random() : seed(0) {}
SoundPool::SoundPool() : numberOfSoundPoolEntries(0),motionX(false) {}
SoundPool::~SoundPool() = default;
SoundPoolEntry* SoundPool::addSound(const jstring&,const std::string&) { std::abort(); }

int main() {
    SoundManager manager;
    manager.loadSoundSettings(nullptr);
    manager.addSound("s","no-file");manager.addStreaming("s","no-file");manager.addMusic("s","no-file");
    manager.playSound("s",0,0,0,1,1);manager.playSoundFX("s",1,1);
    manager.playStreaming("s",0,0,0,1,1);manager.setListenerPosition(nullptr,0);
    manager.onSoundOptionsChanged();manager.triggerMusicNow();
    if(manager.playMusicFileNow("no-file"))std::abort();
    manager.closeMinecraft();
    std::cout<<"Retro PC silent sound backend: PASS (no asset registration or device)\n";
}
