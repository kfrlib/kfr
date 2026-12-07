#pragma once

#include "../dft/reference_dft.hpp"
#include "../dsp/units.hpp"
#include "../math/complex_math.hpp"
#include "../thirdparty/stb/stb_image_write.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#if !defined(KFR_OS_APPLE)
#include <filesystem>
#endif
#include <fstream>
#include <iomanip>
#include <limits>
#include <optional>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Minimal dependency-free SVG plotting used by KFR examples and documentation.
//
// Light gray figure background, white axes, black frame, gray grid, outward ticks,
// DejaVu Sans 10 px labels, and compact margins with sensible tick selection.
namespace kfr::svg
{

enum class Scale
{
    linear,
    logarithmic
};

/// How tick labels of an axis are formatted
enum class TickFormat
{
    automatic, ///< plain numbers (fixed number of decimals chosen from the tick step)
    frequency ///< values in Hz: 500, 1kHz, 24kHz
};

struct Point
{
    double x;
    double y;
};

struct Series
{
    std::string label;
    std::vector<Point> points;
    std::string color = "#0072bd";
    bool dots         = false;
};

struct PlotOptions
{
    std::string title   = "Plot";
    std::string x_label = "X";
    std::string y_label = "Y";
    int width           = 864;
    int height          = 432;
    Scale x_scale       = Scale::linear;
    Scale y_scale       = Scale::linear;
    TickFormat x_format = TickFormat::automatic;
    std::optional<double> x_min;
    std::optional<double> x_max;
    std::optional<double> y_min;
    std::optional<double> y_max;
};

namespace detail
{

// Geometry (in SVG user units, 1 unit = 1 px = 1 pt of the matplotlib output)
inline constexpr double font_size            = 10.0;
inline constexpr double title_font_size      = 16.0;
inline constexpr double title_baseline       = 33.76;
inline constexpr double title_height         = 62.0; // space above the axes when there is a title
inline constexpr double outer_pad            = 10.8; // matplotlib tight_layout pad
inline constexpr double tick_length          = 3.5;
inline constexpr double tick_pad             = 3.5;
inline constexpr double label_pad            = 4.0;
inline constexpr double xtick_baseline       = 14.6; // axes bottom -> tick label baseline
inline constexpr double xlabel_baseline      = 28.28; // axes bottom -> x label baseline
inline constexpr double bottom_with_label    = 41.96;
inline constexpr double bottom_without_label = 28.4;
inline constexpr double line_width           = 1.4;
inline constexpr double frame_width          = 0.8;

inline constexpr const char* minus_sign        = "\xE2\x88\x92"; // U+2212, as used by matplotlib
inline constexpr const char* figure_background = "#f0f0f0";
inline constexpr const char* grid_color        = "#777777";

struct Margins
{
    double left;
    double right;
    double top;
    double bottom;
};

struct Tick
{
    double value;
    std::string label; // empty: grid line and tick mark only
};

inline std::string escape_xml(const std::string& value)
{
    std::string escaped;
    escaped.reserve(value.size());
    for (char ch : value)
    {
        switch (ch)
        {
        case '&':
            escaped += "&amp;";
            break;
        case '<':
            escaped += "&lt;";
            break;
        case '>':
            escaped += "&gt;";
            break;
        case '"':
            escaped += "&quot;";
            break;
        case '\'':
            escaped += "&apos;";
            break;
        default:
            escaped += ch;
            break;
        }
    }
    return escaped;
}

// Compact coordinate formatting: at most 2 decimals, no trailing zeros, never "-0"
inline std::string number(double value)
{
    if (!std::isfinite(value) || !(std::abs(value) >= 0.005))
        return "0";
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    std::string result(buffer);
    for (char& ch : result)
        if (ch == ',')
            ch = '.';
    if (result.find('.') != std::string::npos)
    {
        while (result.back() == '0')
            result.pop_back();
        if (result.back() == '.')
            result.pop_back();
    }
    return result;
}

// Number with a fixed number of decimals, typographic minus and no negative zero
inline std::string format_value(double value, int decimals)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    std::string result(buffer);
    for (char& ch : result)
        if (ch == ',')
            ch = '.';
    if (!result.empty() && result.front() == '-')
    {
        const bool nonzero =
            std::any_of(result.begin() + 1, result.end(), [](char ch) { return ch >= '1' && ch <= '9'; });
        result = nonzero ? std::string(minus_sign) + result.substr(1) : result.substr(1);
    }
    return result;
}

// Smallest number of decimals that represents `step` exactly enough (0.025 -> 3, 5 -> 0)
inline int decimals_for(double step)
{
    step          = std::abs(step);
    double scaled = step;
    for (int decimals = 0; decimals <= 9; ++decimals, scaled *= 10.0)
        if (std::abs(scaled - std::round(scaled)) <= 1e-6 * std::max(1.0, scaled))
            return decimals;
    return 9;
}

// Approximate advance width of DejaVu Sans (the matplotlib default font), in px
inline double text_width(const std::string& text, double size = font_size)
{
    double width = 0.0;
    for (unsigned char ch : text)
    {
        if ((ch & 0xC0) == 0x80) // UTF-8 continuation byte
            continue;
        if (ch == 0xE2) // U+2212 minus
            width += 0.838;
        else if (ch >= 0xC0)
            width += 0.6;
        else if (ch >= '0' && ch <= '9')
            width += 0.636;
        else
            switch (ch)
            {
            case '.':
            case ',':
            case ':':
            case ' ':
                width += 0.318;
                break;
            case '-':
                width += 0.361;
                break;
            case '+':
                width += 0.838;
                break;
            case 'k':
                width += 0.579;
                break;
            case 'H':
                width += 0.752;
                break;
            case 'z':
                width += 0.525;
                break;
            case 'e':
                width += 0.615;
                break;
            default:
                width += 0.6;
                break;
            }
    }
    return width * size;
}

inline bool valid_value(double value, Scale scale)
{
    return std::isfinite(value) && (scale == Scale::linear || value > 0.0);
}

inline double transform(double value, Scale scale)
{
    return scale == Scale::logarithmic ? std::log10(value) : value;
}

inline std::string frequency_label(double hz)
{
    if (hz == 0.0)
        return "0";
    if (std::abs(hz) < 1000.0)
        return format_value(hz, decimals_for(hz));
    const double khz = hz / 1000.0;
    return format_value(khz, decimals_for(khz)) + "kHz";
}

inline std::string plain_label(double value)
{
    if (value == 0.0)
        return "0";
    const double magnitude = std::abs(value);
    if (magnitude >= 1e6 || magnitude < 1e-3)
    {
        char buffer[64];
        std::snprintf(buffer, sizeof(buffer), "%.0e", value);
        return buffer;
    }
    return format_value(value, decimals_for(value));
}

// matplotlib-like "nice" ticks: step is 1, 2, 2.5, 5 or 10 times a power of ten and there are at most
// `max_bins` intervals
inline std::vector<Tick> linear_ticks(double minimum, double maximum, int max_bins, TickFormat format)
{
    std::vector<Tick> result;
    const double raw_step = (maximum - minimum) / std::max(1, max_bins);
    if (!(raw_step > 0.0) || !std::isfinite(raw_step))
        return result;
    const double magnitude = std::pow(10.0, std::floor(std::log10(raw_step)));
    double step            = 10.0 * magnitude;
    for (double multiplier : { 1.0, 2.0, 2.5, 5.0, 10.0 })
    {
        if (multiplier * magnitude >= raw_step * (1.0 - 1e-9))
        {
            step = multiplier * magnitude;
            break;
        }
    }
    const long long first = static_cast<long long>(std::ceil(minimum / step - 1e-9));
    const long long last  = static_cast<long long>(std::floor(maximum / step + 1e-9));
    const bool khz =
        format == TickFormat::frequency && std::max(std::abs(minimum), std::abs(maximum)) >= 1000.0;
    const int decimals = decimals_for(step);
    for (long long k = first; k <= last && result.size() < 64; ++k)
    {
        double value = static_cast<double>(k) * step; // no accumulated rounding error
        if (std::abs(value) < step * 1e-9)
            value = 0.0;
        result.push_back({ value, format == TickFormat::frequency
                                      ? (khz ? frequency_label(value) : format_value(value, decimals))
                                      : format_value(value, decimals) });
    }
    return result;
}

// Decades are labelled, 2..9 multiples only get a grid line (like matplotlib's log minor grid)
inline std::vector<Tick> log_ticks(double minimum, double maximum, TickFormat format)
{
    std::vector<Tick> result;
    const double decades = std::log10(maximum / minimum);
    const int first      = static_cast<int>(std::floor(std::log10(minimum) + 1e-12));
    const int last       = static_cast<int>(std::ceil(std::log10(maximum) - 1e-12));
    for (int exponent = first; exponent <= last && result.size() < 400; ++exponent)
    {
        const double decade = std::pow(10.0, exponent);
        for (int multiplier = 1; multiplier <= 9; ++multiplier)
        {
            const double value = multiplier * decade;
            if (value < minimum * (1.0 - 1e-9) || value > maximum * (1.0 + 1e-9))
                continue;
            const bool labelled = multiplier == 1 || (decades < 1.5 && (multiplier == 2 || multiplier == 5));
            std::string label;
            if (labelled)
                label = format == TickFormat::frequency ? frequency_label(value) : plain_label(value);
            result.push_back({ value, std::move(label) });
        }
    }
    if (format == TickFormat::frequency && !result.empty() &&
        std::abs(result.back().value - maximum) > maximum * 1e-9)
        result.push_back({ maximum, frequency_label(maximum) }); // e.g. the Nyquist frequency, "24kHz"
    return result;
}

inline std::vector<Tick> make_ticks(double minimum, double maximum, Scale scale, TickFormat format,
                                    double length, bool horizontal)
{
    const int max_bins      = std::clamp(static_cast<int>(length / (horizontal ? 40.0 : 30.0)), 1, 9);
    std::vector<Tick> ticks = scale == Scale::logarithmic ? log_ticks(minimum, maximum, format)
                                                          : linear_ticks(minimum, maximum, max_bins, format);
    if (horizontal)
    {
        // Drop labels that would overlap, preferring the rightmost ones
        double limit      = std::numeric_limits<double>::infinity();
        const double span = transform(maximum, scale) - transform(minimum, scale);
        for (std::size_t index = ticks.size(); index-- > 0;)
        {
            Tick& tick = ticks[index];
            if (tick.label.empty())
                continue;
            const double position =
                (transform(tick.value, scale) - transform(minimum, scale)) / span * length;
            const double half = text_width(tick.label) / 2.0;
            if (position + half > limit - 4.0)
                tick.label.clear();
            else
                limit = position - half;
        }
    }
    return ticks;
}

inline std::pair<double, double> padded_range(double minimum, double maximum, Scale scale)
{
    if (minimum == maximum)
    {
        if (scale == Scale::logarithmic)
            return { minimum / 1.1, maximum * 1.1 };
        const double padding = std::max(std::abs(minimum) * 0.05, 1.0);
        return { minimum - padding, maximum + padding };
    }
    if (scale == Scale::linear)
    {
        const double padding = (maximum - minimum) * 0.05;
        return { minimum - padding, maximum + padding };
    }
    const double ratio = std::pow(maximum / minimum, 0.05);
    return { minimum / ratio, maximum * ratio };
}

inline void validate_range(const std::pair<double, double>& range, Scale scale)
{
    if (!std::isfinite(range.first) || !std::isfinite(range.second) || range.first >= range.second ||
        (scale == Scale::logarithmic && range.first <= 0.0))
        throw std::invalid_argument(
            "Axis limits must be finite, increasing, and positive for logarithmic axes");
}

inline void validate_canvas(int width, int height)
{
    if (width < 320 || height < 240)
        throw std::invalid_argument("SVG plot dimensions must be at least 320 by 240");
}

inline void open_svg(std::ostream& output, int width, int height, const std::string& title)
{
    output << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << width << "pt\" height=\"" << height
           << "pt\" viewBox=\"0 0 " << width << ' ' << height << "\" version=\"1.1\">\n"
           << "<title>" << escape_xml(title) << "</title>\n"
           << "<style>text{font-family:'DejaVu Sans',Verdana,Arial,sans-serif;font-size:" << font_size
           << "px;fill:#000}path,rect{stroke-linejoin:round}</style>\n"
           << "<rect width=\"" << width << "\" height=\"" << height << "\" fill=\"" << figure_background
           << "\"/>\n";
}

inline void write_title(std::ostream& output, int width, const std::string& title)
{
    if (!title.empty())
        output << "<text x=\"" << number(width / 2.0) << "\" y=\"" << number(title_baseline)
               << "\" text-anchor=\"middle\" style=\"font-size:" << title_font_size << "px\">"
               << escape_xml(title) << "</text>\n";
}

inline void close_svg(std::ostream& output) { output << "</svg>\n"; }

#if defined(KFR_OS_APPLE)
using output_path = std::string;
#else
using output_path = std::filesystem::path;
#endif

inline std::ofstream open_file(const output_path& path)
{
#if !defined(KFR_OS_APPLE)
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());
#endif
    std::ofstream output(path, std::ios::binary);
    if (!output)
        throw std::runtime_error("Unable to open SVG output file");
    return output;
}

