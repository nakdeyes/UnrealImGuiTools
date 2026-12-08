// Distributed under the MIT License (MIT) (see accompanying LICENSE file)
 
#pragma once
 
#include "Widgets/SCompoundWidget.h"
#include <imgui.h>
 
// forward declarations
class FImGuiContext;
class SImGuiOverlay;
class UTextureRenderTarget2D;
 
class SImGuiEditorWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SImGuiEditorWidget) {}
	SLATE_END_ARGS()
 
	virtual ~SImGuiEditorWidget();
 
	void Construct(const FArguments& InArgs);

	// The main function to override to draw ImGui things in this Slate Widget.
	virtual void ImGuiUpdate();

protected:
	void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

	// Window flags that will be passed to the ImGui window that contains whatever you draw in ImGuiUpdate();
	ImGuiWindowFlags WindowFlags = ImGuiWindowFlags_NoTitleBar |
		                           ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoDocking;

private:
	// ImGui context of the Slate window this widget currently lives in (shared by all editor widgets in that window).
	TSharedPtr<FImGuiContext> Context;
	int32 LastDrawnFrame = -1;
};
