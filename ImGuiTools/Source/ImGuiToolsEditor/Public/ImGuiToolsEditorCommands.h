// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#pragma once
 
#include <CoreMinimal.h>
#include <Framework/Commands/Commands.h>

// forward declarations
class FImGuiToolWindow;
 
//______________________________________________________________________________________________________________________
 
class FImGuiToolsEditorCommands : public TCommands<FImGuiToolsEditorCommands>
{
public:
    FImGuiToolsEditorCommands();

	// TCommands<> interface
	virtual void RegisterCommands() override;

public:
	TSharedPtr<FUICommandInfo> ImGuiToolEnabledCommand;
};
 
//______________________________________________________________________________________________________________________
 
class FImGuiToolsEditorElements
{
public:
	~FImGuiToolsEditorElements();

	// Should be called by the owner.. probably at module startup time
	void RegisterElements();

private:
	void OnModulesChanged(FName Name, EModuleChangeReason Reason);
	FDelegateHandle OnModulesChangedHandler;
	
	// Actually registers the elements, assuming the level editor module is present. 
	void RegisterElements_Internal();
	TSharedPtr<FUICommandList> CommandList;

	static void RegisterEditorToolTab(TSharedPtr<FImGuiToolWindow> ToolWindow);
	void OnToolWindowRegistered(TSharedPtr<FImGuiToolWindow> ToolWindow, FName ToolNamespace);
	FDelegateHandle OnToolWindowRegisteredHandle;
};
 
//______________________________________________________________________________________________________________________
 