struct Rgb
{
    int red;
    int green;
    int blue;
};

inline constexpr std::array<Rgb, 9> heat_palette = {
    Rgb{ 0, 0, 0 },     Rgb{ 19, 2, 70 },     Rgb{ 81, 2, 110 },    Rgb{ 158, 3, 121 },  Rgb{ 214, 3, 62 },
    Rgb{ 252, 77, 33 }, Rgb{ 253, 201, 103 }, Rgb{ 243, 250, 184 }, Rgb{ 255, 255, 255 }
};

inline std::string hex_color(const Rgb& color)
{
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "#%02x%02x%02x", color.red, color.green, color.blue);
    return buffer;
}

inline Rgb rgb_for(double value, double minimum, double maximum)
{
    const double position =
        std::clamp((value - minimum) / (maximum - minimum), 0.0, 1.0) * (heat_palette.size() - 1);
    const std::size_t index = std::min(static_cast<std::size_t>(position), heat_palette.size() - 2);
    const double blend      = position - static_cast<double>(index);
    const auto channel      = [blend](int first, int second)
    { return static_cast<int>(std::lround(first + blend * (second - first))); };
    return { channel(heat_palette[index].red, heat_palette[index + 1].red),
             channel(heat_palette[index].green, heat_palette[index + 1].green),
             channel(heat_palette[index].blue, heat_palette[index + 1].blue) };
}

