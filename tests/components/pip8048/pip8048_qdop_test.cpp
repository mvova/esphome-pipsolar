#include <gtest/gtest.h>
#include <cmath>

#include "common.h"
#include "esphome/components/pip8048/pipsolar_select.h"

namespace esphome::pip8048::testing {

static const char *const QDOP_ENABLED = "(1 3 0 1 12.3 44.5 060 20 095 080 040 020 12 23";
static const char *const QDOP_DISABLED = "(0 2 2 0 0.0 42.0 000 00 090 070 030 010 00 00";

TEST(Pip8048QdopTest, ParsesSecondOutputRelayStatus) {
  TestablePipsolar inv;
  binary_sensor::BinarySensor relay, maybe, communication, over_current;
  inv.set_second_output_relay_status(&relay);
  inv.set_second_output_relay_maybe_status(&maybe);
  inv.set_second_output_relay_communication_status(&communication);
  inv.set_second_output_relay_over_current_protection(&over_current);

  inv.handle_qdop_(QDOP_ENABLED);
  EXPECT_TRUE(relay.state);
  EXPECT_TRUE(maybe.state);
  EXPECT_TRUE(communication.state);
  EXPECT_TRUE(over_current.state);

  inv.handle_qdop_(QDOP_DISABLED);
  EXPECT_FALSE(relay.state);
  EXPECT_FALSE(maybe.state);
  EXPECT_FALSE(communication.state);
  EXPECT_FALSE(over_current.state);
}

TEST(Pip8048QdopTest, ParsesSecondOutputSettings) {
  TestablePipsolar inv;
  sensor::Sensor current, cutoff_voltage, discharge_time, current_limit;
  sensor::Sensor recharge_capacity, redischarge_capacity, under_capacity, cutoff_capacity;
  sensor::Sensor turn_on_interval, turn_off_interval;
  inv.set_second_output_current(&current);
  inv.set_second_output_battery_voltage_turn_off(&cutoff_voltage);
  inv.set_second_output_battery_discharge_time_turn_off(&discharge_time);
  inv.set_second_output_current_limit_turn_off(&current_limit);
  inv.set_second_output_battery_recharge_capacity(&recharge_capacity);
  inv.set_second_output_battery_redischarge_capacity(&redischarge_capacity);
  inv.set_second_output_battery_under_capacity(&under_capacity);
  inv.set_second_output_battery_capacity_turn_off(&cutoff_capacity);
  inv.set_second_output_time_interval_turn_on(&turn_on_interval);
  inv.set_second_output_time_interval_turn_off(&turn_off_interval);

  inv.handle_qdop_(QDOP_ENABLED);
  EXPECT_FLOAT_EQ(current.state, 12.3f);
  EXPECT_FLOAT_EQ(cutoff_voltage.state, 44.5f);
  EXPECT_FLOAT_EQ(discharge_time.state, 60.0f);
  EXPECT_FLOAT_EQ(current_limit.state, 20.0f);
  EXPECT_FLOAT_EQ(recharge_capacity.state, 95.0f);
  EXPECT_FLOAT_EQ(redischarge_capacity.state, 80.0f);
  EXPECT_FLOAT_EQ(under_capacity.state, 40.0f);
  EXPECT_FLOAT_EQ(cutoff_capacity.state, 20.0f);
  EXPECT_FLOAT_EQ(turn_on_interval.state, 12.0f);
  EXPECT_FLOAT_EQ(turn_off_interval.state, 23.0f);
}

TEST(Pip8048QdopTest, ParsesProgrammableSettingsIntoSelects) {
  TestablePipsolar inv;
  PipsolarSelect voltage, capacity, discharge_time, time_interval;
  voltage.traits.set_options({"44.5V"});
  voltage.add_status_mapping("44.5", "44.5V");
  capacity.traits.set_options({"20%"});
  capacity.add_status_mapping("020", "20%");
  discharge_time.traits.set_options({"60min"});
  discharge_time.add_status_mapping("060", "60min");
  time_interval.traits.set_options({"12:00-23:00"});
  time_interval.add_status_mapping("12 23", "12:00-23:00");
  inv.set_second_output_battery_voltage_turn_off_select(&voltage);
  inv.set_second_output_battery_capacity_turn_off_select(&capacity);
  inv.set_second_output_battery_discharge_time_turn_off_select(&discharge_time);
  inv.set_second_output_time_interval_select(&time_interval);

  inv.handle_qdop_(QDOP_ENABLED);

  EXPECT_EQ(voltage.current_option(), "44.5V");
  EXPECT_EQ(capacity.current_option(), "20%");
  EXPECT_EQ(discharge_time.current_option(), "60min");
  EXPECT_EQ(time_interval.current_option(), "12:00-23:00");
}

TEST(Pip8048QdopTest, InvalidatesStatesAfterPollError) {
  TestablePipsolar inv;
  binary_sensor::BinarySensor relay, communication;
  sensor::Sensor current;
  inv.set_second_output_relay_status(&relay);
  inv.set_second_output_relay_communication_status(&communication);
  inv.set_second_output_current(&current);

  inv.handle_qdop_(QDOP_ENABLED);
  ASSERT_TRUE(relay.has_state());
  ASSERT_TRUE(communication.has_state());
  ASSERT_FALSE(std::isnan(current.state));

  inv.handle_qdop_("");
  EXPECT_FALSE(relay.has_state());
  EXPECT_FALSE(communication.has_state());
  EXPECT_TRUE(std::isnan(current.state));
}

TEST(Pip8048QdopTest, PtopeControlDoesNotEnableQdopPolling) {
  TestablePipsolar inv;
  PipsolarSelect control;
  EXPECT_FALSE(inv.has_polling_command(POLLING_QDOP));

  inv.set_second_output_relay_control_select(&control);
  EXPECT_FALSE(inv.has_polling_command(POLLING_QDOP));

  sensor::Sensor current;
  inv.set_second_output_current(&current);
  EXPECT_TRUE(inv.has_polling_command(POLLING_QDOP));
}

TEST(Pip8048QdopTest, PtopeSelectQueuesMappedCommandOptimistically) {
  TestablePipsolar inv;
  PipsolarSelect control;
  control.set_parent(&inv);
  control.set_optimistic(true);
  control.traits.set_options({"Maybe On"});
  control.add_mapping("Maybe On", "PTOPE3");

  control.control("Maybe On");

  EXPECT_EQ(inv.queued_command(), "PTOPE3");
  EXPECT_TRUE(control.has_state());
  EXPECT_EQ(control.current_option(), "Maybe On");
}

TEST(Pip8048QdopTest, ProgrammableSelectsQueueProtocolCommands) {
  TestablePipsolar inv;
  PipsolarSelect voltage, capacity, discharge_time, time_interval;
  voltage.set_parent(&inv);
  voltage.add_mapping("44.5V", "PTOPV44.5");
  capacity.set_parent(&inv);
  capacity.add_mapping("20%", "PTOPVC020");
  discharge_time.set_parent(&inv);
  discharge_time.add_mapping("60min", "PTOPD060");
  time_interval.set_parent(&inv);
  time_interval.add_mapping("12:00-23:00", "PTOPS12 23");

  voltage.control("44.5V");
  capacity.control("20%");
  discharge_time.control("60min");
  time_interval.control("12:00-23:00");

  EXPECT_EQ(inv.queued_command(0), "PTOPV44.5");
  EXPECT_EQ(inv.queued_command(1), "PTOPVC020");
  EXPECT_EQ(inv.queued_command(2), "PTOPD060");
  EXPECT_EQ(inv.queued_command(3), "PTOPS12 23");
}

}  // namespace esphome::pip8048::testing
