// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#include "ImGuiTools.h"

#include "ImGuiToolsGameDebugger.h"
#include "ImGuiToolsManager.h"
#include "ImGuiToolWindow.h"
#include "Engine/Engine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/EngineVersionComparison.h"
#include "Misc/MessageDialog.h"

#define LOCTEXT_NAMESPACE "FImGuiToolsModule"

namespace ImGuiToolsModuleUtils
{
	FSimpleMulticastDelegate& OnPostEngineInit()
	{
#if UE_VERSION_OLDER_THAN(5, 8, 0)
		return FCoreDelegates::OnPostEngineInit;
#else
		return FCoreDelegates::GetOnPostEngineInit();
#endif
	}
}

void FImGuiToolsModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
	ToolsManager = MakeShareable(new FImGuiToolsManager());
	ToolsManager->Initialize();

	GameDebugger = MakeShareable(new FImGuiToolsGameDebugger());

	// Tools registered with IMGUI_TOOLS_REGISTER_TOOL() aren't created until the engine (and so the game module and the
	// ImGui plugin) is up.
	if (GEngine && GEngine->IsInitialized())
	{
		CreateAutoRegisteredTools();
	}
	else
	{
		OnPostEngineInitHandle = ImGuiToolsModuleUtils::OnPostEngineInit().AddRaw(this, &FImGuiToolsModule::CreateAutoRegisteredTools);
	}
}

void FImGuiToolsModule::ShutdownModule()
{
	ImGuiToolsModuleUtils::OnPostEngineInit().Remove(OnPostEngineInitHandle);
	FModuleManager::Get().OnModulesChanged().Remove(OnModulesChangedHandle);

	ToolsManager->Deinitialize();
}

void FImGuiToolsModule::CreateAutoRegisteredTools()
{
	ImGuiTools::FAutoRegisterTool::CreateRegisteredTools(*ToolsManager);

	// Modules loaded from now on (e.g. game feature plugins) create their tools once they've started up.
	if (!OnModulesChangedHandle.IsValid())
	{
		OnModulesChangedHandle = FModuleManager::Get().OnModulesChanged().AddRaw(this, &FImGuiToolsModule::OnModulesChanged);
	}
}

void FImGuiToolsModule::OnModulesChanged(FName ModuleName, EModuleChangeReason Reason)
{
	if (Reason == EModuleChangeReason::ModuleLoaded)
	{
		ImGuiTools::FAutoRegisterTool::CreateRegisteredTools(*ToolsManager);
	}
}

TSharedPtr<FImGuiToolsManager> FImGuiToolsModule::GetToolsManager()
{
	return ToolsManager;
}

TSharedPtr<FImGuiToolsGameDebugger> FImGuiToolsModule::GetGameDebugger()
{
	return GameDebugger;
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FImGuiToolsModule, ImGuiTools)