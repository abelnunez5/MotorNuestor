#pragma once
#include <string>

#include "Panel.h"

class Application;

class PanelAssets : public Panel {
public:
    explicit PanelAssets(Application& app) : Panel("Assets"), app(app) {}

    static const std::string& GetSelectedAsset() { return selectedFile; }

protected:
    void DrawContent() override;

private:
    void DrawFolderTree(const std::string& folder);
    void DrawFolderContent();
    void OpenAsset(const std::string& path);
    void DrawDeletePopup();

    Application& app;
    std::string currentFolder = "Assets";
    inline static std::string selectedFile;
    std::string fileToDelete;
};
