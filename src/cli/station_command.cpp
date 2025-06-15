#include <format>

#include "commands.hpp"
#include "firnline/station.hpp"
#include "firnline/table.hpp"
#include "firnline/weather.hpp"

namespace firn::cli {

int station_command(Args& args, Streams& io) {
    WeatherOptions options;
    options.drift_wind = args.number("drift-wind").value_or(options.drift_wind);
    Format format = take_format(args, {Format::json, Format::csv});
    double spike = args.number("spike").value_or(10);
    auto files = args.finish(1, 1);
    if (spike <= 0) {
        throw UsageError("--spike must be above zero");
    }
    if (options.drift_wind <= 0) {
        throw UsageError("--drift-wind must be above zero");
    }
    auto records = files[0] == "-" ? read_station(io.in) : read_station_file(files[0]);
    if (records.empty() && format == Format::text) {
        io.out << "the station file has no records\n";
        return 0;
    }
    Despiked clean = despike(records, spike);
    auto days = daily(clean.records, options);
    if (format == Format::json) {
        JsonWriter w(io.out);
        w.begin_object().field("records", static_cast<int>(records.size()));
        w.field("spikes_removed", clean.removed);
        w.key("days").begin_array();
        for (const auto& d : days) {
            w.begin_object().field("date", format_date(d.day * 1440)).field("hs", d.hs);
            w.field("new_snow", d.new_snow).field("density", d.density);
            w.field("new_water", d.new_water()).field("ta_min", d.ta_min).field("ta_max", d.ta_max);
            w.field("wind", d.vw_mean).field("gust", d.gust_max);
            w.field("drift_hours", d.drift_hours).field("transport", d.transport);
            w.field("warm_hours", d.warm_hours).field("settled", d.settled());
            w.field("settlement_rate", d.settlement_rate()).end_object();
        }
        w.end_array().key("outages").begin_array();
        for (const auto& o : outages(records)) {
            w.begin_object().field("from", format_time(o.from)).field("to", format_time(o.to));
            w.end_object();
        }
        w.end_array().end_object();
        w.finish();
        return 0;
    }
    Table t;
    t.column("date", Table::Align::left).column("HS").column("HN24").column("density");
    t.column("water mm").column("TA min").column("TA max").column("wind").column("gust");
    t.column("drift h").column("drift kg/m").column("warm h").column("settled");
    double total = 0;
    double water = 0;
    for (const auto& d : days) {
        total += d.new_snow;
        water += d.new_water();
        t.row({format_date(d.day * 1440), fixed_or_dash(d.hs, 0), fixed(d.new_snow, 0),
               fixed_or_dash(d.density, 0), fixed(d.new_water(), 1), fixed_or_dash(d.ta_min, 1),
               fixed_or_dash(d.ta_max, 1), fixed_or_dash(d.vw_mean, 1),
               fixed_or_dash(d.gust_max, 1), fixed(d.drift_hours, 0), fixed(d.transport, 0),
               fixed(d.warm_hours, 0),
               d.settlement_rate()
                   ? fixed(*d.settled(), 1) + " cm, " + fixed(*d.settlement_rate(), 1) + "%"
                   : "-"});
    }
    if (format == Format::csv) {
        t.print_csv(io.out);
        return 0;
    }
    t.print(io.out);
    io.out << std::format("\n{} records from {} to {}\n", records.size(),
                          format_time(records.front().time), format_time(records.back().time));
    io.out << std::format("new snow {} cm holding {} mm of water\n", fixed(total, 0),
                          fixed(water, 0));
    double carried = 0;
    double warm = 0;
    for (const auto& d : days) {
        carried += d.transport;
        warm += d.warm_hours;
    }
    if (carried > 0) {
        io.out << std::format("the wind could carry {} kg of snow over each metre of ridge\n",
                              fixed(carried, 0));
    }
    if (warm > 0) {
        io.out << std::format("the air was above freezing for {} hours\n", fixed(warm, 0));
    }
    const Day* fastest = nullptr;
    for (const auto& d : days) {
        if (d.settlement_rate() && *d.settlement_rate() > 0 &&
            (fastest == nullptr || *d.settlement_rate() > *fastest->settlement_rate())) {
            fastest = &d;
        }
    }
    if (fastest != nullptr) {
        io.out << std::format("the pack settled most on {}: {} cm, {}% of its height\n",
                              format_date(fastest->day * 1440), fixed(*fastest->settled(), 1),
                              fixed(*fastest->settlement_rate(), 1));
    }
    if (clean.removed > 0) {
        io.out << std::format("took out {} snow height {} that jumped and came straight back\n",
                              clean.removed, clean.removed == 1 ? "reading" : "readings");
    }
    for (const auto& o : outages(records)) {
        io.out << std::format("no records from {} to {}\n", format_time(o.from), format_time(o.to));
    }
    if (auto storm = largest_three_days(days); storm && storm->new_snow > 0) {
        io.out << std::format("most in three days: {} cm up to {}{}\n", fixed(storm->new_snow, 0),
                              format_date(storm->last_day * 1440),
                              storm->new_snow >= 30 ? ", enough to load slopes on its own" : "");
    }
    return 0;
}

}  // namespace firn::cli
