#include "platform/PlatformAuth.h"
#include "pc/DiscordRichPresence.h"
#include <cstdlib>
#include <iostream>

static void check(bool ok) { if(!ok) std::abort(); }
int main()
{
    check(!PlatformAuth::microsoftLoginSupported());
    PlatformAuth::HttpRequest request;
    request.url="https://example.invalid";
    request.body="not-a-real-token";
    PlatformAuth::HttpResponse response;
    response.status=200; response.body="stale";
    check(!PlatformAuth::httpsRequest(request,response));
    check(response.status==0 && response.body.empty() &&
          response.transportError!=PlatformAuth::TransportError::None &&
          response.transportDetail.find("disabled")!=std::string::npos);
    DiscordRichPresence::initialize();
    check(!DiscordRichPresence::isConfigured());
    DiscordRichPresence::setEnabled(true);
    DiscordRichPresence::setWorld("Test world",0);
    for(int i=0;i<1000;++i) DiscordRichPresence::tick();
    check(!DiscordRichPresence::isEnabled());
    DiscordRichPresence::clearWorld();
    DiscordRichPresence::shutdown();
    std::cout<<"Retro optional services: PASS (no TLS or Discord IPC)\n";
}
