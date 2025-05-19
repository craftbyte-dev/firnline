#include "firnline/chart.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>
#include <vector>

#include "firnline/lemons.hpp"
#include "firnline/ram.hpp"

namespace firn {

namespace {

constexpr double margin_left = 56;
constexpr double margin_right = 120;
constexpr double margin_top = 48;
constexpr double margin_bottom = 52;
constexpr double hardest = 6;

/// A round number of degrees for the coldest end of the temperature scale.
double coldest_on_scale(const Profile& p) {
    double coldest = -5;
    for (const auto& t : p.temperatures()) {
        coldest = std::min(coldest, t.celsius);
    }
    return -5 * std::ceil(-coldest / 5);
}

/// A tick spacing in cm that gives five to ten ticks over the pit.
double height_step(double hs) {
    for (double step : {10.0, 20.0, 25.0, 50.0, 100.0}) {
        if (hs / step <= 10) {
            return step;
        }
    }
    return 200.0;
}

}  // namespace

std::string_view grain_colour(GrainClass c) {
    switch (c) {
        case GrainClass::PP:
            return "#00ff00";
        case GrainClass::MM:
            return "#ffd700";
        case GrainClass::DF:
            return "#228b22";
        case GrainClass::RG:
            return "#ffb6c1";
        case GrainClass::FC:
            return "#add8e6";
        case GrainClass::DH:
            return "#0000ff";
        case GrainClass::SH:
            return "#ff00ff";
        case GrainClass::MF:
            return "#ff0000";
        case GrainClass::IF:
            return "#00ffff";
    }
    return "#cccccc";
}

std::string xml_escape(std::string_view s) {
    std::string out;
    for (char c : s) {
        switch (c) {
            case '&':
                out += "&amp;";
                break;
            case '<':
                out += "&lt;";
                break;
            case '>':
                out += "&gt;";
                break;
            case '"':
                out += "&quot;";
                break;
            case '\'':
                out += "&apos;";
                break;
            default:
                out += c;
        }
    }
    return out;
}

void write_chart(const Profile& p, std::ostream& out, const ChartOptions& options) {
    double w = options.width;
    double h = options.height;
    double plot_w = w - margin_left - margin_right;
    double plot_h = h - margin_top - margin_bottom;
    if (plot_w < 100 || plot_h < 100) {
        throw std::invalid_argument("a chart needs room for a plot of at least 100 by 100");
    }
    double right = margin_left + plot_w;
    double bottom = margin_top + plot_h;
    auto y_of = [&](double height) { return bottom - height / p.height() * plot_h; };
    auto x_of_hardness = [&](double index) { return right - index / hardest * plot_w; };
    double cold = coldest_on_scale(p);
    auto x_of_celsius = [&](double c) { return right - c / cold * plot_w; };
    auto num = [](double v) { return std::format("{:.1f}", v); };

    out << std::format(
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"{}\" height=\"{}\" "
        "viewBox=\"0 0 {} {}\" font-family=\"sans-serif\" font-size=\"11\">\n",
        options.width, options.height, options.width, options.height);
    std::string title = p.site().name.empty() ? "Unnamed pit" : p.site().name;
    if (!p.site().date.empty()) {
        title += ", " + p.site().date;
    }
    out << std::format("  <title>{}</title>\n", xml_escape(title));
    out << std::format("  <rect x=\"0\" y=\"0\" width=\"{}\" height=\"{}\" fill=\"#ffffff\"/>\n",
                       options.width, options.height);

    out << "  <g class=\"layers\" stroke=\"#333333\" stroke-width=\"0.5\">\n";
    for (const auto& l : p.layers()) {
        double index = l.hardness ? l.hardness->index() : 0.5;
        double x = x_of_hardness(index);
        out << std::format(
            "    <rect x=\"{}\" y=\"{}\" width=\"{}\" height=\"{}\" fill=\"{}\"{}/>\n", num(x),
            num(y_of(l.top)), num(right - x), num(y_of(l.bottom) - y_of(l.top)),
            grain_colour(l.form.main()), l.hardness ? "" : " fill-opacity=\"0.4\"");
    }
    out << "  </g>\n";

    out << "  <g class=\"grains\">\n";
    for (const auto& l : p.layers()) {
        out << std::format("    <text x=\"{}\" y=\"{}\" dominant-baseline=\"middle\">{}</text>\n",
                           num(right + 6), num(y_of(l.middle())), xml_escape(l.grain_code()));
    }
    out << "  </g>\n";

    if (!p.temperatures().empty()) {
        out << "  <polyline class=\"temperature\" fill=\"none\" stroke=\"#cc0000\" "
               "stroke-width=\"1.5\" points=\"";
        bool first = true;
        for (const auto& t : p.temperatures()) {
            out << (first ? "" : " ") << num(x_of_celsius(t.celsius)) << ',' << num(y_of(t.height));
            first = false;
        }
        out << "\"/>\n";
    }

    out << "  <g class=\"tests\" fill=\"#000000\">\n";
    for (const auto& t : p.tests()) {
        if (!t.height) {
            continue;
        }
        double y = y_of(*t.height);
        out << std::format("    <path d=\"M{} {} l-8 -4 v8 z\"/>\n", num(right + 64), num(y));
        out << std::format("    <text x=\"{}\" y=\"{}\" dominant-baseline=\"middle\">{}</text>\n",
                           num(right + 68), num(y), xml_escape(t.code()));
    }
    out << "  </g>\n";

    if (p.ram() && !p.ram()->steps.empty()) {
        // The ram profile as a stepped line on the hardness scale, each step at the hardness
        // its resistance suggests.
        out << "  <polyline class=\"ram\" fill=\"none\" stroke=\"#555555\" stroke-width=\"1\" "
               "stroke-dasharray=\"4 2\" points=\"";
        bool first = true;
        for (const auto& r : ram_layers(*p.ram())) {
            double x = x_of_hardness(std::min(hardness_from_ram(r.resistance), hardest));
            for (double depth : {r.top_depth, r.bottom_depth}) {
                out << (first ? "" : " ") << num(x) << ',' << num(y_of(p.height() - depth));
                first = false;
            }
        }
        out << "\"/>\n";
    }

    out << "  <g class=\"lemons\" fill=\"#e0a800\" stroke=\"#7a5c00\">\n";
    for (const auto& i : interfaces(p)) {
        if (!i.critical()) {
            continue;
        }
        double y = y_of(i.height);
        out << std::format(
            "    <circle cx=\"{}\" cy=\"{}\" r=\"4\"><title>{} lemons at {:g} cm "
            "deep</title></circle>\n",
            num(margin_left + 8), num(y), i.sum(), i.depth);
    }
    out << "  </g>\n";

    // A legend of the grain classes in the pit, in the order the classification lists them.
    std::vector<GrainClass> present;
    for (auto c : {GrainClass::PP, GrainClass::MM, GrainClass::DF, GrainClass::RG, GrainClass::FC,
                   GrainClass::DH, GrainClass::SH, GrainClass::MF, GrainClass::IF}) {
        for (const auto& l : p.layers()) {
            if (l.form.main() == c) {
                present.push_back(c);
                break;
            }
        }
    }
    out << "  <g class=\"legend\">\n";
    for (std::size_t k = 0; k < present.size(); ++k) {
        double x = margin_left + static_cast<double>(k) * 48;
        double y = bottom + 26;
        out << std::format(
            "    <rect x=\"{}\" y=\"{}\" width=\"10\" height=\"10\" fill=\"{}\" "
            "stroke=\"#333333\" stroke-width=\"0.5\"/>\n",
            num(x), num(y), grain_colour(present[k]));
        out << std::format("    <text x=\"{}\" y=\"{}\">{}</text>\n", num(x + 14), num(y + 9),
                           class_code(present[k]));
    }
    out << "  </g>\n";

    out << "  <g class=\"axes\" stroke=\"#000000\" fill=\"none\">\n";
    out << std::format("    <rect x=\"{}\" y=\"{}\" width=\"{}\" height=\"{}\"/>\n",
                       num(margin_left), num(margin_top), num(plot_w), num(plot_h));
    out << "  </g>\n";
    out << "  <g class=\"ticks\" text-anchor=\"end\">\n";
    double step = height_step(p.height());
    for (double v = 0; v <= p.height() + 1e-9; v += step) {
        out << std::format("    <text x=\"{}\" y=\"{}\" dominant-baseline=\"middle\">{:g}</text>\n",
                           num(margin_left - 6), num(y_of(v)), v);
    }
    out << "  </g>\n";
    out << "  <g class=\"hardness\" text-anchor=\"middle\">\n";
    const char* codes[] = {"F", "4F", "1F", "P", "K", "I"};
    for (int k = 1; k <= 6; ++k) {
        out << std::format("    <text x=\"{}\" y=\"{}\">{}</text>\n", num(x_of_hardness(k)),
                           num(bottom + 18), codes[k - 1]);
    }
    out << "  </g>\n";
    out << "  <g class=\"celsius\" text-anchor=\"middle\" fill=\"#cc0000\">\n";
    for (double c = 0; c >= cold - 1e-9; c -= 5) {
        out << std::format("    <text x=\"{}\" y=\"{}\">{:g}</text>\n", num(x_of_celsius(c)),
                           num(margin_top - 8), c == 0 ? 0.0 : c);
    }
    out << "  </g>\n";
    out << std::format("  <text x=\"{}\" y=\"{}\" font-size=\"13\">{}</text>\n", num(margin_left),
                       num(margin_top - 28), xml_escape(title));
    out << "</svg>\n";
}

}  // namespace firn
