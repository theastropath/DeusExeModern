#pragma once

/**
Deus Exe launcher plugin SDK.

The launcher loads plugin DLLs before appInit() and notifies them at key points
during start-up, so a plugin can hook the game from the very beginning.

To write a plugin, build a DLL that exports a single, undecorated entry point:

    #include "DeusExePlugin.h"

    extern "C" __declspec(dllexport)
    void DeusExePluginMain(unsigned int AbiVersion, const DeusExePluginContext* Context)
    {
        if (AbiVersion != DEUSEXE_PLUGIN_ABI_VERSION)
            return; // Built against a different launcher ABI

        switch (Context->Event)
        {
        case DeusExePluginEvent_PreAppInit:      // Earliest point, before core init
        {
            const DeusExePluginPreAppInitEventData* Data =
                static_cast<const DeusExePluginPreAppInitEventData*>(Context->EventData);
                // Data->Malloc, Data->Log, Data->Error, Data->Warn, Data->File,
                // Data->ConfigFactory and Data->RequireConfig are available.

            break;
        }
        case DeusExePluginEvent_PreEngineInit:  // Data->Engine is valid but not yet initialized.
        {
            const DeusExePluginPreEngineInitEventData* Data =
                static_cast<const DeusExePluginPreEngineInitEventData*>(Context->EventData);
            break;
        }
        case DeusExePluginEvent_PostEngineInit:  // Data->Engine is initialized.
        {
            const DeusExePluginPostEngineInitEventData* Data =
                static_cast<const DeusExePluginPostEngineInitEventData*>(Context->EventData);
            break;
        }
        case DeusExePluginEvent_ViewportCreated:  // Data->Engine, Data->Viewport and Data->Window are available when a viewport exists.
        {
            const DeusExePluginViewportCreatedEventData* Data =
                static_cast<const DeusExePluginViewportCreatedEventData*>(Context->EventData);
            break;
        }
        case DeusExePluginEvent_PreMainLoop:  // Data contains the current engine, viewport and window pointers.
        {
            const DeusExePluginPreMainLoopEventData* Data =
                static_cast<const DeusExePluginPreMainLoopEventData*>(Context->EventData);
            break;
        }
        // PostAppInit and Shutdown have no EventData payload.
        }
    }

List the plugins in PluginList.ini, in the executable's (System) folder, one
"Plugin" line per DLL:

    [DeusExe.Plugins]
    Plugin=MyDebugPlugin.dll
    Plugin=C:\Tools\AnotherPlugin.dll

Relative paths are resolved against the System directory; the entry point is
called once per event, in the order the plugins are listed. A DLL that doesn't
export DeusExePluginMain is still loaded (so it can work from DllMain) but
receives no events.
*/