inline std::string base64_encode(const std::vector<unsigned char>& data)
{
    static constexpr char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    result.reserve((data.size() + 2) / 3 * 4);
    for (std::size_t i = 0; i < data.size(); i += 3)
    {
        const bool has1            = i + 1 < data.size();
        const bool has2            = i + 2 < data.size();
        const std::uint32_t triple = (std::uint32_t(data[i]) << 16) |
                                     (std::uint32_t(has1 ? data[i + 1] : 0) << 8) |
                                     std::uint32_t(has2 ? data[i + 2] : 0);
        result += table[(triple >> 18) & 63];
        result += table[(triple >> 12) & 63];
        result += has1 ? table[(triple >> 6) & 63] : '=';
        result += has2 ? table[triple & 63] : '=';
    }
    return result;
}

// RGB pixels encoded as PNG in a base64 data URI
inline std::string png_data_uri(const std::vector<unsigned char>& rgb, int width, int height)
{
    std::vector<unsigned char> png;
    const int ok = stbi_write_png_to_func(
        [](void* context, void* data, int size)
        {
            auto& out         = *static_cast<std::vector<unsigned char>*>(context);
            const auto* bytes = static_cast<const unsigned char*>(data);
            out.insert(out.end(), bytes, bytes + size);
        },
        &png, width, height, 3, rgb.data(), width * 3);
    if (ok == 0)
        throw std::runtime_error("Unable to encode spectrogram PNG");
    return "data:image/png;base64," + base64_encode(png);
}

inline double max_label_width(const std::vector<Tick>& ticks)
{
    double width = 0.0;
    for (const Tick& tick : ticks)
        width = std::max(width, text_width(tick.label));
    return width;
}

// Position of a tick label's right edge beyond the right edge of the axes (>= 0)
inline double right_overhang(const std::vector<Tick>& ticks, double minimum, double maximum, Scale scale,
                             double length)
{
    double overhang = 0.0;
    for (const Tick& tick : ticks)
    {
        if (tick.label.empty())
            continue;
        const double position = (transform(tick.value, scale) - transform(minimum, scale)) /
                                (transform(maximum, scale) - transform(minimum, scale)) * length;
        overhang              = std::max(overhang, position + text_width(tick.label) / 2.0 - length);
    }
    return overhang;
}

// Draws grid lines, outward tick marks and tick labels for both axes of an axes rectangle
template <class MapX, class MapY>
inline void draw_grid_and_ticks(std::ostream& output, double x0, double y0, double width, double height,
                                const std::vector<Tick>& x_ticks, const std::vector<Tick>& y_ticks,
                                MapX map_x, MapY map_y)
{
    const double x1 = x0 + width;
    const double y1 = y0 + height;
    std::ostringstream grid;
    std::ostringstream marks;
    std::ostringstream labels;
    for (const Tick& tick : x_ticks)
    {
        const std::string x = number(map_x(tick.value));
        grid << "M" << x << ' ' << number(y0) << 'V' << number(y1);
        marks << "M" << x << ' ' << number(y1) << 'V' << number(y1 + tick_length);
        if (!tick.label.empty())
            labels << "<text x=\"" << x << "\" y=\"" << number(y1 + xtick_baseline)
                   << "\" text-anchor=\"middle\">" << escape_xml(tick.label) << "</text>\n";
    }
    for (const Tick& tick : y_ticks)
    {
        const std::string y = number(map_y(tick.value));
        grid << "M" << number(x0) << ' ' << y << 'H' << number(x1);
        marks << "M" << number(x0) << ' ' << y << 'H' << number(x0 - tick_length);
        if (!tick.label.empty())
            labels << "<text x=\"" << number(x0 - tick_length - tick_pad) << "\" y=\""
                   << number(map_y(tick.value) + 3.6) << "\" text-anchor=\"end\">" << escape_xml(tick.label)
                   << "</text>\n";
    }
    output << "<path d=\"" << grid.str() << "\" fill=\"none\" stroke=\"" << grid_color
           << "\" stroke-width=\"0.8\"/>\n"
           << "<path d=\"" << marks.str() << "\" fill=\"none\" stroke=\"#000\" stroke-width=\"0.8\"/>\n"
           << labels.str();
}

