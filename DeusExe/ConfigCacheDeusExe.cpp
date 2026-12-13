#include "stdafx.h"
#include "ConfigCacheDeusExe.h"
#include "Misc.h"

FConfigCache* FConfigCacheDeusExe::Factory()
{
    return new FConfigCacheDeusExe();
}

void FConfigCacheDeusExe::Init(const wchar_t* InSystem, const wchar_t* InUser, UBOOL RequireConfig)
{
    const wchar_t* const pszGameName = Misc::GetGameName();
    wchar_t szSystemIni[MAX_PATH] = {}; //The final filename we should use to load the system config
    wchar_t szSystemDefaultIni[MAX_PATH] = {}; //A game-specific Default, if we need to fall back to it
    wchar_t szUserIni[MAX_PATH] = {};   //The final filename we should use to load the User config
    wchar_t szGameDefUserIni[MAX_PATH] = {}; //A game-specific DefUser, if we need to fall back to it

    if(*pszGameName == '\0')
    {
        //"-gamename" was not provided, use the name of the exe itself (derived from InSystem)
        //Pull the base "Game Name" (from the EXE name) out of InSystem
        //DeusEx.exe and DeusExDifferent.exe would come through as "DeusEx.ini" and "DeusExDifferent.ini" respectively
        //To align with original behaviour, "DeusEx" will use "DeusEx.ini" and "User.ini" (Rather than "DeusExUser.ini")

        wchar_t szSystemGame[MAX_PATH] = {}; //The "game name" as extracted from the InSystem without a file extension
        wcsncpy_s(szSystemGame, InSystem, _TRUNCATE);
        PathRemoveExtension(szSystemGame);

        swprintf_s(szSystemIni, L"%s", InSystem); //Always use the InSystem as provided, it gets figured out naturally
        if (_wcsicmp(szSystemGame, L"DeusEx") != 0 && _wcsicmp(InUser, L"User.ini") == 0){
            // If we're using a system file that *isn't* "DeusExe", and the user file is just the default "User.ini",
            // use a user file specific to that system file name.
            swprintf_s(szSystemDefaultIni, L"%sDefault.ini", szSystemGame);
            swprintf_s(szUserIni, L"%sUser.ini", szSystemGame);
            swprintf_s(szGameDefUserIni, L"%sDefUser.ini", szSystemGame);
        } else {
            //One of two possibilities:
            // 1) We're handling the default "DeusEx.ini" and "User.ini" case
            // 2) Some non-standard User file has been provided, so we need to respect that
            // Luckily, both of those cases just mean we should use the file that was passed in
            swprintf_s(szUserIni, L"%s", InUser);
            if (_wcsicmp(InUser, L"User.ini") == 0){
                //If we're using the default "User.ini", fall back to the default "DefUser.ini"
                swprintf_s(szGameDefUserIni, L"DefUser.ini");
            }
            if (_wcsicmp(InSystem, L"DeusEx.ini") != 0){
                //If we're not using the default system ini, try a game specific default fallback
                swprintf_s(szSystemDefaultIni, L"%sDefault.ini", szSystemGame);
            }
            //If it's some other InUser, then no game specific DefUser can really be used
            //szGameDefUserIni = no game specific DefUser
        }
    } else {
        // "-gamename" was provided, use that
        swprintf_s(szSystemIni, L"%s.ini", pszGameName);
        swprintf_s(szSystemDefaultIni, L"%sDefault.ini", pszGameName);
        swprintf_s(szUserIni, L"%sUser.ini", pszGameName);
        swprintf_s(szGameDefUserIni, L"%sDefUser.ini", pszGameName);
    }

    //GLog->Logf(L"System: <%s>  SystemDefault: <%s>  User: <%s>  DefUser: <%s>", szSystemIni, szSystemDefaultIni, szUserIni, szGameDefUserIni);

    //Seed a game name's first run from the game's own ini so it starts out with working settings. Source paths are
    //made absolute because the current directory isn't necessarily the game's System directory yet at this point.

    //The system file is created to match the exe name automatically, so we can check if it's the first run
    //and use that to override with an appropriate file anyway.  While the logic below does overwrite the file,
    //The original copy is loaded in memory and gets flushed when the game is started or launcher is closed, so
    //ultimately it doesn't work.  I think this is probably the best way to figure this out, but more work is needed.
    /*
    int iFirstRun=0;
    GetInt(L"FirstRun",L"FirstRun",iFirstRun,szSystemIni);
    GLog->Logf(L"FirstRun?  Value: %i",iFirstRun);
    const bool bFirstRun = iFirstRun < ENGINE_VERSION;
    */

    assert(GFileManager);
    if(GFileManager->FileSize(szSystemIni) < 0 /*|| bFirstRun*/)
    {
        wchar_t szSystemDir[MAX_PATH];
        wchar_t szSourceIni[MAX_PATH];
        UBOOL success=FALSE;

        //GLog->Logf(L"Looking for basis of system INI");

        //This checks the Documents folder first (if not localdata), then falls back to the actual game System folder
        if(!success && Misc::GetGameSystemDir(szSystemDir))
        {
            //GLog->Logf(L"Game System Dir exists");
            if (!success && wcslen(szSystemDefaultIni)>0){
                // <name>Default.ini
                //GLog->Logf(L"Checking game specific system default");
                PathCombine(szSourceIni, szSystemDir, szSystemDefaultIni);
                success = GFileManager->Copy(szSystemIni, szSourceIni);
            }

            if (!success){
                // <name>.ini
                //GLog->Logf(L"Checking for the base InSystem");
                PathCombine(szSourceIni, szSystemDir, InSystem);
                success = GFileManager->Copy(szSystemIni, szSourceIni);
            }

            if (!success){
                // Default.ini
                //GLog->Logf(L"Checking for Default.ini");
                PathCombine(szSourceIni, szSystemDir, L"Default.ini"); //The game's ini isn't there either; fall back to what it's generated from
                success = GFileManager->Copy(szSystemIni, szSourceIni);
            }

            //if success and bFirstRun, flush the old config and load the new one?  TODO
        }
    }

    //If the user file doesn't exist, figure out what other file we're using to create it
    if(GFileManager->FileSize(szUserIni) < 0) 
    {
        wchar_t szSystemDir[MAX_PATH];
        wchar_t szSourceIni[MAX_PATH];

        UBOOL success=FALSE;

        //This checks the Documents folder first (if not localdata), then falls back to the actual game System folder
        if(!success && Misc::GetGameSystemDir(szSystemDir))
        {
            if (!success && wcslen(szGameDefUserIni)>0){
                //What about a game-specific DefUser?  GameNameDefUser.ini
                PathCombine(szSourceIni, szSystemDir, szGameDefUserIni);
                success = GFileManager->Copy(szUserIni, szSourceIni);
            }

            if (!success){
                //Try to copy the User.ini itself
                PathCombine(szSourceIni, szSystemDir, InUser);
                success = GFileManager->Copy(szUserIni, szSourceIni);
            }

            if (!success){
                //Finally, use the DefUser.ini
                PathCombine(szSourceIni, szSystemDir, L"DefUser.ini");
                success = GFileManager->Copy(szUserIni, szSourceIni);
            }
        }
    }

    FConfigCacheIni::Init(szSystemIni, szUserIni, RequireConfig);
}
