#include <unity.h>

#include "irrigation_controller.h"

void setUp() {}
void tearDown() {}

void test_single_zone_mutual_exclusion_and_master_valve() {
    rigat::IrrigationController ctrl;

    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);

    // Start zone 0 for 300 s
    TEST_ASSERT_TRUE(ctrl.start_zone(0, 300, 1000));
    TEST_ASSERT_EQUAL_INT8(0, ctrl.state().active_zone);
    TEST_ASSERT_TRUE(ctrl.state().zones[0]);
    TEST_ASSERT_TRUE(ctrl.state().master_valve_active);
    TEST_ASSERT_TRUE(ctrl.outputs().zone_drv[0]);
    TEST_ASSERT_TRUE(ctrl.outputs().master_valve_drv);

    // Starting zone 3 must immediately turn off zone 0 (mutual exclusion)
    TEST_ASSERT_TRUE(ctrl.start_zone(3, 600, 2000));
    TEST_ASSERT_EQUAL_INT8(3, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().zones[0]);
    TEST_ASSERT_TRUE(ctrl.state().zones[3]);
    TEST_ASSERT_TRUE(ctrl.state().master_valve_active);

    // Verify at most one zone is ever energized
    int active_count = 0;
    for (bool z : ctrl.outputs().zone_drv) {
        if (z) active_count++;
    }
    TEST_ASSERT_EQUAL_INT(1, active_count);

    // Stopping zone 3 drops master valve immediately
    ctrl.stop_zone(3);
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);
    TEST_ASSERT_FALSE(ctrl.outputs().master_valve_drv);
}

void test_hard_duration_clamp_and_auto_shutoff() {
    rigat::IrrigationController ctrl;

    // Below minimum (10 s) clamps to 60 s
    TEST_ASSERT_TRUE(ctrl.start_zone(1, 10, 0));
    TEST_ASSERT_EQUAL_UINT32(rigat::kMinDurationS, ctrl.state().zone_remaining_s);

    // Still active at 59.5 s
    ctrl.tick(59500, false);
    TEST_ASSERT_EQUAL_INT8(1, ctrl.state().active_zone);
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().zone_remaining_s);

    // Automatically shuts off at 60.0 s even without any external command
    TEST_ASSERT_TRUE(ctrl.tick(60000, false));
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().zone_remaining_s);

    // Above maximum (99999 s) clamps to 7200 s
    TEST_ASSERT_TRUE(ctrl.start_zone(2, 99999, 70000));
    TEST_ASSERT_EQUAL_UINT32(rigat::kMaxDurationS, ctrl.state().zone_remaining_s);
    ctrl.tick(70000 + rigat::kMaxDurationS * 1000U, false);
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);

    // 0 duration uses default (900 s)
    TEST_ASSERT_TRUE(ctrl.start_zone(4, 0, 8000000));
    TEST_ASSERT_EQUAL_UINT32(rigat::kDefaultDurationS, ctrl.state().zone_remaining_s);
}

void test_rain_sensor_aborts_and_blocks_watering() {
    rigat::IrrigationController ctrl;

    TEST_ASSERT_TRUE(ctrl.start_zone(0, 600, 1000));
    TEST_ASSERT_EQUAL_INT8(0, ctrl.state().active_zone);

    // Rain sensor activates -> immediately aborts active zone & drops master valve
    TEST_ASSERT_TRUE(ctrl.tick(5000, true));
    TEST_ASSERT_TRUE(ctrl.state().rain_detected);
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);

    // Normal start while raining is blocked
    TEST_ASSERT_FALSE(ctrl.start_zone(1, 300, 6000, false));
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);

    // Forced override succeeds even while raining and survives rain tick
    TEST_ASSERT_TRUE(ctrl.start_zone(1, 120, 7000, true));
    TEST_ASSERT_EQUAL_INT8(1, ctrl.state().active_zone);
    ctrl.tick(8000, true);
    TEST_ASSERT_EQUAL_INT8(1, ctrl.state().active_zone);

    // Rain clears and stop_all resets
    ctrl.stop_all();
    ctrl.tick(9000, false);
    TEST_ASSERT_FALSE(ctrl.state().rain_detected);

    // Rain delay also blocks normal starts and expires automatically
    ctrl.set_rain_delay_s(300, 10000);
    TEST_ASSERT_FALSE(ctrl.start_zone(2, 300, 11000, false));
    ctrl.tick(10000 + 300000U, false);
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().rain_delay_remaining_s);
    TEST_ASSERT_TRUE(ctrl.start_zone(2, 300, 320000, false));
}

void test_sequential_multi_zone_program() {
    rigat::IrrigationController ctrl;

    // Run zones 0 (60 s), 2 (120 s), and 5 (60 s); skip zones 1, 3, 4
    std::array<uint32_t, rigat::kNumZones> prog = {60, 0, 120, 0, 0, 60};
    TEST_ASSERT_TRUE(ctrl.start_sequence(prog, 1000));

    TEST_ASSERT_EQUAL_INT8(0, ctrl.state().active_zone);
    TEST_ASSERT_EQUAL_UINT32(2, ctrl.state().queued_zones);
    TEST_ASSERT_TRUE(ctrl.state().master_valve_active);

    // At 60 s -> advances seamlessly to zone 2
    TEST_ASSERT_TRUE(ctrl.tick(61000, false));
    TEST_ASSERT_EQUAL_INT8(2, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().zones[0]);
    TEST_ASSERT_TRUE(ctrl.state().zones[2]);
    TEST_ASSERT_EQUAL_UINT32(1, ctrl.state().queued_zones);
    TEST_ASSERT_TRUE(ctrl.state().master_valve_active);

    // At +120 s -> advances to zone 5
    TEST_ASSERT_TRUE(ctrl.tick(181000, false));
    TEST_ASSERT_EQUAL_INT8(5, ctrl.state().active_zone);
    TEST_ASSERT_EQUAL_UINT32(0, ctrl.state().queued_zones);
    TEST_ASSERT_TRUE(ctrl.state().master_valve_active);

    // At +60 s -> finishes sequence and shuts off master valve
    TEST_ASSERT_TRUE(ctrl.tick(241000, false));
    TEST_ASSERT_EQUAL_INT8(-1, ctrl.state().active_zone);
    TEST_ASSERT_FALSE(ctrl.state().master_valve_active);
    TEST_ASSERT_EQUAL_UINT32(3, ctrl.state().total_runs);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_single_zone_mutual_exclusion_and_master_valve);
    RUN_TEST(test_hard_duration_clamp_and_auto_shutoff);
    RUN_TEST(test_rain_sensor_aborts_and_blocks_watering);
    RUN_TEST(test_sequential_multi_zone_program);
    return UNITY_END();
}
