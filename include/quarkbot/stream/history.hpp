#pragma once

#include "../decimal.hpp"
#include "closedbar.hpp"
#include <chrono>
#include <limits>
#include <string_view>
namespace quarkbot {

struct HistoryDataRequest {

    using Interval = std::size_t;
    ///undefined interval (tick)
    static constexpr Interval interval_undefined = 0;

    static constexpr Interval interval_second = 1;
    ///predefined constant for minute interval
    static constexpr Interval interval_minute = 60;
    ///predefined constant for hour interval
    static constexpr Interval interval_hour = interval_minute*60;
    ///predefined constant for day interval
    static constexpr Interval interval_day = interval_hour*24;
    ///predefined constant for week interval
    static constexpr Interval interval_week = interval_day*7;
    ///predefined constant for month interval - regardless on how many days the actual month has.
    /** for two months, you just multiply this interval by a number count of months */
    static constexpr Interval interval_month = interval_day*30;
    ///predefined constant for year interval - regardless on how many days the actual year has
    static constexpr Interval interval_year = interval_day*365;


    ///start day - this is mandatory (instrument timezone)
    std::chrono::year_month_day start_date;
    ///end day - this is mandatory  (instrument timezone)
    std::chrono::year_month_day end_date;   
    ///start time - offset from midnight of start day (optional, instument timezone) - only for intraday intervals, can be ignored when reading day data
    std::chrono::hh_mm_ss<std::chrono::seconds> start_time = {};
    ///end time - offset from midnight of start day (optional, instument timezone) - only for intraday intervals, can be ignored when reading day data
    std::chrono::hh_mm_ss<std::chrono::seconds> end_time = std::chrono::hh_mm_ss<std::chrono::seconds>(std::chrono::seconds(24*60*60));
    ///interval in seconds - check whether source supports this interval
    Interval interval = interval_undefined;
    ///count of items returned - just hint -  implementation depended
    std::size_t limit = std::numeric_limits<std::size_t>::max();
    ///source specification = depends on adapter, optional
    std::string_view source = {};
    ///specify true, if you need adjusted data - can be ignored by the adapter if such type of data are not available for the request
    bool adjusted = true;
    

};

template<typename T>
concept MarketInstrumentHistoryStream = requires {
    typename T::MarketInstrumentHistoryStream;
};

template<typename T>
concept MarketInstrumentStreamOrHistory = (MarketInstrumentStream<T> || MarketInstrumentHistoryStream<T>);



///daily auction history
struct AuctionDailyHistory {
    struct MarketInstrumentHistoryStream {};
    ///open price - if zero, auction did not firm
    Decimal open_price = {};
    ///open quantity
    Decimal open_quantity = {};
    ///close price - if zero, auction did not firm
    Decimal close_price = {};
    ///close quantity
    Decimal close_quantity = {};
    ///time point should refer to the auction day (00:00 UTC) - in local
    std::chrono::year_month_day day;
};






}