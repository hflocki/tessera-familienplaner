#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::familienplaner {

class AgendaTile;

// The plugin: one tile type ("agenda"). Answers of the app to calendar.get_events reach on_message and go to the
// tiles on the glass, each of which picks its own by the number tessera::send gave it.
class Familienplaner : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;

  tessera::List<AgendaTile *> tiles_;  // the agenda tiles that exist now
};

}  // namespace esphome::familienplaner
