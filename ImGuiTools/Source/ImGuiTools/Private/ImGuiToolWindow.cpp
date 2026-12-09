// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#include "ImGuiToolWindow.h"
#include "ImGuiToolsManager.h"
#include "Utils/ImGuiUtils.h"

#include <imgui.h>

void FImGuiToolWindow::EnableTool(bool bNewEnabled)
{
	bEnabled = bNewEnabled;
}

bool& FImGuiToolWindow::GetEnabledRef()
{
	return bEnabled;
}

const FString& FImGuiToolWindow::GetToolName() const
{
	return ToolName;
}

const ImGuiWindowFlags& FImGuiToolWindow::GetFlags() const
{
	return WindowFlags;
}

void FImGuiToolWindow::UpdateTool(float DeltaTime)
{
	if (bEnabled)
	{
		if (ImGui::Begin(Ansi(*GetToolName()), &bEnabled, WindowFlags))
		{
			ImGuiUpdate(DeltaTime);
		}

		ImGui::End();
	}
}

namespace ImGuiTools
{
	// Plain pointer so it is constant initialized, and usable from other modules' static initializers.
	static FAutoRegisterTool* GFirstAutoRegisterTool = nullptr;

	FAutoRegisterTool::FAutoRegisterTool(const TCHAR* InModuleName, const TCHAR* InToolKey, const TCHAR* InToolNamespace, FCreateToolFunc InCreateTool)
		: ModuleName(InModuleName)
		, ToolKey(InToolKey)
		, ToolNamespace(InToolNamespace)
		, CreateToolFunc(InCreateTool)
	{
		for (const FAutoRegisterTool* Node = GFirstAutoRegisterTool; Node; Node = Node->Next)
		{
			// Already registered, e.g. a second copy of the module loaded by Hot Reload. Keep the original.
			if (FCString::Strcmp(Node->ModuleName, ModuleName) == 0 && FCString::Strcmp(Node->ToolKey, ToolKey) == 0)
			{
				return;
			}
		}

		Next = GFirstAutoRegisterTool;
		GFirstAutoRegisterTool = this;
	}

	FAutoRegisterTool::~FAutoRegisterTool()
	{
		for (FAutoRegisterTool** Link = &GFirstAutoRegisterTool; *Link; Link = &(*Link)->Next)
		{
			if (*Link == this)
			{
				*Link = Next;
				break;
			}
		}
	}

	void FAutoRegisterTool::CreateRegisteredTools(FImGuiToolsManager& ToolsManager)
	{
		for (FAutoRegisterTool* Node = GFirstAutoRegisterTool; Node; Node = Node->Next)
		{
			// In monolithic builds every node exists from startup, so wait for the tool's own module to load.
			if (!Node->bCreated && FModuleManager::Get().IsModuleLoaded(Node->ModuleName))
			{
				Node->bCreated = true;
				ToolsManager.RegisterToolWindow(Node->CreateToolFunc(), FName(Node->ToolNamespace));
			}
		}
	}
}
