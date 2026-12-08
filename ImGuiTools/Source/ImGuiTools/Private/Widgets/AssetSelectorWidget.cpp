// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#include "Widgets/AssetSelectorWidget.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/PackageName.h"

#include "Utils/ImGuiUtils.h"

namespace AssetSelectorUtil
{
	TArray<FString> GetSubdirectories(FName SearchDirectory)
	{
		TArray<FString> SubDirectories;

		if (!SearchDirectory.IsNone())
		{
			IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
			TArray<FString> FullPaths;
			AR.GetSubPaths(SearchDirectory.ToString(), FullPaths, false); // false = non-recursive, only immediate subdirectories

			// Extract just the folder names from the full paths
			for (const FString& FullPath : FullPaths)
			{
				FString FolderName;
				if (FullPath.Split(TEXT("/"), nullptr, &FolderName, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
				{
					SubDirectories.Add(FolderName);
				}
			}

			SubDirectories.Sort();
		}

		return SubDirectories;
	}

	TArray<FSoftObjectPath> GetAssetsOfClass(UClass* Class, FName SearchDirectory)
	{
		TArray<FSoftObjectPath> AssetPaths;

		if (Class)
		{
			IAssetRegistry& AR = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

			FARFilter Filter;
#if UE_VERSION_OLDER_THAN(5, 1, 0)
			Filter.ClassNames.Add(Class->GetFName());
#else
			Filter.ClassPaths.Add(Class->GetClassPathName());
#endif
			Filter.bRecursiveClasses = true;

			if (!SearchDirectory.IsNone())
			{
				Filter.PackagePaths.Add(SearchDirectory);
				Filter.bRecursivePaths = false;
			}

			TArray<FAssetData> Results;
			AR.GetAssets(Filter, Results); // fast, in-memory

			for (const FAssetData& AD : Results)
			{
#if UE_VERSION_OLDER_THAN(5, 1, 0)
				AssetPaths.Add(AD.ToSoftObjectPath());
#else
				AssetPaths.Add(AD.GetSoftObjectPath());
#endif
			}

			AssetPaths.Sort([](const FSoftObjectPath& A, const FSoftObjectPath& B) -> bool {
				return (A.GetAssetName().Compare(B.GetAssetName()) < 0);
			});
		}

		return AssetPaths;
	}
}

ImGuiTools::FAssetSelector::FAssetSelector(UClass* RootClass /*= UObject::StaticClass()*/, FName DefaultDirectory /*= TEXT("/Game")*/)
{
	AssetClassDefault = RootClass;
	AssetClassCurrent = AssetClassDefault;

	// Asset lists are cached on first draw, as the asset registry may still be scanning at construction time
	SelectionDirectoryDefault = DefaultDirectory;
	SelectionDirectoryCurrent = DefaultDirectory;
}

void ImGuiTools::FAssetSelector::BeginBrowser(const TCHAR* TitlePrefix, float FooterHeight)
{
	if (CacheDirty)
	{
		SetNewDirectory(SelectionDirectoryCurrent);
	}

	const FString SelectorTitle = FString::Printf(TEXT("%s %s"), TitlePrefix, *GetNameSafe(AssetClassCurrent.Get()));
	const ImVec2 TitleSize = ImGui::CalcTextSize(Ansi(*SelectorTitle));
	const float WinWidth = ImGui::GetWindowWidth();
	ImGui::SameLine((WinWidth - TitleSize.x) * 0.5f);
	ImGui::Text("%s", Ansi(*SelectorTitle));
	ImGui::SameLine(WinWidth - 60);
	if (ImGui::Button(" Reset "))
	{
		SetNewDirectory(SelectionDirectoryDefault);
	}

	ImGui::SeparatorText(Ansi(*SelectionDirectoryCurrent.ToString()));

	ImGui::BeginChild("AssetSelAssets", ImVec2(0, ImGui::GetContentRegionAvail().y - FooterHeight), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysVerticalScrollbar);

	if (!IsRootDir || !CachedSubdirectories.IsEmpty())
	{
		ImGui::SeparatorText("Subdirectories");
	}

	if (!IsRootDir)
	{
		if (ImGui::Button("  ...  "))
		{
			// Go up one directory
			FString ParentPath = SelectionDirectoryCurrent.ToString();
			int32 LastSlashIndex = -1;
			ParentPath.FindLastChar('/', LastSlashIndex);
			ParentPath.LeftInline(LastSlashIndex);

			SetNewDirectory(FName(ParentPath));
		}
	}

	int32 SetNewDirInd = -1;
	for (int32 i = 0; i < CachedSubdirectories.Num(); ++i)
	{
		const FString& Subdirectory = CachedSubdirectories[i];
		ImGui::PushID(Ansi(*Subdirectory));
		if (ImGui::Button(" --> "))
		{
			SetNewDirInd = i;
		}
		ImGui::SameLine();
		ImGui::Text("%s", Ansi(*Subdirectory));
		ImGui::PopID();
	}

	if (CachedSubdirectories.IsValidIndex(SetNewDirInd))
	{
		SetNewDirectory(FName(FString::Printf(TEXT("%s/%s"), *SelectionDirectoryCurrent.ToString(), *CachedSubdirectories[SetNewDirInd])));
	}

	if (!CachedAssetPaths.IsEmpty())
	{
		ImGui::SeparatorText("Assets");
	}
}

bool ImGuiTools::FAssetSelector::Draw(const char* ID, ImVec2 Size)
{
	bool AssetSelected = false;
	ImGui::PushID(ID);
	ImGui::BeginChild("AssetSelBody", Size);

	BeginBrowser(TEXT("Select"), 0.0f);
	for (const FSoftObjectPath& AssetPath : CachedAssetPaths)
	{
		const FString AssetName = AssetPath.GetAssetName();
		ImGui::PushID(Ansi(*AssetName));
		if (ImGui::Button("select"))
		{
			mSelectedObject = AssetPath.TryLoad();
			AssetSelected = true;
		}
		ImGui::SameLine();
		ImGui::Text("%s", Ansi(*AssetName));
		ImGui::PopID();
	}
	ImGui::EndChild(); // AssetSelAssets

	ImGui::EndChild(); // AssetSelBody
	ImGui::PopID();

	return AssetSelected;
}

bool ImGuiTools::FAssetSelector::DrawSaveMode(const char* ID, ImVec2 Size)
{
	bool SaveConfirmed = false;
	ImGui::PushID(ID);
	ImGui::BeginChild("AssetSelBody", Size);

	BeginBrowser(TEXT("Save As"), 80.0f); // reserve space at the bottom for the save controls
	for (const FSoftObjectPath& AssetPath : CachedAssetPaths)
	{
		const FString AssetName = AssetPath.GetAssetName();
		ImGui::PushID(Ansi(*AssetName));
		if (ImGui::SmallButton("use name"))
		{
			// Pre-fill the name buffer with this asset's name
			FCStringAnsi::Strncpy(SaveAssetNameBuffer, TCHAR_TO_UTF8(*AssetName), UE_ARRAY_COUNT(SaveAssetNameBuffer));
		}
		ImGui::SameLine();
		ImGui::Text("%s", Ansi(*AssetName));
		ImGui::PopID();
	}
	ImGui::EndChild(); // AssetSelAssets

	// Save controls: name input + preview + save button
	ImGui::Separator();
	ImGui::Text("Asset Name:"); ImGui::SameLine();
	ImGui::SetNextItemWidth(ImGui::GetWindowWidth() - 180.0f);
	ImGui::InputText("##SaveAssetName", SaveAssetNameBuffer, UE_ARRAY_COUNT(SaveAssetNameBuffer));

	const FString EnteredName = GetSaveAssetName();
	const FString FullPath = FString::Printf(TEXT("%s/%s"), *SelectionDirectoryCurrent.ToString(), *EnteredName);
	const bool bNameValid = !EnteredName.IsEmpty() && FPackageName::IsValidLongPackageName(FullPath);

	if (bNameValid)
	{
		ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Path: %s", Ansi(*FullPath));

		// Warn if this would overwrite an existing asset
		if (CachedAssetPaths.ContainsByPredicate([&EnteredName](const FSoftObjectPath& AssetPath) { return AssetPath.GetAssetName() == EnteredName; }))
		{
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.0f, 1.0f), "(will overwrite existing)");
		}
	}
	else if (!EnteredName.IsEmpty())
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Invalid asset name");
	}

	ImGui::BeginDisabled(!bNameValid);
	if (ImGui::Button("   Save   "))
	{
		SaveConfirmed = true;
	}
	ImGui::EndDisabled();

	ImGui::EndChild(); // AssetSelBody
	ImGui::PopID();

	return SaveConfirmed;
}

void ImGuiTools::FAssetSelector::SetNewDirectory(FName NewDirectory)
{
	SelectionDirectoryCurrent = NewDirectory;
	CacheDirty = false;

	CachedAssetPaths = AssetSelectorUtil::GetAssetsOfClass(AssetClassCurrent.Get(), SelectionDirectoryCurrent);
	CachedSubdirectories = AssetSelectorUtil::GetSubdirectories(SelectionDirectoryCurrent);

	int32 LastSlashInd = -1;
	SelectionDirectoryCurrent.ToString().FindLastChar('/', LastSlashInd);
	IsRootDir = (LastSlashInd <= 0);
}

FName ImGuiTools::FAssetSelector::GetCurrentDirectory() const
{
	return SelectionDirectoryCurrent;
}

FString ImGuiTools::FAssetSelector::GetSaveAssetName() const
{
	return FString(UTF8_TO_TCHAR(SaveAssetNameBuffer));
}

UObject* ImGuiTools::FAssetSelector::GetSelectedAsset()
{
	return mSelectedObject.Get();
}
