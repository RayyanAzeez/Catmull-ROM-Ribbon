#include "App.h"

#include "GLApi.h"
#include "PointLoader.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "stb_image_write.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace {

const char* kVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aUV;
uniform mat4 uViewProjection;
out vec2 vUV;
void main() {
    vUV = aUV;
    gl_Position = uViewProjection * vec4(aPosition, 1.0);
}
)";

const char* kFragmentShader = R"(#version 330 core
in vec2 vUV;
out vec4 fragColor;
uniform sampler2D uTexture;
uniform int uUseTexture;
uniform vec4 uColor;
void main() {
    fragColor = (uUseTexture != 0) ? texture(uTexture, vUV) * uColor : uColor;
}
)";

// Colours picked to match the reference image.
constexpr float kBackground[3] = {0.22f, 0.22f, 0.22f};
constexpr float kWireColor[4] = {0.60f, 0.60f, 0.92f, 1.0f};
constexpr float kSplineColor[4] = {0.95f, 0.95f, 0.95f, 1.0f};
constexpr float kPointColor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
constexpr float kFirstPointColor[4] = {1.0f, 0.92f, 0.1f, 1.0f};

const char* alphaName(float alpha)
{
    if (alpha == CatmullRomSpline::kUniform) return "uniform";
    if (alpha == CatmullRomSpline::kCentripetal) return "centripetal";
    if (alpha == CatmullRomSpline::kChordal) return "chordal";
    return "custom";
}

App* appFrom(GLFWwindow* window) { return static_cast<App*>(glfwGetWindowUserPointer(window)); }

} // namespace

App::App(AppConfig config) : config_(std::move(config))
{
    // Read the input before opening a window, so a bad file fails fast.
    controlPoints_ = loadControlPoints(config_.pointsPath);
    std::cout << "Loaded " << controlPoints_.size() << " control points from "
              << config_.pointsPath << "\n";

    glfwSetErrorCallback([](int code, const char* text) {
        std::cerr << "GLFW error " << code << ": " << text << "\n";
    });
    if (!glfwInit()) throw std::runtime_error("failed to initialise GLFW");
}

App::~App()
{
    // GL objects must go before the context does.
    ribbonMesh_ = GpuMesh{};
    splineMesh_ = GpuMesh{};
    pointMesh_ = GpuMesh{};
    texture_ = Texture2D{};
    shader_ = ShaderProgram{};
    if (window_) glfwDestroyWindow(window_);
    glfwTerminate();
}

void App::createWindow(bool visible)
{
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required on macOS
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_VISIBLE, visible ? GLFW_TRUE : GLFW_FALSE);

    window_ = glfwCreateWindow(config_.windowWidth, config_.windowHeight, "Catmull-Rom ribbon",
                               nullptr, nullptr);
    if (!window_) throw std::runtime_error("could not create an OpenGL 3.3 core window");
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    std::string missing;
    if (!glapi::load(glfwGetProcAddress, missing))
        throw std::runtime_error("OpenGL functions not available:" + missing);

    std::cout << "OpenGL " << reinterpret_cast<const char*>(glGetString(GL_VERSION)) << " on "
              << reinterpret_cast<const char*>(glGetString(GL_RENDERER)) << "\n";

    glfwSetWindowUserPointer(window_, this);
    glfwSetKeyCallback(window_, [](GLFWwindow* w, int key, int, int action, int mods) {
        appFrom(w)->onKey(key, action, mods);
    });
    glfwSetMouseButtonCallback(window_, [](GLFWwindow* w, int button, int action, int) {
        appFrom(w)->onMouseButton(button, action);
    });
    glfwSetCursorPosCallback(window_, [](GLFWwindow* w, double x, double y) {
        appFrom(w)->onCursor(x, y);
    });
    glfwSetScrollCallback(window_, [](GLFWwindow* w, double, double y) {
        appFrom(w)->onScroll(y);
    });
}

int App::run()
{
    const bool offscreen = !config_.screenshotPath.empty();
    createWindow(!offscreen);

    shader_ = ShaderProgram(kVertexShader, kFragmentShader);
    texture_ = Texture2D(config_.texturePath);
    std::cout << "Loaded texture " << config_.texturePath << " (" << texture_.width() << "x"
              << texture_.height() << ")\n";

    rebuildGeometry();
    if (!config_.objPath.empty()) exportObj(config_.objPath);

    if (offscreen) {
        camera_.setViewport(config_.windowWidth, config_.windowHeight);
        fitView();
        saveScreenshot(config_.screenshotPath, config_.windowWidth, config_.windowHeight);
        return 0;
    }

    int winW = 0, winH = 0;
    glfwGetWindowSize(window_, &winW, &winH);
    camera_.setViewport(winW, winH);
    fitView();
    printControls();

    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();
        glfwGetWindowSize(window_, &winW, &winH);
        if (winW == 0 || winH == 0) continue; // minimised
        camera_.setViewport(winW, winH);

        int fbW = 0, fbH = 0;
        glfwGetFramebufferSize(window_, &fbW, &fbH);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        render(fbW, fbH);
        glfwSwapBuffers(window_);
    }
    return 0;
}