#ifdef __cplusplus
class FConfigCache; // Forward declaration; keeps the SDK independent of Unreal headers.
/** appInit()'s config factory callback. FConfigCache remains opaque to the SDK. */
typedef FConfigCache* (__cdecl* FConfigFactory)(void);
extern "C" {
#else
/** appInit()'s config factory callback, with its return value opaque to C plugins. */
typedef void* (*FConfigFactory)(void);
#endif

/** Bumped whenever the entry-point signature, DeusExePluginContext layout, or event semantics change. */
#define DEUSEXE_PLUGIN_ABI_VERSION 2u

/** Undecorated name of the entry point every plugin should export (see DeusExePluginMainFunc). */
#define DEUSEXE_PLUGIN_ENTRYPOINT_NAME "DeusExePluginMain"

/** Points in the launcher's start-up (and shutdown) at which plugins are notified. */
typedef enum DeusExePluginEvent
{
    DeusExePluginEvent_PreAppInit      = 0, /**< Plugins just loaded, before appInit(). Earliest point; for low-level hooking. Only CmdLine is available. */
    DeusExePluginEvent_PostAppInit     = 1, /**< Immediately after appInit(); the game core (config, logging) is up. Engine not created yet. */
    DeusExePluginEvent_PreEngineInit   = 2, /**< Immediately before the game engine is initialized; Engine is valid but not yet initialized. */
    DeusExePluginEvent_PostEngineInit  = 3, /**< Immediately after the game engine is initialized; Engine is valid. */
    DeusExePluginEvent_ViewportCreated = 4, /**< Game viewport/window created; Engine, Viewport and Window are valid. */
    DeusExePluginEvent_PreMainLoop     = 5, /**< Just before the main game loop starts running. */
    DeusExePluginEvent_Shutdown        = 6  /**< Launcher is shutting down; plugins are about to be unloaded. */
} DeusExePluginEvent;

/**
Event-specific payload for DeusExePluginEvent_PreAppInit. These are the launcher's
core startup objects passed to appInit(); their concrete types are FMallocWindows*,
FOutputDeviceFileDeusExe*, FOutputDeviceErrorDeusExe*, FFeedbackContextDeusExe* and
FFileManagerDeusExe*, respectively. The SDK uses void* to avoid depending on Unreal
headers. ConfigFactory and RequireConfig are the exact arguments the launcher passes to appInit().
They are owned by the launcher and must not be freed by the plugin.
*/
typedef struct DeusExePluginPreAppInitEventData
{
    void* Malloc;
    void* Log;
    void* Error;
    void* Warn;
    void* File;
    FConfigFactory  ConfigFactory;
    int RequireConfig;
} DeusExePluginPreAppInitEventData;

/** Event-specific payload for DeusExePluginEvent_PreEngineInit. */
typedef struct DeusExePluginPreEngineInitEventData
{
    void* EngineClass; /**< Unreal UEngineClass*; constructed but not yet initialized. */
} DeusExePluginPreEngineInitEventData;

/** Event-specific payload for DeusExePluginEvent_PostEngineInit. */
typedef struct DeusExePluginPostEngineInitEventData
{
    void* Engine; /**< Unreal UEngine*; initialized. */
} DeusExePluginPostEngineInitEventData;

/** Event-specific payload for DeusExePluginEvent_ViewportCreated. */
typedef struct DeusExePluginViewportCreatedEventData
{
    void* Engine;   /**< Unreal UEngine*. */
    void* Viewport; /**< Unreal UViewport*; may be null. */
    void* Window;   /**< Game window HWND; may be null. */
} DeusExePluginViewportCreatedEventData;

/** Event-specific payload for DeusExePluginEvent_PreMainLoop. */
typedef struct DeusExePluginPreMainLoopEventData
{
    void* Engine;   /**< Unreal UEngine*. */
    void* Viewport; /**< Unreal UViewport*; may be null. */
    void* Window;   /**< Game window HWND; may be null. */
} DeusExePluginPreMainLoopEventData;

/**
Passed to the plugin entry point on every event. EventData points to the structure
specified for that event in DeusExePluginEvent, or is null for events with no
payload (currently PostAppInit and Shutdown). Payload structures are valid only
for the duration of the callback; pointers stored inside them refer to launcher-
owned objects and must not be freed by the plugin.
*/
typedef struct DeusExePluginContext
{
    unsigned int   Event;     /**< The DeusExePluginEvent being delivered. */
    const wchar_t* CmdLine;   /**< The game's command line (never null). */
    void*          EventData; /**< Pointer to the event-specific payload, or null. */
    const wchar_t* const* const PluginList; /**< Immutable pointer to loaded DLL file names, in load order. */
    unsigned int          PluginCount; /**< Number of entries in PluginList. */
} DeusExePluginContext;

/**
Signature of the plugin entry point, exported undecorated under the name
DEUSEXE_PLUGIN_ENTRYPOINT_NAME with the default (__cdecl) convention:

    extern "C" __declspec(dllexport)
    void DeusExePluginMain(unsigned int AbiVersion, const DeusExePluginContext* Context);

AbiVersion is the launcher's DEUSEXE_PLUGIN_ABI_VERSION, passed as an argument
(not in the context) so a plugin can check it without dereferencing a struct
whose layout it may not share. Cast Context->EventData to the event-specific
structure documented above after checking Context->Event.
*/
typedef void (*DeusExePluginMainFunc)(unsigned int AbiVersion, const DeusExePluginContext* Context);

#ifdef __cplusplus
} // extern "C"
#endif
