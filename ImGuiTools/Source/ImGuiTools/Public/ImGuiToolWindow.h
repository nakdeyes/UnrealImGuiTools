// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#pragma once
#include "CoreMinimal.h"

// types
typedef int ImGuiWindowFlags;

// forward declarations
class FImGuiToolsManager;

class IMGUITOOLS_API FImGuiToolWindow
{
public:
	FImGuiToolWindow() = default;
	virtual ~FImGuiToolWindow() = default;

	// Implement these in your tools
	virtual void ImGuiUpdate(float DeltaTime) = 0;

	// Called by ImGuiToolsManager
	void EnableTool(bool bNewEnabled);
	bool& GetEnabledRef();
	const FString& GetToolName() const;
	const ImGuiWindowFlags& GetFlags() const;
	virtual void UpdateTool(float DeltaTime);
	virtual bool IsEditorToolAllowed() { return false;};
	
protected:
	bool bEnabled = false;
	FString ToolName;
	ImGuiWindowFlags WindowFlags = 0;
};

namespace ImGuiTools
{
	// Static registration node used by IMGUI_TOOLS_REGISTER_TOOL(). Construction only links into a list, so it is safe
	// during static initialization. The ImGuiTools module creates each tool after engine init, once the tool's module has
	// loaded.
	class IMGUITOOLS_API FAutoRegisterTool
	{
	public:
		typedef TSharedRef<FImGuiToolWindow> (*FCreateToolFunc)();

		FAutoRegisterTool(const TCHAR* InModuleName, const TCHAR* InToolKey, const TCHAR* InToolNamespace, FCreateToolFunc InCreateTool);
		~FAutoRegisterTool();

		static void CreateRegisteredTools(FImGuiToolsManager& ToolsManager);

	private:
		const TCHAR* ModuleName = nullptr;
		const TCHAR* ToolKey = nullptr;
		const TCHAR* ToolNamespace = nullptr;
		FCreateToolFunc CreateToolFunc = nullptr;
		bool bCreated = false;
		FAutoRegisterTool* Next = nullptr;
	};
}

// Registers an ImGui tool with the ImGuiTools manager. Place once in the tool's .cpp, at file or namespace scope, using
// the unqualified class name. The tool class must be default constructible.
//		IMGUI_TOOLS_REGISTER_TOOL(FMyImGuiTool, "My Game Tools");
#if DRAW_IMGUI_TOOLS
#define IMGUI_TOOLS_REGISTER_TOOL(ToolClass, ToolNamespace) \
	static ::ImGuiTools::FAutoRegisterTool ImGuiToolsAutoRegister_##ToolClass(TEXT(UE_MODULE_NAME), TEXT(#ToolClass), TEXT(ToolNamespace), []() -> TSharedRef<::FImGuiToolWindow> { return MakeShared<ToolClass>(); })
#else
#define IMGUI_TOOLS_REGISTER_TOOL(ToolClass, ToolNamespace)
#endif
