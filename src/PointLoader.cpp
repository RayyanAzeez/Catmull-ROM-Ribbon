#include "PointLoader.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

std::string stripComment(const std::string& line)
{
    std::size_t cut = line.find('#');
    const std::size_t slashes = line.find("//");
    if (slashes != std::string::npos && (cut == std::string::npos || slashes < cut)) cut = slashes;
    return cut == std::string::npos ? line : line.substr(0, cut);
}

} // namespace

std::vector<Vec2> loadControlPoints(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw PointFileError("cannot open points file '" + path + "'");

    std::vector<Vec2> points;
    std::string line;
    int lineNumber = 0;

    while (std::getline(file, line)) {
        ++lineNumber;

        // Skip a UTF-8 byte-order mark (Notepad adds one).
        if (lineNumber == 1 && line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);

        std::string text = stripComment(line);
        for (char& c : text)
            if (c == ',' || c == ';' || c == '\t' || c == '\r') c = ' ';

        std::istringstream in(text);
        std::vector<float> values;
        float value = 0.0f;
        while (in >> value) values.push_back(value);

        const std::string where = path + ":" + std::to_string(lineNumber);
        if (!in.eof())
            throw PointFileError(where + ": not a number in '" + line + "'");
        if (values.empty()) continue; // blank or comment-only line
        if (values.size() < 2 || values.size() > 3)
            throw PointFileError(where + ": expected 2 or 3 values (x,y[,z]), got " +
                                 std::to_string(values.size()));
        if (!std::isfinite(values[0]) || !std::isfinite(values[1]))
            throw PointFileError(where + ": coordinate is not finite");

        const Vec2 p{values[0], values[1]};
        if (!points.empty() && distance(points.back(), p) < 1e-6f) {
            std::cerr << "warning: " << where << ": duplicate of the previous point, skipped\n";
            continue;
        }
        points.push_back(p);
    }

    if (points.size() < 2)
        throw PointFileError("'" + path + "' must contain at least two distinct points (found " +
                             std::to_string(points.size()) + ")");
    return points;
}
