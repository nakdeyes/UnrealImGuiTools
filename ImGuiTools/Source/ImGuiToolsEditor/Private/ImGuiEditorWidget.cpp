// Distributed under the MIT License (MIT) (see accompanying LICENSE file)

#include "ImGuiEditorWidget.h"

#include "ImGuiContext.h"
#include "ImGuiModule.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace ImGuiEditorWidgetUtil
{
	// Stores the ImGui context created for a Slate window on the window itself, so it lives and dies with that window.
	class FWindowContextMetaData : public ISlateMetaData
	{
	public:
		SLATE_METADATA_TYPE(FWindowContextMetaData, ISlateMetaData)
		TSharedPtr<FImGuiContext> Context;
	};

	// One ImGui context per Slate window, shared by all editor widgets in that window, so widgets in floating windows
	// draw into their own window rather than the main editor window.
	TSharedPtr<FImGuiContext> FindOrCreateWindowContext(const TSharedRef<SWindow>& Window)
	{
		TSharedPtr<FWindowContextMetaData> MetaData = Window->GetMetaData<FWindowContextMetaData>();
		if (!MetaData.IsValid() && Window->HasOverlay()) // temporary docking / menu windows can't host an overlay
		{
			MetaData = MakeShared<FWindowContextMetaData>();
			MetaData->Context = FImGuiModule::CreateWindowContext(Window);
			Window->AddMetadata(MetaData.ToSharedRef());

			ImGui::FScopedContext ScopedContext(MetaData->Context);
			ImGuiIO& IO = ImGui::GetIO();
			IO.IniFilename = nullptr; // Don't load / overwrite the ImGui.ini shared with the editor and game contexts
			// Don't let ImGui keyboard / gamepad navigation swallow editor shortcuts or PIE gamepad input
#if IMGUI_VERSION_NUM >= 19140
			IO.ConfigNavCaptureKeyboard = false;
#else
			IO.ConfigFlags |= ImGuiConfigFlags_NavNoCaptureKeyboard;
#endif
			IO.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
		}
		return MetaData.IsValid() ? MetaData->Context : nullptr;
	}
}

SImGuiEditorWidget::~SImGuiEditorWidget()
{
}

void SImGuiEditorWidget::Construct(const FArguments& InArgs)
{
	SetCanTick(true); // Ensure the widget updates
	SetVisibility(EVisibility::HitTestInvisible); // Ensures the widget is interactive but doesn't block transparency
}

void SImGuiEditorWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	if (const TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared()))
	{
		if (const TSharedPtr<FImGuiContext> WindowContext = ImGuiEditorWidgetUtil::FindOrCreateWindowContext(ParentWindow.ToSharedRef()))
		{
			Context = WindowContext; // otherwise keep the previous context while docking uses temporary windows
		}
	}

	// Contexts begin / end their frames automatically. Skip if not within a frame, or if we already drew this frame
	// (modal dialogs and slow tasks tick Slate without starting a new frame).
	ImGui::FScopedContext ScopedContext(Context);
	if (!ScopedContext || ImGui::GetFrameCount() == LastDrawnFrame)
	{
		return;
	}
	LastDrawnFrame = ImGui::GetFrameCount();

	// The mouse is over another window: don't let open ImGui popups capture clicks meant for that window
	if (!ImGui::IsMousePosValid())
	{
		ImGui::SetNextFrameWantCaptureMouse(false);
	}

	// Fill this widget with an ImGui window, kept on this Slate window's viewport
	ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID);
	ImGui::SetNextWindowPos(ImVec2(AllottedGeometry.GetAbsolutePosition()));
	ImGui::SetNextWindowSize(ImVec2(AllottedGeometry.GetAbsoluteSize()));

	ImGui::Begin(TCHAR_TO_UTF8(*FString::Printf(TEXT("##ImGuiEditorWidget_%p"), this)), nullptr, WindowFlags);
	ImGuiUpdate();
	ImGui::End();
}

void SImGuiEditorWidget::ImGuiUpdate()
{
	ImGui::Text("Subclass this widget and override \n SImGuiEditorWidget::ImGuiUpdate to draw ImGui on it!");
}
