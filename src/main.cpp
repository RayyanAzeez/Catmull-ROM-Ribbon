// Extrudes a textured strip of a given width along a Catmull-Rom spline.
//
//   spline_ribbon <points.txt> <texture.png|jpg> <width> [options]

#include "App.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void printUsage(const char* exe)
{
    std::cout
        << "Usage: " << exe << " <points.txt> <texture.png|jpg> <width> [options]\n\n"
        << "  points.txt   one control point per line: \"x,y\" (also \"x y\"; a z value is ignored)\n"
        << "  texture      PNG or JPEG image tiled along the strip\n"
        << "  width        width of the strip, in the same units as the points\n\n"
        << "Options:\n"
        << "  --subdiv N            samples per span between two points (default 8)\n"
        << "  --uniform             uniform Catmull-Rom (alpha 0)\n"
        << "  --centripetal         centripetal Catmull-Rom (alpha 0.5, default)\n"
        << "  --chordal             chordal Catmull-Rom (alpha 1)\n"
        << "  --alpha A             any alpha in [0, 1]\n"
        << "  --no-trim             let the inside of tight bends overlap (no fold trimming)\n"
        << "  --size WxH           window / screenshot size (default 1280x720)\n"
        << "  --no-texture | --no-wireframe | --no-spline | --no-points\n"
        << "  --screenshot out.png  render one frame offscreen, save it, and exit\n"
        << "  --export-obj out.obj  also write the generated mesh as Wavefront OBJ\n";
}

float parseFloat(const std::string& text, const char* what)
{
    char* end = nullptr;
    const float value = std::strtof(text.c_str(), &end);
    if (text.empty() || *end != '\0' || !std::isfinite(value))
        throw std::invalid_argument(std::string(what) + " must be a number, got '" + text + "'");
    return value;
}

int parseInt(const std::string& text, const char* what)
{
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (text.empty() || *end != '\0')
        throw std::invalid_argument(std::string(what) + " must be an integer, got '" + text + "'");
    return static_cast<int>(value);
}

AppConfig parseArguments(int argc, char** argv)
{
    AppConfig config;
    int positional = 0;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&](const char* flag) -> std::string {
            if (i + 1 >= argc) throw std::invalid_argument(std::string(flag) + " needs a value");
            return argv[++i];
        };

        if (arg == "--subdiv") {
            config.subdivisions = parseInt(next("--subdiv"), "--subdiv");
            if (config.subdivisions < 1 || config.subdivisions > 128)
                throw std::invalid_argument("--subdiv must be between 1 and 128");
        } else if (arg == "--uniform") {
            config.alpha = CatmullRomSpline::kUniform;
        } else if (arg == "--centripetal") {
            config.alpha = CatmullRomSpline::kCentripetal;
        } else if (arg == "--chordal") {
            config.alpha = CatmullRomSpline::kChordal;
        } else if (arg == "--alpha") {
            config.alpha = parseFloat(next("--alpha"), "--alpha");
            if (config.alpha < 0.0f || config.alpha > 1.0f)
                throw std::invalid_argument("--alpha must be between 0 and 1");
        } else if (arg == "--size") {
            const std::string size = next("--size");
            const std::size_t x = size.find_first_of("xX");
            if (x == std::string::npos) throw std::invalid_argument("--size expects WxH, e.g. 1600x900");
            config.windowWidth = parseInt(size.substr(0, x), "width");
            config.windowHeight = parseInt(size.substr(x + 1), "height");
            if (config.windowWidth < 16 || config.windowHeight < 16 || config.windowWidth > 8192 ||
                config.windowHeight > 8192)
                throw std::invalid_argument("--size must be between 16 and 8192 on each side");
        } else if (arg == "--no-trim") {
            config.trimFolds = false;
        } else if (arg == "--no-texture") {
            config.showTexture = false;
        } else if (arg == "--no-wireframe") {
            config.showWireframe = false;
        } else if (arg == "--no-spline") {
            config.showSpline = false;
        } else if (arg == "--no-points") {
            config.showPoints = false;
        } else if (arg == "--screenshot") {
            config.screenshotPath = next("--screenshot");
        } else if (arg == "--export-obj") {
            config.objPath = next("--export-obj");
        } else if (arg.size() > 1 && arg[0] == '-' && !std::isdigit(static_cast<unsigned char>(arg[1])) &&
                   arg[1] != '.') {
            throw std::invalid_argument("unknown option '" + arg + "'");
        } else {
            switch (positional++) {
            case 0: config.pointsPath = arg; break;
            case 1: config.texturePath = arg; break;
            case 2:
                config.width = parseFloat(arg, "width");
                if (config.width <= 0.0f) throw std::invalid_argument("width must be greater than 0");
                break;
            default: throw std::invalid_argument("too many arguments ('" + arg + "')");
            }
        }
    }

    if (positional < 3) throw std::invalid_argument("expected <points.txt> <texture> <width>");
    return config;
}

} // namespace

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-h") == 0 || std::strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        }
    }

    AppConfig config;
    try {
        config = parseArguments(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n\n";
        printUsage(argv[0]);
        return 2;
    }

    try {
        App app(config);
        return app.run();
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
    }
    return 1;
}
