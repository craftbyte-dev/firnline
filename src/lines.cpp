#include "firnline/lines.hpp"

#include <fstream>
#include <iterator>

#include "firnline/error.hpp"

namespace firn::text {

std::vector<Line> lines(std::string_view all) {
    if (all.size() >= 3 && static_cast<unsigned char>(all[0]) == 0xEF &&
        static_cast<unsigned char>(all[1]) == 0xBB && static_cast<unsigned char>(all[2]) == 0xBF) {
        all.remove_prefix(3);
    }
    std::vector<Line> out;
    int number = 0;
    std::size_t start = 0;
    while (start < all.size()) {
        auto end = all.find('\n', start);
        if (end == std::string_view::npos) {
            end = all.size();
        }
        out.push_back({++number, all.substr(start, end - start)});
        start = end + 1;
    }
    return out;
}

std::string read_all(std::istream& in) {
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::string read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot open " + path.string());
    }
    return read_all(in);
}

}  // namespace firn::text