inline void draw_axes_labels(std::ostream& output, double x0, double y0, double width, double height,
                             const std::string& x_label, const std::string& y_label, double y_tick_width)
{
    if (!x_label.empty())
        output << "<text x=\"" << number(x0 + width / 2.0) << "\" y=\""
               << number(y0 + height + xlabel_baseline) << "\" text-anchor=\"middle\">" << escape_xml(x_label)
               << "</text>\n";
    if (!y_label.empty())
        output << "<text transform=\"translate("
               << number(x0 - tick_length - tick_pad - y_tick_width - label_pad + 1.0) << ' '
               << number(y0 + height / 2.0) << ") rotate(-90)\" text-anchor=\"middle\">"
               << escape_xml(y_label) << "</text>\n";
}

} // namespace detail

class Figure;

class Plot
{
public:
    explicit Plot(PlotOptions options = {}) : options_(std::move(options)) {}

    void add_series(Series series) { series_.push_back(std::move(series)); }

    void write_svg(std::ostream& output) const
    {
        detail::validate_canvas(options_.width, options_.height);
        const bool has_title = !options_.title.empty();
        const double width   = options_.width;
        const double height  = options_.height;

        // Margins depend on tick labels and tick labels on the axes size: two passes converge
        double axes_width  = width - 90.0;
        double axes_height = height - (has_title ? detail::title_height : 15.0) - 42.0;
        Prepared prepared;
        for (int pass = 0; pass < 2; ++pass)
        {
            prepared    = prepare(axes_width, axes_height, has_title);
            axes_width  = width - prepared.margins.left - prepared.margins.right;
            axes_height = height - prepared.margins.top - prepared.margins.bottom;
            if (axes_width <= 0.0 || axes_height <= 0.0)
                throw std::invalid_argument("SVG plot is too small for its labels");
        }

        detail::open_svg(output, options_.width, options_.height, options_.title);
        detail::write_title(output, options_.width, options_.title);
        write_axes(output, prepared.margins.left, prepared.margins.top, axes_width, axes_height, prepared,
                   "plot-area-0");
        detail::close_svg(output);
    }

    void save_svg(const detail::output_path& path) const
    {
        auto output = detail::open_file(path);
        write_svg(output);
        if (!output)
            throw std::runtime_error("Failed while writing SVG output file");
    }

private:
    friend class Figure;

    struct Prepared
    {
        std::pair<double, double> x_range{ 0.0, 1.0 };
        std::pair<double, double> y_range{ 0.0, 1.0 };
        std::vector<detail::Tick> x_ticks;
        std::vector<detail::Tick> y_ticks;
        double y_tick_width = 0.0;
        detail::Margins margins{ 0, 0, 0, 0 };
    };

    // Resolves axis ranges and ticks for the given axes size and computes the margins they need
    Prepared prepare(double axes_width, double axes_height, bool has_title) const
    {
        if (series_.empty())
            throw std::invalid_argument("An SVG plot needs at least one series");

        double x_low  = std::numeric_limits<double>::infinity();
        double x_high = -std::numeric_limits<double>::infinity();
        double y_low  = std::numeric_limits<double>::infinity();
        double y_high = -std::numeric_limits<double>::infinity();
        for (const Series& series : series_)
        {
            for (const Point& point : series.points)
            {
                if (!detail::valid_value(point.x, options_.x_scale) ||
                    !detail::valid_value(point.y, options_.y_scale))
                    continue;
                x_low  = std::min(x_low, point.x);
                x_high = std::max(x_high, point.x);
                y_low  = std::min(y_low, point.y);
                y_high = std::max(y_high, point.y);
            }
        }
        if (!std::isfinite(x_low) || !std::isfinite(y_low))
            throw std::invalid_argument("Plot series contain no finite points for the selected axis scales");

        // Only the sides that were not given explicitly are padded
        const auto automatic_x = detail::padded_range(x_low, x_high, options_.x_scale);
        const auto automatic_y = detail::padded_range(y_low, y_high, options_.y_scale);
        Prepared result;
        result.x_range = { options_.x_min.value_or(automatic_x.first),
                           options_.x_max.value_or(automatic_x.second) };
        result.y_range = { options_.y_min.value_or(automatic_y.first),
                           options_.y_max.value_or(automatic_y.second) };
        detail::validate_range(result.x_range, options_.x_scale);
        detail::validate_range(result.y_range, options_.y_scale);

        result.x_ticks = detail::make_ticks(result.x_range.first, result.x_range.second, options_.x_scale,
                                            options_.x_format, axes_width, true);
        result.y_ticks = detail::make_ticks(result.y_range.first, result.y_range.second, options_.y_scale,
                                            TickFormat::automatic, axes_height, false);
        result.y_tick_width = detail::max_label_width(result.y_ticks);

        detail::Margins& margins = result.margins;
        margins.left             = detail::outer_pad +
                                   (options_.y_label.empty() ? 0.0 : detail::font_size + detail::label_pad) +
                                   result.y_tick_width + detail::tick_length + detail::tick_pad;
        margins.right =
            detail::outer_pad + detail::right_overhang(result.x_ticks, result.x_range.first,
                                                       result.x_range.second, options_.x_scale, axes_width);
        margins.top    = has_title ? detail::title_height : detail::outer_pad + 4.0;
        margins.bottom = options_.x_label.empty() ? detail::bottom_without_label : detail::bottom_with_label;
        return result;
    }

