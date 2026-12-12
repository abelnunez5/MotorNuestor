#include "PanelToolbar.h"

#include "Core/Application.h"
#include "Core/Time.h"
#include "Modules/ModuleScene.h"

namespace {
	
	bool ColoredButton(const char* label, bool highlighted, const ImVec4& base, const ImVec4& hovered, const ImVec4& active)
	{
		if (highlighted)
		{
			ImGui::PushStyleColor(ImGuiCol_Button, base);
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hovered);
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
		}

		const bool clicked = ImGui::Button(label);

		if (highlighted)
			ImGui::PopStyleColor(3);	
		
		return clicked;
	}
}

void PanelToolbar::DrawContent()
{
	ModuleScene& scene = app.GetScene();
	const bool isPlaying = Time::IsPlaying();
	const bool isPaused = Time::IsPaused();
	const bool isStopped = Time::IsStopped();

	// Play
	ImGui::BeginDisabled(isPlaying);
	if (ColoredButton("Play", isPlaying, ImVec4(0.18f, 0.55f, 0.24f, 1.0f), ImVec4(0.24f, 0.68f, 0.30f, 1.0f), ImVec4(0.14f, 0.45f, 0.19f, 1.0f)))
	{
		scene.Play();
	}
	ImGui::EndDisabled();

	ImGui::SameLine();

	// Pause / Resume
	ImGui::BeginDisabled(isStopped);
	if (ColoredButton(isPaused ? "Resume" : "Pause", isPaused, ImVec4(0.70f, 0.52f, 0.12f, 1.0f), ImVec4(0.82f, 0.62f, 0.18f, 1.0f), ImVec4(0.58f, 0.42f, 0.08f, 1.0f)))
	{
		scene.Pause();
	}
	ImGui::EndDisabled();

	ImGui::SameLine();

	// Stop
	ImGui::BeginDisabled(isStopped);
	if (ColoredButton("Stop", !isStopped, ImVec4(0.65f, 0.18f, 0.18f, 1.0f), ImVec4(0.80f, 0.25f, 0.25f, 1.0f), ImVec4(0.55f, 0.12f, 0.12f, 1.0f))) 
	{
		scene.Stop();
	}
	ImGui::EndDisabled();

	ImGui::SameLine();

	// Step (1 frame)
	if (ImGui::Button("Step"))
		scene.Step();

	ImGui::SameLine(0.0f, 20.0f);

	// Time Scale
	ImGui::TextUnformatted("Scale:");
	ImGui::SameLine();
	ImGui::SetNextItemWidth(110.0f);
	float scale = Time::TimeScale();
	if (ImGui::SliderFloat("##TimeScale", &scale, 0.0f, 4.0f, "%.2fx"))
		Time::SetTimeScale(scale);

	ImGui::SameLine();
	if (ImGui::Button("1x"))
		Time::SetTimeScale(1.0f);

	ImGui::SameLine(0.0f, 20.0f);

	const char* stateLabel = isPlaying ? "PLAYING" : (isPaused ? "PAUSED" : "STOPPED");
	ImGui::Text("[%s]  %.2fs  (%llu frames)", stateLabel, Time::GameTime(), static_cast<unsigned long long>(Time::GameFrameCount()));
}	
