// Entry point for the application
// This must be included in the main.cpp file of the project.
// CreateApp must be defined in the project.

#pragma once

#include <wv/Logger.h>
#include <wv/app/App.h>

extern WillowVox::IAppSetup* WillowVox::GetAppSetup();

int main(int argc, char** argv)
{
    WillowVox::Logger::Init();

    // Set up app
    WillowVox::IAppSetup* appSetup = WillowVox::GetAppSetup();
    WillowVox::App* app = new WillowVox::App(appSetup);
    delete appSetup;

    // Run app
    app->Run();
    delete app;

    WillowVox::Logger::Shutdown();
}