#pragma once

#include "DeusExePlugin.h"

/**
Owns the plugin DLLs listed in <game name>PluginList.ini and forwards the launcher's start-up
events to them. See DeusExePlugin.h for the plugin-side SDK and the ini format.

Construct the manager with static storage duration so plugin DLLs remain loaded while the
engine's global objects are torn down. Call Load() from WinMain after crash-handler setup and
before appInit(); the list is read from the System folder with the Win32 profile API, separate
from the game's DeusEx.ini.

Include after stdafx.h so the Unreal/Win32 types are available.
*/
class CPluginManager
{
public:
    //Construction only initializes fixed storage; Load() performs the actual DLL loading.
    CPluginManager() = default;
    ~CPluginManager();

    /** Loads the configured plugin DLLs. Call after crash-handler setup and before appInit(). */
    void Load(const wchar_t* const pszBaseIniSection);

    CPluginManager(const CPluginManager&) = delete;
    CPluginManager& operator=(const CPluginManager&) = delete;

    /** Notifies every loaded plugin of an event, passing its event-specific payload (or null). */
    void Dispatch(const DeusExePluginEvent Event, void* const pEventData = nullptr) const;

private:
    struct SPlugin
    {
        HMODULE               hModule;
        DeusExePluginMainFunc pfnMain; //May be null: the DLL loaded (its DllMain ran) but takes no events
    };

    //Fixed storage, no heap: safe to construct before appInit(), when GMalloc (which operator new routes through) isn't set up.
    static const size_t sm_iMaxPlugins = 32;
    SPlugin m_Plugins[sm_iMaxPlugins] = {};
    wchar_t m_szPluginNames[sm_iMaxPlugins][MAX_PATH] = {};
    const wchar_t* m_PluginList[sm_iMaxPlugins] = {};
    size_t  m_iPluginCount = 0;
    bool    m_bInitialized = false;
};