    // Draws the axes rectangle (x, y, width, height) with all its content in absolute coordinates
    void write_axes(std::ostream& output, double x, double y, double width, double height,
                    const Prepared& prepared, const std::string& clip_id) const
    {
        const auto map_x = [&](double value)
        {
            const double first = detail::transform(prepared.x_range.first, options_.x_scale);
            const double last  = detail::transform(prepared.x_range.second, options_.x_scale);
            return x + (detail::transform(value, options_.x_scale) - first) / (last - first) * width;
        };
        const auto map_y = [&](double value)
        {
            const double first = detail::transform(prepared.y_range.first, options_.y_scale);
            const double last  = detail::transform(prepared.y_range.second, options_.y_scale);
            return y + height -
                   (detail::transform(value, options_.y_scale) - first) / (last - first) * height;
        };

        output << "<rect x=\"" << detail::number(x) << "\" y=\"" << detail::number(y) << "\" width=\""
               << detail::number(width) << "\" height=\"" << detail::number(height) << "\" fill=\"#fff\"/>\n";
        detail::draw_grid_and_ticks(output, x, y, width, height, prepared.x_ticks, prepared.y_ticks, map_x,
                                    map_y);

        output << "<clipPath id=\"" << clip_id << "\"><rect x=\"" << detail::number(x) << "\" y=\""
               << detail::number(y) << "\" width=\"" << detail::number(width) << "\" height=\""
               << detail::number(height) << "\"/></clipPath>\n"
               << "<g clip-path=\"url(#" << clip_id << ")\">\n";
        for (const Series& series : series_)
        {
            output << "<path fill=\"none\" stroke=\"" << detail::escape_xml(series.color)
                   << "\" stroke-width=\"" << detail::line_width << "\" d=\"";
            bool drawing = false;
            for (const Point& point : series.points)
            {
                if (!detail::valid_value(point.x, options_.x_scale) ||
                    !detail::valid_value(point.y, options_.y_scale))
                {
                    drawing = false;
                    continue;
                }
                output << (drawing ? 'L' : 'M') << detail::number(map_x(point.x)) << ' '
                       << detail::number(map_y(point.y));
                drawing = true;
            }
            output << "\"/>\n";
            if (series.dots)
            {
                for (const Point& point : series.points)
                {
                    if (detail::valid_value(point.x, options_.x_scale) &&
                        detail::valid_value(point.y, options_.y_scale))
                        output << "<circle cx=\"" << detail::number(map_x(point.x)) << "\" cy=\""
                               << detail::number(map_y(point.y)) << "\" r=\"2\" fill=\""
                               << detail::escape_xml(series.color) << "\"/>\n";
                }
            }
        }
        output << "</g>\n"
               << "<rect x=\"" << detail::number(x) << "\" y=\"" << detail::number(y) << "\" width=\""
               << detail::number(width) << "\" height=\"" << detail::number(height)
               << "\" fill=\"none\" stroke=\"#000\" stroke-width=\"" << detail::frame_width << "\"/>\n";
        detail::draw_axes_labels(output, x, y, width, height, options_.x_label, options_.y_label,
                                 prepared.y_tick_width);
        write_legend(output, x + width, y);
    }

    // matplotlib-style legend in the upper right corner of the axes
    void write_legend(std::ostream& output, double right, double top) const
    {
        std::size_t count = 0;
        double text       = 0.0;
        for (const Series& item : series_)
        {
            if (item.label.empty())
                continue;
            ++count;
            text = std::max(text, detail::text_width(item.label));
        }
        if (count == 0)
            return;
        const double row   = 14.5;
        const double box_w = 4.0 + 20.0 + 8.0 + text + 4.0;
        const double box_h = 8.0 + count * row + (count - 1) * 2.5;
        const double x     = right - 5.0 - box_w;
        const double y     = top + 5.0;
        output << "<rect x=\"" << detail::number(x) << "\" y=\"" << detail::number(y) << "\" width=\""
               << detail::number(box_w) << "\" height=\"" << detail::number(box_h)
               << "\" rx=\"2\" fill=\"#fff\" fill-opacity=\"0.8\" stroke=\"#ccc\" stroke-width=\"0.8\"/>\n";
        std::size_t index = 0;
        for (const Series& item : series_)
        {
            if (item.label.empty())
                continue;
            const double center = y + 4.0 + row / 2.0 + index * (row + 2.5);
            output << "<path d=\"M" << detail::number(x + 4) << ' ' << detail::number(center) << 'H'
                   << detail::number(x + 24) << "\" fill=\"none\" stroke=\"" << detail::escape_xml(item.color)
                   << "\" stroke-width=\"" << detail::line_width << "\"/>\n"
                   << "<text x=\"" << detail::number(x + 32) << "\" y=\"" << detail::number(center + 3.6)
                   << "\">" << detail::escape_xml(item.label) << "</text>\n";
            ++index;
        }
    }

    PlotOptions options_;
    std::vector<Series> series_;
};

struct FigureOptions
{
    std::string title = "Figure";
    int width         = 864;
    int height        = 432;
    int columns       = 1;
};

struct FrequencyResponseOptions
{
    std::size_t fft_size       = 1024;
    double sample_rate         = 48000.0;
    bool normalized_frequency  = false;
    bool logarithmic_frequency = false;
    bool include_phase         = false;
    bool divide_by_input_size  = false;
    bool phase_argument_auto   = false;
    std::optional<double> phase_argument; ///< group delay in samples compensated in the phase plot
    std::optional<double> magnitude_min;
    std::optional<double> magnitude_max;
};

class Figure
{
public:
    explicit Figure(FigureOptions options = {}) : options_(std::move(options)) {}

    void add_panel(Plot plot) { panels_.push_back(std::move(plot)); }

