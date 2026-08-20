#pragma once
#include "esphome/components/pip8048/pipsolar.h"

namespace esphome::pip8048::testing {

class MockSwitch : public switch_::Switch {
 protected:
  void write_state(bool state) override { this->publish_state(state); }
};

class TestablePipsolar : public Pipsolar {
 public:
  using Pipsolar::handle_qbatcd_;
  using Pipsolar::handle_qdop_;
  using Pipsolar::handle_qflag_;
  using Pipsolar::handle_qmchgcr_;
  using Pipsolar::handle_qmod_;
  using Pipsolar::handle_qmuchgcr_;
  using Pipsolar::handle_qpigs_;
  using Pipsolar::handle_qpigs2_;
  using Pipsolar::handle_qpiri_;
  using Pipsolar::handle_qpiws_;
  using Pipsolar::handle_qpgs0_;
  using Pipsolar::handle_q1_;
  using Pipsolar::handle_qbms_;
  using Pipsolar::handle_qet_;
  using Pipsolar::handle_qlt_;
  using Pipsolar::handle_qt_;

  bool has_polling_command(ENUMPollingCommand command) const {
    for (const auto &polling_command : this->enabled_polling_commands_) {
      if (polling_command.length != 0 && polling_command.identifier == command) {
        return true;
      }
    }
    return false;
  }

  const std::string &queued_command(size_t position = 0) const { return this->command_queue_[position]; }
};

}  // namespace esphome::pip8048::testing
