#pragma once

#include "Panel.h"

class Application;

class PanelToolbar : public Panel{

public:
	explicit PanelToolbar(Application& app) : Panel("Toolbar"), app(app) {}

protected:
	void DrawContent() override;
	ImGuiWindowFlags WindowFlags() const override 
	{ 
		return ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
	}

private:
	Application& app;
};

