// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#pragma once

#include <imgui.h>

#include "UObject/Object.h"
#include "UObject/SoftObjectPath.h"

namespace ImGuiTools
{
    // Browses assets of a class (and its subclasses) by directory.
    struct IMGUITOOLS_API FAssetSelector
    {
        FAssetSelector(UClass* RootClass = UObject::StaticClass(), FName DefaultDirectory = TEXT("/Game"));

        // return true if an asset was selected
        bool Draw(const char* ID, ImVec2 Size);
        UObject* GetSelectedAsset();

        // Save mode: shows directory browser with a text input for new asset name.
        // Clicking existing assets pre-fills the name. Returns true when user confirms save.
        bool DrawSaveMode(const char* ID, ImVec2 Size);
        FName GetCurrentDirectory() const;
        FString GetSaveAssetName() const;

    private:
        TWeakObjectPtr<UObject> mSelectedObject = nullptr;

        TWeakObjectPtr<UClass> AssetClassDefault = nullptr;
        TWeakObjectPtr<UClass> AssetClassCurrent = nullptr;
        FName SelectionDirectoryDefault = NAME_None;
        FName SelectionDirectoryCurrent = NAME_None;

        // Cached things we only set when a new directory is selected
        TArray<FSoftObjectPath> CachedAssetPaths;
        TArray<FString> CachedSubdirectories;
        bool IsRootDir = false;
        bool CacheDirty = true;

        // Save mode text input buffer (UTF-8)
        char SaveAssetNameBuffer[256] = {};

        void SetNewDirectory(FName NewDirectory);

        // Draws the title and directory navigation, then begins the asset list child window, leaving FooterHeight below it.
        // Caller draws the assets and calls ImGui::EndChild().
        void BeginBrowser(const TCHAR* TitlePrefix, float FooterHeight);
    };
}