void App::rebuildGeometry()
{
    const CatmullRomSpline spline(controlPoints_, config_.alpha);
    samples_ = spline.sample(config_.subdivisions);
    ribbon_ = RibbonBuilder::build(samples_, config_.width, config_.trimFolds);
    ribbonMesh_.upload(ribbon_.vertices, ribbon_.indices);

    std::vector<Vertex> line;
    line.reserve(samples_.size());
    for (const SplineSample& s : samples_) line.push_back({s.position.x, s.position.y, 0.0f, 0.0f, 0.0f});
    splineMesh_.upload(line);

    std::vector<Vertex> points;
    points.reserve(controlPoints_.size());
    for (const Vec2& p : controlPoints_) points.push_back({p.x, p.y, 0.0f, 0.0f, 0.0f});
    pointMesh_.upload(points);

    updateTitle();
}

void App::fitView()
{
    Vec2 lo = ribbon_.boundsMin, hi = ribbon_.boundsMax;
    for (const Vec2& p : controlPoints_) {
        lo = componentMin(lo, p);
        hi = componentMax(hi, p);
    }
    camera_.fit(lo, hi);
}

void App::render(int framebufferWidth, int framebufferHeight)
{
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glClearColor(kBackground[0], kBackground[1], kBackground[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader_.use();
    shader_.setMatrix("uViewProjection", camera_.viewProjection());
    shader_.setInt("uTexture", 0);

    if (config_.showTexture) {
        texture_.bind(0);
        shader_.setInt("uUseTexture", 1);
        shader_.setColor("uColor", 1.0f, 1.0f, 1.0f, 1.0f);
        ribbonMesh_.draw(GL_TRIANGLES);
    }

    shader_.setInt("uUseTexture", 0);
    if (config_.showWireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        shader_.setColor("uColor", kWireColor[0], kWireColor[1], kWireColor[2], kWireColor[3]);
        ribbonMesh_.draw(GL_TRIANGLES);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    if (config_.showSpline) {
        shader_.setColor("uColor", kSplineColor[0], kSplineColor[1], kSplineColor[2], kSplineColor[3]);
        splineMesh_.draw(GL_LINE_STRIP);
    }
    if (config_.showPoints) {
        glPointSize(7.0f);
        shader_.setColor("uColor", kPointColor[0], kPointColor[1], kPointColor[2], kPointColor[3]);
        pointMesh_.drawRange(GL_POINTS, 1, pointMesh_.vertexCount() - 1);
        // The first point is highlighted, as in the reference image.
        shader_.setColor("uColor", kFirstPointColor[0], kFirstPointColor[1], kFirstPointColor[2],
                         kFirstPointColor[3]);
        pointMesh_.drawRange(GL_POINTS, 0, 1);
    }
}

void App::saveScreenshot(const std::string& path, int width, int height)
{
    // Render into a 4x multisampled offscreen buffer, resolve it into a plain
    // one, and read that back. This works the same with or without a visible
    // window.
    GLuint fbo[2] = {0, 0}, rbo[2] = {0, 0};
    glGenFramebuffers(2, fbo);
    glGenRenderbuffers(2, rbo);

    glBindRenderbuffer(GL_RENDERBUFFER, rbo[0]);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbo[0]);
    const bool msOk = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glBindRenderbuffer(GL_RENDERBUFFER, rbo[1]);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo[1]);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rbo[1]);
    const bool resolveOk = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 4);
    if (msOk && resolveOk) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo[0]);
        render(width, height);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo[0]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo[1]);
        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo[1]);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteRenderbuffers(2, rbo);
    glDeleteFramebuffers(2, fbo);
    if (!msOk || !resolveOk) throw std::runtime_error("could not create the offscreen framebuffer");

    stbi_flip_vertically_on_write(1); // GL rows start at the bottom
    if (!stbi_write_png(path.c_str(), width, height, 4, pixels.data(), width * 4))
        throw std::runtime_error("could not write '" + path + "'");
    std::cout << "Saved " << path << " (" << width << "x" << height << ")\n";
}

void App::exportObj(const std::string& path) const
{
    writeObj(ribbon_, path, config_.texturePath);
    std::cout << "Wrote " << path << " (" << ribbon_.vertices.size() << " vertices, "
              << ribbon_.indices.size() / 3 << " triangles)\n";
}

