#pragma once

#include <initializer_list>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "args.hpp"
#include "firnline/density.hpp"
#include "firnline/json.hpp"
#include "firnline/profile.hpp"

namespace firn::cli {

/// The streams a command reads from and writes to.
struct Streams {
    std::istream& in;
    std::ostream& out;
};

/// How a command writes its results.
enum class Format { text, json, csv };

/// Takes --json or --csv from the command line for a command that offers them. Asking for both,
/// or for one the command does not offer, is a usage error.
Format take_format(Args& args, std::initializer_list<Format> offered);

/// Reads a pit file, or standard input for "-".
Profile load_pit(const std::string& path, Streams& io);

/// The site details on one line: elevation, aspect, slope, air temperature and snow height.
std::string site_line(const Profile& p);

/// The pit's name, date and observer, then the site line and a blank line.
void print_heading(const Profile& p, std::ostream& out);

/// Writes the "site" key and object: name, date, observer, elevation, aspect, slope, air
/// temperature and snow height, with null for what was not recorded.
void write_site(JsonWriter& w, const Profile& p);

/// How a density was found, in a word.
std::string_view source_name(DensitySource s);

/// The slope from the command line, else from the pit, else level ground.
double slope_for(const Profile& p, std::optional<double> given);

/// Pascals written as kilopascals to two decimals.
std::string kpa(double pa);

}  // namespace firn::cli