    template <typename Samples>
    void add_frequency_response(const Samples& samples, FrequencyResponseOptions options = {})
    {
        using sample_type = std::remove_cv_t<std::remove_reference_t<decltype(samples[0])>>;
        if (samples.size() == 0)
            throw std::invalid_argument("Frequency response input must not be empty");
        if (options.phase_argument_auto)
            options.phase_argument = static_cast<double>(samples.size() - 1) * 0.5;
        options.fft_size = std::max(std::bit_ceil(samples.size()), options.fft_size);
        if (options.fft_size < 2 || !std::isfinite(options.sample_rate) || options.sample_rate <= 0.0)
            throw std::invalid_argument("Frequency response requires a valid FFT size and sample rate");

        std::vector<sample_type> padded(options.fft_size, sample_type(0));
        for (std::size_t index = 0; index < samples.size(); ++index)
            padded[index] = static_cast<sample_type>(samples[index]);
        std::vector<complex<sample_type>> spectrum(options.fft_size / 2 + 1);
        reference_dft(spectrum.data(), padded.data(), options.fft_size);

        const std::size_t bins     = options.fft_size / 2;
        const double frequency_max = options.normalized_frequency ? 1.0 : options.sample_rate / 2.0;
        const double frequency_min =
            options.logarithmic_frequency ? (options.normalized_frequency ? 0.01 : 10.0) : 0.0;
        const double radians_to_degrees = 180.0 / std::acos(-1.0);
        const double divisor = options.divide_by_input_size ? static_cast<double>(samples.size()) : 1.0;
        std::vector<Point> magnitude;
        std::vector<Point> phase;
        magnitude.reserve(bins + 1);
        phase.reserve(bins + 1);
        for (std::size_t index = 0; index <= bins; ++index) // includes the Nyquist bin
        {
            const double frequency = options.normalized_frequency
                                         ? static_cast<double>(index) / static_cast<double>(bins)
                                         : static_cast<double>(index) * options.sample_rate /
                                               static_cast<double>(options.fft_size);
            const double level =
                std::max(-300.0, static_cast<double>(amp_to_dB(cabs(spectrum[index]) / divisor)));
            magnitude.push_back({ frequency, level });

            if (options.include_phase)
            {
                double phase_degrees = static_cast<double>(carg(spectrum[index])) * radians_to_degrees;
                if (options.phase_argument)
                    phase_degrees += 180.0 * *options.phase_argument * static_cast<double>(index) /
                                     static_cast<double>(bins);
                // wrap to (-180, 180] (the delay compensation above can leave this range)
                phase_degrees = std::remainder(phase_degrees, 360.0);
                if (phase_degrees <= -180.0)
                    phase_degrees += 360.0;
                phase.push_back({ frequency, phase_degrees });
            }
        }

        const Scale frequency_scale = options.logarithmic_frequency ? Scale::logarithmic : Scale::linear;
        const TickFormat frequency_format =
            options.normalized_frequency ? TickFormat::automatic : TickFormat::frequency;
        const std::string frequency_label =
            options.normalized_frequency
                ? std::string("Normalized Frequency (\xC3\x97") + "\xCF\x80 rad/sample)"
                : std::string("Frequency (Hz)");
        PlotOptions magnitude_options;
        magnitude_options.title    = "";
        magnitude_options.x_label  = frequency_label;
        magnitude_options.y_label  = "Gain (dB)";
        magnitude_options.x_scale  = frequency_scale;
        magnitude_options.x_format = frequency_format;
        magnitude_options.x_min    = frequency_min;
        magnitude_options.x_max    = frequency_max;
        magnitude_options.y_min    = options.magnitude_min;
        magnitude_options.y_max    = options.magnitude_max;
        Plot magnitude_plot(magnitude_options);
        magnitude_plot.add_series({ "", std::move(magnitude), "#0072bd", false });
        add_panel(std::move(magnitude_plot));

        if (options.include_phase)
        {
            PlotOptions phase_options;
            phase_options.title   = "";
            phase_options.x_label = frequency_label;
            phase_options.y_label =
                std::string(options.phase_argument ? "Phase shift (" : "Phase (") + "\xC2\xB0)";
            phase_options.x_scale  = frequency_scale;
            phase_options.x_format = frequency_format;
            phase_options.x_min    = frequency_min;
            phase_options.x_max    = frequency_max;
            phase_options.y_min    = -190.0;
            phase_options.y_max    = 190.0;
            Plot phase_plot(phase_options);
            phase_plot.add_series({ "", std::move(phase), "#0072bd", false });
            add_panel(std::move(phase_plot));
        }
    }

    void write_svg(std::ostream& output) const
    {
        detail::validate_canvas(options_.width, options_.height);
        if (panels_.empty())
            throw std::invalid_argument("An SVG figure needs at least one panel");
        if (options_.columns < 1)
            throw std::invalid_argument("Figure columns must be positive");

        const std::size_t columns =
            static_cast<std::size_t>(std::min<std::size_t>(options_.columns, panels_.size()));
        const std::size_t rows = (panels_.size() + columns - 1) / columns;
        const double width     = options_.width;
        const double height    = options_.height;
        const double top       = options_.title.empty() ? detail::outer_pad + 4.0 : detail::title_height;

        // Like matplotlib's tight_layout: all axes have the same size, columns/rows are as wide/tall as
        // their widest tick labels need
        std::vector<Plot::Prepared> prepared(panels_.size());
        std::vector<double> left(columns), right(columns), bottom(rows);
        double axes_width  = (width - 60.0 * columns - 20.0) / columns;
        double axes_height = (height - top - 42.0 * rows) / rows;
        for (int pass = 0; pass < 2; ++pass)
        {
            std::fill(left.begin(), left.end(), 0.0);
            std::fill(right.begin(), right.end(), 0.0);
            std::fill(bottom.begin(), bottom.end(), 0.0);
            for (std::size_t index = 0; index < panels_.size(); ++index)
            {
                prepared[index]          = panels_[index].prepare(axes_width, axes_height, false);
                const std::size_t column = index % columns;
                const std::size_t row    = index / columns;
                left[column]             = std::max(left[column], prepared[index].margins.left);
                right[column]            = std::max(right[column], prepared[index].margins.right);
                bottom[row]              = std::max(bottom[row], prepared[index].margins.bottom);
            }
            double horizontal =
                right[columns - 1]; // inner gaps are provided by the next column's left margin
            for (double value : left)
                horizontal += value;
            double vertical = top;
            for (double value : bottom)
                vertical += value;
            axes_width  = (width - horizontal) / columns;
            axes_height = (height - vertical) / rows;
            if (axes_width <= 0.0 || axes_height <= 0.0)
                throw std::invalid_argument("SVG figure is too small for its panels");
        }

        detail::open_svg(output, options_.width, options_.height, options_.title);
        detail::write_title(output, options_.width, options_.title);
        for (std::size_t index = 0; index < panels_.size(); ++index)
        {
            const std::size_t column = index % columns;
            const std::size_t row    = index / columns;
            double x                 = left[column];
            for (std::size_t c = 0; c < column; ++c)
                x += axes_width + left[c];
            double y = top;
            for (std::size_t r = 0; r < row; ++r)
                y += axes_height + bottom[r];
            panels_[index].write_axes(output, x, y, axes_width, axes_height, prepared[index],
                                      "plot-area-" + std::to_string(index));
        }
        detail::close_svg(output);
    }

