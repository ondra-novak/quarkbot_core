#include "check.h"
#include <quarkbot/types.hpp>

using namespace quarkbot;

static bool near(Decimal a, Decimal b, Decimal eps = Decimal::from_string("0.000001")) {
    return abs(a - b) <= eps;
}

static void linear_contract() {
    ContractInfo c{InstrumentType::contract, 1, 1};
    Position p;

    // opening from flat
    CHECK_EQUAL(p.update(Side::buy, 10, 100, c), Decimal(0));
    CHECK(p.side == Side::buy);
    CHECK_EQUAL(p.amount, Decimal(100));
    CHECK_EQUAL(p.open_price, Decimal(10));

    // increasing: amount grows, price is the weighted average
    CHECK_EQUAL(p.update(Side::buy, 12, 100, c), Decimal(0));
    CHECK_EQUAL(p.amount, Decimal(200));
    CHECK_EQUAL(p.open_price, Decimal(11));

    // partial close: realizes pnl on the closed part only
    CHECK_EQUAL(p.update(Side::sell, 13, 50, c), Decimal(100));   // (13-11)*50
    CHECK(p.side == Side::buy);
    CHECK_EQUAL(p.amount, Decimal(150));
    CHECK_EQUAL(p.open_price, Decimal(11));

    // reversal: closes 150, opens 50 short at the fill price
    CHECK_EQUAL(p.update(Side::sell, 9, 200, c), Decimal(-300));  // (9-11)*150
    CHECK(p.side == Side::sell);
    CHECK_EQUAL(p.amount, Decimal(50));
    CHECK_EQUAL(p.open_price, Decimal(9));

    // exact close of a short
    CHECK_EQUAL(p.update(Side::buy, 8, 50, c), Decimal(50));      // (8-9)*50*-1
    CHECK(p.side == Side::undetermined);
    CHECK_EQUAL(p.amount, Decimal(0));
    CHECK_EQUAL(p.open_price, Decimal(0));

    // reopening after flat
    CHECK_EQUAL(p.update(Side::sell, 20, 5, c), Decimal(0));
    CHECK(p.side == Side::sell);
    CHECK_EQUAL(p.amount, Decimal(5));
    CHECK_EQUAL(p.open_price, Decimal(20));

    // fill without side and zero fill are ignored
    CHECK_EQUAL(p.update(Side::undetermined, 1, 1, c), Decimal(0));
    CHECK_EQUAL(p.update(Side::buy, 1, 0, c), Decimal(0));
    CHECK(p.side == Side::sell);
    CHECK_EQUAL(p.amount, Decimal(5));
}

static void tick_scale() {
    // open_price is kept in exchange price units, tick_scale applies only in pnl
    ContractInfo c{InstrumentType::contract, 1, 100};
    Position p;
    p.update(Side::buy, 10, 1, c);
    p.update(Side::buy, 20, 1, c);
    CHECK_EQUAL(p.open_price, Decimal(15));
    CHECK_EQUAL(p.update(Side::sell, 16, 2, c), Decimal(200));    // (16-15)*100*2
}

static void linear_types() {
    // spot, margin and contract share the linear pnl formula
    for (auto t : {InstrumentType::spot, InstrumentType::margin, InstrumentType::contract}) {
        ContractInfo c{t, 2, 1};
        CHECK_EQUAL(c.calc_pnl(100, 110, 3), Decimal(60));   // (110-100)*3*2
        Position p;
        p.update(Side::sell, 110, 3, c);
        CHECK_EQUAL(p.get_upnl(100, c), Decimal(60));
    }
}

static void inverse_contract() {
    ContractInfo c{InstrumentType::inverse_contract, 1, 1};

    // average entry price of an inverse contract is the harmonic mean
    // 2 / (1/100 + 1/200) = 133.333...
    CHECK_PRINT(near(c.calc_average_price(100, 200, 1, 1), Decimal::from_string("133.333333")),
                c.calc_average_price(100, 200, 1, 1));

    Position p;
    p.update(Side::buy, 100, 1, c);
    p.update(Side::buy, 200, 1, c);
    CHECK_EQUAL(p.amount, Decimal(2));
    CHECK_PRINT(near(p.open_price, Decimal::from_string("133.333333")), p.open_price);

    // closing at the average price must yield zero pnl
    Decimal pnl = p.update(Side::sell, p.open_price, 2, c);
    CHECK_PRINT(near(pnl, 0), pnl);
    CHECK(p.side == Side::undetermined);

    // long 1 @100, close @200: 1/100 - 1/200 = 0.005
    Position q;
    q.update(Side::buy, 100, 1, c);
    pnl = q.update(Side::sell, 200, 1, c);
    CHECK_PRINT(near(pnl, Decimal::from_string("0.005")), pnl);

    // tick_scale with inverse: average stays in exchange price units
    ContractInfo cs{InstrumentType::inverse_contract, 1, 10};
    CHECK_PRINT(near(cs.calc_average_price(100, 200, 1, 1), Decimal::from_string("133.333333")),
                cs.calc_average_price(100, 200, 1, 1));
}

int main() {
    linear_contract();
    tick_scale();
    linear_types();
    inverse_contract();
    return 0;
}
