#include "firnline/layer.hpp"

#include <format>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

std::string size_text(double mm) {
    return std::format("{:g}", mm);
}

}  // namespace

GrainSize GrainSize::parse(std::string_view s) {
    std::string_view t = text::trim(s);
    auto fail = [&](const std::string& why) -> GrainSize {
        throw InputError("grain size '" + std::string(s) + "' " + why);
    };
    auto dash = t.find('-', 1);
    if (dash == std::string_view::npos) {
        auto v = text::number(t);
        if (!v) {
            return fail("is not a number of millimetres");
        }
        if (*v <= 0) {
            return fail("must be above zero");
        }
        return {*v, *v};
    }
    auto a = text::number(t.substr(0, dash));
    auto b = text::number(t.substr(dash + 1));
    if (!a || !b) {
        return fail("is not a range such as 0.5-1");
    }
    if (*a <= 0 || *b < *a) {
        return fail("must run from a smaller size above zero to a larger one");
    }
    return {*a, *b};
}

std::string GrainSize::code() const {
    if (smallest == largest) {
        return size_text(smallest);
    }
    return size_text(smallest) + "-" + size_text(largest);
}

std::string Layer::grain_code() const {
    if (!secondary) {
        return form.code();
    }
    return form.code() + "/" + secondary->code();
}

}  // namespace firn