    void save_svg(const detail::output_path& path) const
    {
        auto output = detail::open_file(path);
        write_svg(output);
        if (!output)
            throw std::runtime_error("Failed while writing SVG output file");
    }

private:
    FigureOptions options_;
    std::vector<Plot> panels_;
};

template <typename Samples>
void save_plot(const detail::output_path& path, const std::string& title, const Samples& samples,
               std::optional<FrequencyResponseOptions> response_options = std::nullopt, bool dots = false,
               std::size_t max_points = 8192)
{
    if (max_points == 0)
        throw std::invalid_argument("SVG plot point limit must be positive");
    std::vector<Point> points;
    points.reserve(std::min(samples.size(), max_points));
    const std::size_t stride = std::max<std::size_t>(1, (samples.size() + max_points - 1) / max_points);
    for (std::size_t index = 0; index < samples.size(); index += stride)
        points.push_back({ static_cast<double>(index), static_cast<double>(samples[index]) });
    if (!points.empty() && points.back().x != static_cast<double>(samples.size() - 1))
        points.push_back(
            { static_cast<double>(samples.size() - 1), static_cast<double>(samples[samples.size() - 1]) });

    PlotOptions sample_options;
    sample_options.title   = "";
    sample_options.x_label = "Samples";
    sample_options.y_label = "Amplitude";
    if (samples.size() > 1)
    {
        sample_options.x_min = 0.0;
        sample_options.x_max = static_cast<double>(samples.size() - 1);
    }
    Plot sample_plot(sample_options);
    sample_plot.add_series({ "", std::move(points), "#0072bd", dots });

    FigureOptions figure_options;
    figure_options.title   = title;
    figure_options.height  = response_options ? (response_options->include_phase ? 864 : 576) : 432;
    figure_options.columns = 1;
    Figure figure(figure_options);
    figure.add_panel(std::move(sample_plot));
    if (response_options)
        figure.add_frequency_response(samples, *response_options);
    figure.save_svg(path);
}

struct SpectrogramOptions
{
    std::string title   = "Spectrogram";
    std::string x_label = "Time (s)";
    std::string y_label = "Frequency (Hz)";
    int width           = 864;
    int height          = 432;
    double x_min        = 0.0;
    double x_max        = 1.0;
    double y_min        = 0.0;
    double y_max        = 24000.0;
    double value_min    = -160.0;
    double value_max    = 0.0;
};

class Spectrogram
{
public:
    Spectrogram(std::vector<std::vector<double>> values, SpectrogramOptions options = {})
        : values_(std::move(values)), options_(std::move(options))
    {
        if (values_.empty() || values_.front().empty())
            throw std::invalid_argument("A spectrogram needs at least one row and one column");
        const std::size_t columns = values_.front().size();
        if (std::any_of(values_.begin(), values_.end(),
                        [columns](const auto& row) { return row.size() != columns; }))
            throw std::invalid_argument("Spectrogram rows must have the same number of columns");
        detail::validate_canvas(options_.width, options_.height);
        if (!std::isfinite(options_.x_min) || !std::isfinite(options_.x_max) ||
            options_.x_min >= options_.x_max || !std::isfinite(options_.y_min) ||
            !std::isfinite(options_.y_max) || options_.y_min >= options_.y_max ||
            !std::isfinite(options_.value_min) || !std::isfinite(options_.value_max) ||
            options_.value_min >= options_.value_max)
            throw std::invalid_argument("Spectrogram ranges must be finite and increasing");
    }

