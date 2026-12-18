#pragma once
#include <string>

#include "Panel.h"

class Application;

class PanelAssets : public Panel {
public:
    explicit PanelAssets(Application& app) : Panel("Assets"), app(app) {}

protected:
    void DrawContent() override;

private:
    void DrawFolderTree(const std::string& folder);
    void DrawFolderContent();
    void OpenAsset(const std::string& path);
    void DrawDeletePopup();

    Application& app;
    std::string currentFolder = "Assets";
    std::string selectedFile;
    std::string fileToDelete;
};
