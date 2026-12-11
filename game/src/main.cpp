#include <wv/app/EntryPoint.h>

#include <ScuffedMinecraftSetup.h>

WillowVox::IAppSetup* WillowVox::GetAppSetup()
{
    return new ScuffedMinecraft::ScuffedMinecraftSetup();
}