void App::updateTitle()
{
    if (!window_) return;
    char title[256];
    std::snprintf(title, sizeof title,
                  "Catmull-Rom ribbon  |  width %.3g  |  %d subdiv/span  |  %s  |  fold trim %s  |  %zu points, %zu tris",
                  config_.width, config_.subdivisions, alphaName(config_.alpha),
                  config_.trimFolds ? "on" : "off",
                  controlPoints_.size(), ribbon_.indices.size() / 3);
    glfwSetWindowTitle(window_, title);
}

void App::printControls()
{
    std::cout << "\nControls\n"
                 "  mouse drag / wheel   pan / zoom\n"
                 "  + / -                width up / down\n"
                 "  ] / [                more / fewer subdivisions per span\n"
                 "  1 / 2 / 3            uniform / centripetal / chordal Catmull-Rom\n"
                 "  T W S P              toggle texture / wireframe / spline / points\n"
                 "  G                    toggle trimming of folds in tight bends\n"
                 "  F                    fit view\n"
                 "  F12                  save screenshot PNG\n"
                 "  E                    export mesh as OBJ\n"
                 "  Esc                  quit\n\n";
}

void App::onKey(int key, int action, int /*mods*/)
{
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    bool rebuild = false;

    switch (key) {
    case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window_, GLFW_TRUE); break;
    case GLFW_KEY_EQUAL:
    case GLFW_KEY_KP_ADD: config_.width *= 1.1f; rebuild = true; break;
    case GLFW_KEY_MINUS:
    case GLFW_KEY_KP_SUBTRACT: config_.width = std::max(config_.width / 1.1f, 1e-4f); rebuild = true; break;
    case GLFW_KEY_RIGHT_BRACKET: config_.subdivisions = std::min(config_.subdivisions + 1, 128); rebuild = true; break;
    case GLFW_KEY_LEFT_BRACKET: config_.subdivisions = std::max(config_.subdivisions - 1, 1); rebuild = true; break;
    case GLFW_KEY_1: config_.alpha = CatmullRomSpline::kUniform; rebuild = true; break;
    case GLFW_KEY_2: config_.alpha = CatmullRomSpline::kCentripetal; rebuild = true; break;
    case GLFW_KEY_3: config_.alpha = CatmullRomSpline::kChordal; rebuild = true; break;
    case GLFW_KEY_T: if (action == GLFW_PRESS) config_.showTexture = !config_.showTexture; break;
    case GLFW_KEY_W: if (action == GLFW_PRESS) config_.showWireframe = !config_.showWireframe; break;
    case GLFW_KEY_S: if (action == GLFW_PRESS) config_.showSpline = !config_.showSpline; break;
    case GLFW_KEY_P: if (action == GLFW_PRESS) config_.showPoints = !config_.showPoints; break;
    case GLFW_KEY_G:
        if (action == GLFW_PRESS) {
            config_.trimFolds = !config_.trimFolds;
            rebuild = true;
        }
        break;
    case GLFW_KEY_F: fitView(); break;
    case GLFW_KEY_E:
        if (action == GLFW_PRESS) {
            try { exportObj("ribbon.obj"); } catch (const std::exception& e) { std::cerr << e.what() << "\n"; }
        }
        break;
    case GLFW_KEY_F12:
        if (action == GLFW_PRESS) {
            int fbW = 0, fbH = 0;
            glfwGetFramebufferSize(window_, &fbW, &fbH);
            const std::string name = "screenshot_" + std::to_string(++screenshotCounter_) + ".png";
            try { saveScreenshot(name, fbW, fbH); } catch (const std::exception& e) { std::cerr << e.what() << "\n"; }
        }
        break;
    default: break;
    }

    if (rebuild) rebuildGeometry();
}

void App::onMouseButton(int button, int action)
{
    if (button != GLFW_MOUSE_BUTTON_LEFT && button != GLFW_MOUSE_BUTTON_MIDDLE) return;
    dragging_ = (action == GLFW_PRESS);
    if (dragging_) glfwGetCursorPos(window_, &lastCursorX_, &lastCursorY_);
}

void App::onCursor(double x, double y)
{
    if (dragging_) camera_.panPixels(x - lastCursorX_, y - lastCursorY_);
    lastCursorX_ = x;
    lastCursorY_ = y;
}

void App::onScroll(double yOffset)
{
    double x = 0.0, y = 0.0;
    glfwGetCursorPos(window_, &x, &y);
    camera_.zoomAt(x, y, static_cast<float>(std::pow(1.15, -yOffset)));
}
