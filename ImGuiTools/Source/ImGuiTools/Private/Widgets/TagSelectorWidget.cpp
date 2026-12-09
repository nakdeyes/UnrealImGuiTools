// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#include "Widgets/TagSelectorWidget.h"

#include <imgui_internal.h>

#include "GameplayTagsManager.h"
#include "Utils/ImGuiUtils.h"

namespace TagSelectorUtil
{
    // A tag is shown if it is an ancestor of, equal to, or a descendant of any restricted tag (or there are no restrictions).
    bool IsOnRestrictedPath(const FGameplayTag& Tag, const FGameplayTagContainer& RestrictedTags)
    {
        return RestrictedTags.IsEmpty() || RestrictedTags.HasTag(Tag) || Tag.MatchesAny(RestrictedTags);
    }

    // Recursively cache the child tags of a tag node, filtered to those on the restricted path
    void PopulateChildTags(ImGuiTools::FCachedTagInfo& ParentInfo, const TSharedPtr<FGameplayTagNode>& ParentNode, const FGameplayTagContainer& RestrictedTags)
    {
        for (const TSharedPtr<FGameplayTagNode>& ChildNode : ParentNode->GetChildTagNodes())
        {
            const FGameplayTag& ChildTag = ChildNode->GetCompleteTag();
            if (IsOnRestrictedPath(ChildTag, RestrictedTags))
            {
                ImGuiTools::FCachedTagInfo& ChildInfo = ParentInfo.ChildTags.AddDefaulted_GetRef();
                ChildInfo.Tag = ChildTag;
                PopulateChildTags(ChildInfo, ChildNode, RestrictedTags);
            }
        }
    }

    void CacheTags(const FGameplayTagContainer& RestrictedTags, TArray<ImGuiTools::FCachedTagInfo>& OutRootTags)
    {
        OutRootTags.Reset();

        // GetFilteredGameplayRootTags() is editor only, so reach the root tags through any tag's node instead.
        TArray<TSharedPtr<FGameplayTagNode>> RootNodes;
        FGameplayTagContainer AllTags;
        UGameplayTagsManager::Get().RequestAllGameplayTags(AllTags, false);
        if (!AllTags.IsEmpty())
        {
            TSharedPtr<FGameplayTagNode> Node = UGameplayTagsManager::Get().FindTagNode(AllTags.First());
            while (Node.IsValid() && Node->GetParentTagNode().IsValid())
            {
                Node = Node->GetParentTagNode();
            }
            if (Node.IsValid())
            {
                RootNodes = Node->GetChildTagNodes();
            }
        }
        for (const TSharedPtr<FGameplayTagNode>& RootNode : RootNodes)
        {
            const FGameplayTag& RootTag = RootNode->GetCompleteTag();
            if (IsOnRestrictedPath(RootTag, RestrictedTags))
            {
                ImGuiTools::FCachedTagInfo& RootInfo = OutRootTags.AddDefaulted_GetRef();
                RootInfo.Tag = RootTag;
                PopulateChildTags(RootInfo, RootNode, RestrictedTags);
            }
        }
    }

    // Recursively check if any tag in this subtree matches the filter text
    bool TagMatchesFilter(const ImGuiTools::FCachedTagInfo& TagInfo, const FString& Filter)
    {
        if (Filter.IsEmpty() || TagInfo.Tag.ToString().Contains(Filter))
        {
            return true;
        }

        for (const ImGuiTools::FCachedTagInfo& ChildInfo : TagInfo.ChildTags)
        {
            if (TagMatchesFilter(ChildInfo, Filter))
            {
                return true;
            }
        }

        return false;
    }

