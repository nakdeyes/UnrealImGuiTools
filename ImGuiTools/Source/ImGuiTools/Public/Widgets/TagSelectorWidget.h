// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#pragma once

#include <imgui.h>

#include "GameplayTagContainer.h"

namespace ImGuiTools
{
    // Cached tag hierarchy node for FTagSelector tree display
    struct FCachedTagInfo
    {
        FGameplayTag Tag = FGameplayTag::EmptyTag;
        TArray<FCachedTagInfo> ChildTags;
    };

    // Tree view picker for Gameplay Tags. Optionally restricted to the hierarchy around a set of tags.
    struct IMGUITOOLS_API FTagSelector
    {
        FTagSelector(FGameplayTagContainer InRestrictedTags = FGameplayTagContainer::EmptyContainer);

        // return true if the user confirmed a tag selection
        bool Draw(const char* ID, ImVec2 Size);
        FGameplayTag& GetSelectedTag() { return SelectedTag; };

        // Invalidate cached tag hierarchy so it is rebuilt on the next Draw call
        void InvalidateCache() { CachedRootTags.Reset(); bCacheValid = false; }

    private:
        FGameplayTagContainer RestrictedTags;
        FGameplayTag SelectedTag = FGameplayTag::EmptyTag;

        TArray<FCachedTagInfo> CachedRootTags;
        bool bCacheValid = false;

        // Text filter for searching tags
        char FilterText[128] = {};
    };
}
