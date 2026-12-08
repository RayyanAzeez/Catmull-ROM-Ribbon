#pragma once

#include "Camera2D.h"
#include "CatmullRomSpline.h"
#include "GpuResources.h"
#include "RibbonMesh.h"

#include <string>
#include <vector>

struct GLFWwindow;

struct AppConfig {
    std::string pointsPath;
    std::string texturePath;
    float width = 1.0f;
    int subdivisions = 8;                        // samples per span
    float alpha = CatmullRomSpline::kCentripetal;
    bool trimFolds = true;                       // cut the inside of tight bends

    int windowWidth = 1280;
    int windowHeight = 720;

    bool showTexture = true;
    bool showWireframe = true;
    bool showSpline = true;
    bool showPoints = true;

    std::string screenshotPath; // non-empty: render one frame to this PNG and exit
    std::string objPath;        // non-empty: also write the mesh as OBJ
};

class App {
public:
    explicit App(AppConfig config);
    ~App();
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    int run();

private:
    void createWindow(bool visible);
    void rebuildGeometry();
    void fitView();
    void render(int framebufferWidth, int framebufferHeight);
    void saveScreenshot(const std::string& path, int width, int height);
    void exportObj(const std::string& path) const;
    void updateTitle();
    static void printControls();

    void onKey(int key, int action, int mods);
    void onMouseButton(int button, int action);
    void onCursor(double x, double y);
    void onScroll(double yOffset);

    AppConfig config_;
    std::vector<Vec2> controlPoints_;
    std::vector<SplineSample> samples_;
    MeshData ribbon_;

    GLFWwindow* window_ = nullptr;
    ShaderProgram shader_;
    Texture2D texture_;
    GpuMesh ribbonMesh_;
    GpuMesh splineMesh_;
    GpuMesh pointMesh_;
    Camera2D camera_;

    bool dragging_ = false;
    double lastCursorX_ = 0.0;
    double lastCursorY_ = 0.0;
    int screenshotCounter_ = 0;
};