    void write_svg(std::ostream& output) const
    {
        constexpr double bar_gap   = 12.0;
        constexpr double bar_width = 14.0;
        const bool has_title       = !options_.title.empty();
        const double width         = options_.width;
        const double height        = options_.height;

        double axes_width  = width - 150.0;
        double axes_height = height - (has_title ? detail::title_height : 15.0) - 42.0;
        std::vector<detail::Tick> x_ticks, y_ticks, bar_ticks;
        double y_tick_width = 0.0;
        double left = 0.0, right = 0.0, top = 0.0, bottom = 0.0;
        for (int pass = 0; pass < 2; ++pass)
        {
            x_ticks = detail::make_ticks(options_.x_min, options_.x_max, Scale::linear, TickFormat::automatic,
                                         axes_width, true);
            y_ticks = detail::make_ticks(options_.y_min, options_.y_max, Scale::linear, TickFormat::automatic,
                                         axes_height, false);
            bar_ticks    = detail::make_ticks(options_.value_min, options_.value_max, Scale::linear,
                                              TickFormat::automatic, axes_height, false);
            y_tick_width = detail::max_label_width(y_ticks);
            left   = detail::outer_pad +
                     (options_.y_label.empty() ? 0.0 : detail::font_size + detail::label_pad) + y_tick_width +
                     detail::tick_length + detail::tick_pad;
            right  = detail::outer_pad + bar_gap + bar_width + detail::tick_length + detail::tick_pad +
                     detail::max_label_width(bar_ticks);
            right  = std::max(right, detail::outer_pad + detail::right_overhang(x_ticks, options_.x_min,
                                                                                options_.x_max, Scale::linear,
                                                                                axes_width));
            top    = has_title ? detail::title_height : detail::outer_pad + 4.0;
            bottom = options_.x_label.empty() ? detail::bottom_without_label : detail::bottom_with_label;
            axes_width  = width - left - right;
            axes_height = height - top - bottom;
            if (axes_width <= 0.0 || axes_height <= 0.0)
                throw std::invalid_argument("Spectrogram is too small for its labels");
        }

        detail::open_svg(output, options_.width, options_.height, options_.title);
        detail::write_title(output, options_.width, options_.title);

        const double x0           = left;
        const double y0           = top;
        const std::size_t columns = values_.front().size();
        const std::size_t rows    = values_.size();

        // Image row 0 is the top, while spectrogram row 0 is the lowest frequency
        std::vector<unsigned char> pixels(columns * rows * 3);
        for (std::size_t row = 0; row < rows; ++row)
        {
            const std::vector<double>& source = values_[rows - 1 - row];
            for (std::size_t column = 0; column < columns; ++column)
            {
                const double value      = std::isfinite(source[column]) ? source[column] : options_.value_min;
                const detail::Rgb color = detail::rgb_for(value, options_.value_min, options_.value_max);
                unsigned char* pixel    = &pixels[(row * columns + column) * 3];
                pixel[0]                = static_cast<unsigned char>(color.red);
                pixel[1]                = static_cast<unsigned char>(color.green);
                pixel[2]                = static_cast<unsigned char>(color.blue);
            }
        }
        output << "<image x=\"" << detail::number(x0) << "\" y=\"" << detail::number(y0) << "\" width=\""
               << detail::number(axes_width) << "\" height=\"" << detail::number(axes_height)
               << "\" preserveAspectRatio=\"none\" style=\"image-rendering:pixelated\" href=\""
               << detail::png_data_uri(pixels, static_cast<int>(columns), static_cast<int>(rows)) << "\"/>\n";

        // Ticks, labels and frame; the grid is drawn over the image only as ticks (no grid lines)
        const auto map_x = [&](double value)
        { return x0 + (value - options_.x_min) / (options_.x_max - options_.x_min) * axes_width; };
        const auto map_y = [&](double value)
        {
            return y0 + axes_height -
                   (value - options_.y_min) / (options_.y_max - options_.y_min) * axes_height;
        };
        std::ostringstream marks;
        std::ostringstream labels;
        for (const detail::Tick& tick : x_ticks)
        {
            marks << 'M' << detail::number(map_x(tick.value)) << ' ' << detail::number(y0 + axes_height)
                  << 'V' << detail::number(y0 + axes_height + detail::tick_length);
            labels << "<text x=\"" << detail::number(map_x(tick.value)) << "\" y=\""
                   << detail::number(y0 + axes_height + detail::xtick_baseline)
                   << "\" text-anchor=\"middle\">" << detail::escape_xml(tick.label) << "</text>\n";
        }
        for (const detail::Tick& tick : y_ticks)
        {
            marks << 'M' << detail::number(x0) << ' ' << detail::number(map_y(tick.value)) << 'H'
                  << detail::number(x0 - detail::tick_length);
            labels << "<text x=\"" << detail::number(x0 - detail::tick_length - detail::tick_pad) << "\" y=\""
                   << detail::number(map_y(tick.value) + 3.6) << "\" text-anchor=\"end\">"
                   << detail::escape_xml(tick.label) << "</text>\n";
        }

        // Color bar
        const double bar_x = x0 + axes_width + bar_gap;
        output << "<defs><linearGradient id=\"colorbar\" x1=\"0\" y1=\"1\" x2=\"0\" y2=\"0\">\n";
        for (std::size_t index = 0; index < detail::heat_palette.size(); ++index)
            output << "<stop offset=\""
                   << detail::number(100.0 * static_cast<double>(index) /
                                     static_cast<double>(detail::heat_palette.size() - 1))
                   << "%\" stop-color=\"" << detail::hex_color(detail::heat_palette[index]) << "\"/>\n";
        output << "</linearGradient></defs>\n"
               << "<rect x=\"" << detail::number(bar_x) << "\" y=\"" << detail::number(y0) << "\" width=\""
               << detail::number(bar_width) << "\" height=\"" << detail::number(axes_height)
               << "\" fill=\"url(#colorbar)\" stroke=\"#000\" stroke-width=\"" << detail::frame_width
               << "\"/>\n";
        for (const detail::Tick& tick : bar_ticks)
        {
            const double y =
                y0 + axes_height -
                (tick.value - options_.value_min) / (options_.value_max - options_.value_min) * axes_height;
            marks << 'M' << detail::number(bar_x + bar_width) << ' ' << detail::number(y) << 'H'
                  << detail::number(bar_x + bar_width + detail::tick_length);
            labels << "<text x=\""
                   << detail::number(bar_x + bar_width + detail::tick_length + detail::tick_pad) << "\" y=\""
                   << detail::number(y + 3.6) << "\">" << detail::escape_xml(tick.label) << "</text>\n";
        }
        output << "<path d=\"" << marks.str() << "\" fill=\"none\" stroke=\"#000\" stroke-width=\"0.8\"/>\n"
               << labels.str() << "<rect x=\"" << detail::number(x0) << "\" y=\"" << detail::number(y0)
               << "\" width=\"" << detail::number(axes_width) << "\" height=\"" << detail::number(axes_height)
               << "\" fill=\"none\" stroke=\"#000\" stroke-width=\"" << detail::frame_width << "\"/>\n";
        detail::draw_axes_labels(output, x0, y0, axes_width, axes_height, options_.x_label, options_.y_label,
                                 y_tick_width);
        detail::close_svg(output);
    }

    void save_svg(const detail::output_path& path) const
    {
        auto output = detail::open_file(path);
        write_svg(output);
        if (!output)
            throw std::runtime_error("Failed while writing SVG output file");
    }

private:
    std::vector<std::vector<double>> values_;
    SpectrogramOptions options_;
};

} // namespace kfr::svg
