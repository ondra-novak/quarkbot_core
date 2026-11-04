/// SimExecutor: a replace continues the replaced order.
/**
 * As OrderQty of a FIX OrderCancelReplaceRequest, the replacement's quantity is
 * the total of the chain: what the replaced order has already executed counts
 * towards it, and the replacement's fill stats start with it. (Lost in 79ffc00,
 * when ActiveOrder::filled became ActiveOrder::calcs and `aord.filled =
 * found->filled` was dropped.)
 *
 * Every quote offers 4 at the ask; a limit buy for 10 at the ask fills 4 on
 * placement and rests, then the strategy replaces it.
 */
#include "check.h"

#include "quarkbot/backtest/backtest.hpp"
#include "quarkbot/common/orderdata.hpp"
#include "quarkbot/context.hpp"
#include "quarkbot/instrument_description.hpp"
#include "quarkbot/order_defs.hpp"
#include "quarkbot/strategy_fragment.hpp"
#include "quarkbot/stream/quote.hpp"
#include "quarkbot/tradable_instrument.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <string_view>
#include <thread>

using namespace quarkbot;

namespace {

constexpr Decimal BID = 100_dec;
constexpr Decimal ASK = 101_dec;

struct Result {
    POrder first;
    POrder replacement;
    ///quantity of the fills reported for each order
    Decimal first_fills = {};
    Decimal replacement_fills = {};
    OrderStatus first_status = OrderStatus::unknown;
    OrderStatus replacement_status = OrderStatus::unknown;
};

OrderRequest limit_buy(Decimal qty) {
    return {.side = Side::buy, .type = OrderType::limit, .quantity = qty, .limit_price = ASK};
}

StrategyFragment strategy(StrategyContext ctx, Decimal replace_qty, Result *res) {
    TradableInstrument instr = ctx.instruments.at(0);
    auto stream = instr.subscribe<Quote>();
    Quote qt;
    do {
        if (!co_await stream.receive(qt)) co_return;
    } while (!qt.both_sides());
    Order first = instr.place_order(limit_buy(10_dec));
    res->first = first.get_handle();
    OrderReport rpt;
    while (rpt.fill_stats.filled == 0) {
        if (!co_await first.receive(rpt)) co_return;
    }
    res->replacement = instr.place_order(limit_buy(replace_qty), first).get_handle();
    co_await ctx.stop_signal;
}

Result run_in_thread(Decimal replace_qty) {
    auto t0 = std::chrono::system_clock::from_time_t(1780670224);
    Result res;
    std::array<WalletInitItem, 1> wallet{WalletInitItem{"USD", 100000000_dec}};
    std::array<InstrumentDescription, 1> instruments{InstrumentDescription{
        {},
        {0.00001_dec, Decimal::max(), 0.00001_dec, 0.01_dec, 0, 0, {}, {}},
        {"USD"}, {"USD"}, {}, "TESTI", InstrumentCategory::Crypto
    }};
    SimulationParams sim;
    sim.slippage = 0;
    sim.reporter = ReportSink([&](const Order &o, const OrderStatusUpdate &upd) {
        const bool is_first = o.get_handle() == res.first;
        if (std::holds_alternative<Fill>(upd)) {
            (is_first ? res.first_fills : res.replacement_fills) += std::get<Fill>(upd).quantity;
        } else {
            OrderStatus st = update2status(upd);
            if (std::holds_alternative<OrderStatus>(upd) || std::holds_alternative<OrderRejectionReason>(upd)
                || std::holds_alternative<OrderRejectionWithText>(upd)) {
                (is_first ? res.first_status : res.replacement_status) = st;
            }
        }
    });
    BacktestEnv bt("backtest", wallet, instruments, sim);
    bt.add_strategy([&](StrategyContext &&c) { return strategy(std::move(c), replace_qty, &res); });
    std::size_t n = 0;
    bt.run([&](BacktestEvent &ev) {
        if (n >= 8) return false;
        ev.symbol = "TESTI";
        ev.time = t0 + std::chrono::seconds(static_cast<int>(n));
        ev.data = Quote{BID, 10_dec, ASK, 4_dec, ev.time};
        ++n;
        return true;
    });
    return res;
}

Result run(Decimal replace_qty) {
    Result res;
    std::thread thr([&] { res = run_in_thread(replace_qty); });
    thr.join();
    return res;
}

Decimal filled(const POrder &o) {
    return std::dynamic_pointer_cast<OrderInternalData>(o)->get_fill_stats().filled;
}

}  // namespace

// replace 10 after 4 executed: the replacement trades the remaining 6 and
// reports the chain's total
static void test_replacement_continues_fills() {
    Result r = run(10_dec);
    CHECK(r.replacement != nullptr);
    CHECK_EQUAL(r.first_fills, 4_dec);
    CHECK(r.first_status == OrderStatus::replaced);
    CHECK_EQUAL(r.replacement_fills, 6_dec);
    CHECK_EQUAL(filled(r.replacement), 10_dec);
    CHECK(r.replacement_status == OrderStatus::filled);
}

// replace with no more than was executed: nothing is left, the replacement is
// filled at once (FIX: an order reduced to CumQty or below is filled)
static void test_replacement_below_executed_is_filled() {
    Result r = run(3_dec);
    CHECK(r.replacement != nullptr);
    CHECK(r.first_status == OrderStatus::replaced);
    CHECK_EQUAL(r.replacement_fills, 0_dec);
    CHECK_EQUAL(filled(r.replacement), 4_dec);
    CHECK(r.replacement_status == OrderStatus::filled);
}

int main(int argc, char **argv) {
    //argv[1]: run just this test
    auto run_test = [&](std::string_view name, void (*fn)()) {
        if (argc > 1 && name != argv[1]) return;
        std::cout << "---- " << name << std::endl;
        fn();
    };
    run_test("replacement_continues_fills", test_replacement_continues_fills);
    run_test("replacement_below_executed_is_filled", test_replacement_below_executed_is_filled);
    return 0;
}
