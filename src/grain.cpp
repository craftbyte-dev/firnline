#include "firnline/grain.hpp"

#include <array>

#include "firnline/error.hpp"
#include "firnline/text.hpp"

namespace firn {

namespace {

struct ClassInfo {
    GrainClass main;
    std::string_view code;
    std::string_view name;
};

constexpr std::array<ClassInfo, 9> classes{{
    {GrainClass::PP, "PP", "precipitation particles"},
    {GrainClass::MM, "MM", "machine made snow"},
    {GrainClass::DF, "DF", "decomposing and fragmented precipitation particles"},
    {GrainClass::RG, "RG", "rounded grains"},
    {GrainClass::FC, "FC", "faceted crystals"},
    {GrainClass::DH, "DH", "depth hoar"},
    {GrainClass::SH, "SH", "surface hoar"},
    {GrainClass::MF, "MF", "melt forms"},
    {GrainClass::IF, "IF", "ice formations"},
}};

struct SubInfo {
    GrainClass main;
    std::string_view code;
    std::string_view name;
};

constexpr std::array<SubInfo, 37> subclasses{{
    {GrainClass::PP, "co", "columns"},
    {GrainClass::PP, "nd", "needles"},
    {GrainClass::PP, "pl", "plates"},
    {GrainClass::PP, "sd", "stellars and dendrites"},
    {GrainClass::PP, "ir", "irregular crystals"},
    {GrainClass::PP, "gp", "graupel"},
    {GrainClass::PP, "hl", "hail"},
    {GrainClass::PP, "ip", "ice pellets"},
    {GrainClass::PP, "rm", "rime"},
    {GrainClass::MM, "rp", "round polycrystalline particles"},
    {GrainClass::MM, "ci", "crushed ice particles"},
    {GrainClass::DF, "dc", "partly decomposed precipitation particles"},
    {GrainClass::DF, "bk", "wind broken precipitation particles"},
    {GrainClass::RG, "sr", "small rounded particles"},
    {GrainClass::RG, "lr", "large rounded particles"},
    {GrainClass::RG, "wp", "wind packed"},
    {GrainClass::RG, "xf", "faceted rounded particles"},
    {GrainClass::FC, "so", "solid faceted particles"},
    {GrainClass::FC, "sf", "near surface faceted particles"},
    {GrainClass::FC, "xr", "rounding faceted particles"},
    {GrainClass::DH, "cp", "hollow cups"},
    {GrainClass::DH, "pr", "hollow prisms"},
    {GrainClass::DH, "ch", "chains of depth hoar"},
    {GrainClass::DH, "la", "large striated crystals"},
    {GrainClass::DH, "xr", "rounding depth hoar"},
    {GrainClass::SH, "su", "surface hoar crystals"},
    {GrainClass::SH, "cv", "cavity or crevasse hoar"},
    {GrainClass::SH, "xr", "rounding surface hoar"},
    {GrainClass::MF, "cl", "clustered rounded grains"},
    {GrainClass::MF, "pc", "rounded polycrystals"},
    {GrainClass::MF, "sl", "slush"},
    {GrainClass::MF, "cr", "melt freeze crust"},
    {GrainClass::IF, "il", "ice layer"},
    {GrainClass::IF, "ic", "ice column"},
    {GrainClass::IF, "bi", "basal ice"},
    {GrainClass::IF, "rc", "rain crust"},
    {GrainClass::IF, "sc", "sun crust"},
}};

const ClassInfo& info(GrainClass c) {
    for (const auto& i : classes) {
        if (i.main == c) {
            return i;
        }
    }
    return classes.front();
}

}  // namespace

std::string_view class_code(GrainClass c) {
    return info(c).code;
}

std::string_view class_name(GrainClass c) {
    return info(c).name;
}

GrainForm GrainForm::parse(std::string_view code) {
    std::string_view s = text::trim(code);
    if (s.size() != 2 && s.size() != 4) {
        throw InputError("unknown grain form '" + std::string(code) + "'");
    }
    for (const auto& c : classes) {
        if (!text::iequals(s.substr(0, 2), c.code)) {
            continue;
        }
        if (s.size() == 2) {
            return GrainForm(c.main);
        }
        std::string sub = text::lower(s.substr(2));
        for (const auto& sc : subclasses) {
            if (sc.main == c.main && sc.code == sub) {
                return GrainForm(c.main, sub);
            }
        }
        throw InputError("'" + std::string(s.substr(2)) + "' is not a subclass of " +
                         std::string(c.code) + " (" + std::string(c.name) + ")");
    }
    throw InputError("unknown grain form '" + std::string(code) + "'");
}

std::string GrainForm::code() const {
    return std::string(class_code(main_)) + sub_;
}

std::string_view GrainForm::name() const {
    for (const auto& sc : subclasses) {
        if (sc.main == main_ && sc.code == sub_) {
            return sc.name;
        }
    }
    return class_name(main_);
}

bool GrainForm::persistent() const noexcept {
    return main_ == GrainClass::FC || main_ == GrainClass::DH || main_ == GrainClass::SH;
}

bool GrainForm::rounding() const noexcept {
    return persistent() && sub_ == "xr";
}

}  // namespace firn