    // Recursively draw a tag node and its children as ImGui tree nodes
    void DrawTagNode(const ImGuiTools::FCachedTagInfo& TagInfo, FGameplayTag& SelectedTag, const FString& Filter, const FGameplayTagContainer& RestrictedTags, bool bOpenRecursive = false)
    {
        if (!TagInfo.Tag.IsValid() || !TagMatchesFilter(TagInfo, Filter))
        {
            return;
        }

        // Display just the last segment of the tag
        const FString TagStr = TagInfo.Tag.ToString();
        FString DisplayName = TagStr;
        int32 LastDotIndex;
        if (TagStr.FindLastChar('.', LastDotIndex))
        {
            DisplayName = TagStr.RightChop(LastDotIndex + 1);
        }

        // Shift opens nodes recursively
        const bool bShiftHeld = ImGui::GetIO().KeyShift;

        ImGuiTreeNodeFlags NodeFlags = ImGuiTreeNodeFlags_None;
        if (TagInfo.Tag == SelectedTag)
        {
            NodeFlags |= ImGuiTreeNodeFlags_Selected;
        }
        if (TagInfo.ChildTags.Num() == 0)
        {
            NodeFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
        }

        // Auto-expand:
        // - down to (and including) the restricted tags, and to reveal the selected tag: on appearing, so the user can collapse them after.
        // - recursively while shift is held or a text filter is active: forced, so nodes stay expanded.
        const bool bShouldAutoExpand = RestrictedTags.HasTag(TagInfo.Tag);
        const bool bIsAncestorOfSelected = SelectedTag.IsValid() && TagInfo.Tag != SelectedTag && SelectedTag.MatchesTag(TagInfo.Tag);
        const bool bShouldOpenRecursive = bOpenRecursive || bShiftHeld || !Filter.IsEmpty();
        if ((bShouldOpenRecursive || bShouldAutoExpand || bIsAncestorOfSelected) && TagInfo.ChildTags.Num() > 0)
        {
            ImGui::SetNextItemOpen(true, bShouldOpenRecursive ? ImGuiCond_None : ImGuiCond_Appearing);
        }

        const bool bNodeOpen = ImGui::TreeNodeEx(Ansi(*FString::Printf(TEXT("%s##%s"), *DisplayName, *TagStr)), NodeFlags);

        // Show full tag path on hover
        if (ImGui::IsItemHovered())
        {
            ImGui::SetTooltip("%s", Ansi(*TagStr));
        }

        if (ImGui::IsItemClicked() && !bShiftHeld)
        {
            SelectedTag = TagInfo.Tag;
        }

        if (bNodeOpen && TagInfo.ChildTags.Num() > 0)
        {
            for (const ImGuiTools::FCachedTagInfo& ChildInfo : TagInfo.ChildTags)
            {
                DrawTagNode(ChildInfo, SelectedTag, Filter, RestrictedTags, bShouldOpenRecursive);
            }
            ImGui::TreePop();
        }
    }
}

ImGuiTools::FTagSelector::FTagSelector(FGameplayTagContainer InRestrictedTags /*= FGameplayTagContainer::EmptyContainer*/)
{
    RestrictedTags = InRestrictedTags;
}

bool ImGuiTools::FTagSelector::Draw(const char* ID, ImVec2 Size)
{
    bool TagSelected = false;

    ImGui::PushID(ID);
    ImGui::BeginChild("TagSelectorBody", Size, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeX);
    ImGui::SeparatorText("Select Tag");

    // Text filter input
    ImGui::Text("Filter:"); ImGui::SameLine();
    ImGui::SetNextItemWidth(Size.x - 80);
    ImGui::InputText("##TagFilter", FilterText, IM_ARRAYSIZE(FilterText));
    ImGui::SameLine();
    if (ImGui::SmallButton("X##ClearFilter"))
    {
        FilterText[0] = '\0';
    }

    const float ListHeight = FMath::Max(Size.y - 100.0f, 60.0f);
    ImGui::BeginChild("TagSelectorList", ImVec2(0, ListHeight), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysVerticalScrollbar);

    if (!bCacheValid)
    {
        TagSelectorUtil::CacheTags(RestrictedTags, CachedRootTags);
        bCacheValid = true;
    }

    const FString Filter = UTF8_TO_TCHAR(FilterText);
    for (const FCachedTagInfo& RootTag : CachedRootTags)
    {
        TagSelectorUtil::DrawTagNode(RootTag, SelectedTag, Filter, RestrictedTags);
    }

    ImGui::EndChild();
    if (SelectedTag.IsValid())
    {
        const FString SelectBtnLabel = FString::Printf(TEXT("Select %s"), *SelectedTag.ToString());
        const ImVec2 SelectBtnLabelSize = ImGui::CalcTextSize(Ansi(*SelectBtnLabel));

        ImGui::SeparatorTextEx(0, " ", ImGui::FindRenderedTextEnd(" "), SelectBtnLabelSize.x + 80);
        ImGui::SameLine();
        if (ImGui::Button(Ansi(*SelectBtnLabel)))
        {
            TagSelected = true;
        }
    }
    else
    {
        ImGui::SeparatorText("No tag selected");
    }
    ImGui::EndChild();
    ImGui::PopID();

    return TagSelected;
}
