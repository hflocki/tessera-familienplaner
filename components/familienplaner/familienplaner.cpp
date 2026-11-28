#include "familienplaner.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::familienplaner {

using tessera::Font;
namespace ui = tessera::ui;

static constexpr int CALENDARS = 4;      // calendar_1 .. calendar_4 in the manifest
static constexpr int MAX_ROWS = 12;      // rows the largest tile draws
static constexpr int MAX_EVENTS = 24;    // events kept of one answer
static constexpr uint32_t ASK_EVERY = 15 * 60;  // seconds between two questions to Home Assistant
static constexpr uint32_t RETRY_AFTER = 60;     // seconds before asking again after a failed answer

// The colours a calendar can take (the option's values): the four of the Tessera mark, red and grey.
enum Colour : uint8_t { BLUE, GREEN, AMBER, PURPLE, RED, GREY };
static const Colour DEFAULT_COLOUR[CALENDARS] = {BLUE, GREEN, AMBER, PURPLE};

static Colour colour_of(const char *value, Colour fallback) {
  static const char *const NAMES[] = {"blue", "green", "amber", "purple", "red", "grey"};
  for (uint8_t i = 0; i < 6; i++)
    if (strcmp(value, NAMES[i]) == 0) return static_cast<Colour>(i);
  return fallback;
}

// The colour in this look: the mark's colours are the same in light and dark, red is Home Assistant's alert red.
static lv_color_t colour_value(Colour c) {
  switch (c) {
    case GREEN: return ui::color(theme::MARK_GREEN);
    case AMBER: return ui::color(theme::MARK_AMBER);
    case PURPLE: return ui::color(theme::MARK_PURPLE);
    case RED: return ui::tone_color(tessera::Tone::ALERT, theme::MUTED);
    case GREY: return ui::color(theme::MUTED);
    case BLUE:
    default: return ui::color(theme::MARK_BLUE);
  }
}

// The n-th part of a comma-separated list, without the spaces around it.
static void csv_part(const char *list, int n, char *out, size_t size) {
  out[0] = 0;
  const char *p = list;
  for (int i = 0; i < n && p; i++) {
    p = strchr(p, ',');
    if (p) p++;
  }
  if (!p) return;
  while (*p == ' ') p++;
  const char *end = strchr(p, ',');
  size_t len = end ? static_cast<size_t>(end - p) : strlen(p);
  while (len && p[len - 1] == ' ') len--;
  if (len >= size) len = size - 1;
  memcpy(out, p, len);
  out[len] = 0;
}

// Days since 1970 of a civil date (Howard Hinnant's days_from_civil), so two dates subtract to whole days.
static int32_t civil_days(int year, unsigned month, unsigned day) {
  year -= month <= 2;
  const int era = (year >= 0 ? year : year - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(year - era * 400);
  const unsigned doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  return era * 146097 + static_cast<int32_t>(yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}

// Today on the screen's own calendar, as days since 1970; INT32_MIN while the clock is not set.
static int32_t today_day(uint32_t now) {
  if (!now) return INT32_MIN;
  const tessera::LocalTime t = tessera::local_time(now);
  return civil_days(t.year, static_cast<unsigned>(t.month), static_cast<unsigned>(t.day));
}

// One moment of calendar.get_events: "2026-11-28" (a whole day) or "2026-11-28T09:00:00+01:00".
struct Moment {
  bool ok = false;
  bool all_day = false;
  int32_t day = 0;     // the local day, days since 1970
  uint32_t epoch = 0;  // seconds since 1970 (for a whole day: its local midnight, near enough for sorting)
};

static Moment parse_moment(const char *text) {
  Moment m;
  if (!text) return m;
  int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
  const size_t len = strlen(text);
  if (len < 10 || sscanf(text, "%4d-%2d-%2d", &y, &mo, &d) != 3 || mo < 1 || mo > 12 || d < 1 || d > 31) return m;
  m.day = civil_days(y, static_cast<unsigned>(mo), static_cast<unsigned>(d));
  if (len < 16 || (text[10] != 'T' && text[10] != ' ')) {
    m.ok = true;
    m.all_day = true;
    m.epoch = static_cast<uint32_t>(m.day) * 86400u;
    return m;
  }
  if (sscanf(text + 11, "%2d:%2d:%2d", &h, &mi, &s) < 2) return m;
  const int64_t wall = static_cast<int64_t>(m.day) * 86400 + h * 3600 + mi * 60 + s;
  // The offset after the time ("+01:00", "Z"); without one the time is the screen's own local time.
  const char *zone = text + 16;
  while (*zone == ':' || (*zone >= '0' && *zone <= '9') || *zone == '.') zone++;
  int64_t utc;
  int oh = 0, om = 0;
  if (*zone == 'Z') {
    utc = wall;
  } else if ((*zone == '+' || *zone == '-') && sscanf(zone + 1, "%2d:%2d", &oh, &om) >= 1) {
    const int64_t offset = (oh * 3600 + om * 60) * (*zone == '-' ? -1 : 1);
    utc = wall - offset;
  } else {
    // Local wall time: correct by how far the screen's zone stands from UTC at that moment.
    const tessera::LocalTime t = tessera::local_time(static_cast<uint32_t>(wall));
    const int64_t seen = static_cast<int64_t>(civil_days(t.year, t.month, t.day)) * 86400 + t.hour * 3600 +
                         t.minute * 60 + t.second;
    utc = wall - (seen - wall);
  }
  if (utc <= 0) return m;
  m.ok = true;
  m.epoch = static_cast<uint32_t>(utc);
  // The local day of a moment with an offset is the screen's.
  const tessera::LocalTime t = tessera::local_time(m.epoch);
  m.day = civil_days(t.year, static_cast<unsigned>(t.month), static_cast<unsigned>(t.day));
  return m;
}

// One event as the tile keeps it: fixed fields, no heap of its own.
struct Event {
  int32_t day = 0;
  uint32_t start = 0;
  bool all_day = false;
  uint8_t slot = 0;
  char title[49] = {};
};

// ---- The tile: the coming events of its calendars, one row each ----
class AgendaTile : public tessera::Tile {
 public:
  explicit AgendaTile(Familienplaner *plugin) : plugin_(plugin) { plugin_->tiles_.push_back(this); }
  ~AgendaTile() override {
    auto &tiles = plugin_->tiles_;
    tiles.erase(std::remove(tiles.begin(), tiles.end(), this), tiles.end());
  }

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    for (int i = 0; i < CALENDARS; i++) {
      char key[16];
      snprintf(key, sizeof(key), "calendar_%d", i + 1);
      const char *id = c.options[key] | "";
      snprintf(calendar_[i], sizeof(calendar_[i]), "%s", id);
      if (calendar_[i][0]) chosen_++;
      snprintf(key, sizeof(key), "colour_%d", i + 1);
      colour_[i] = colour_of(c.options[key] | "", DEFAULT_COLOUR[i]);
      csv_part(c.options["names"] | "", i, own_name_[i], sizeof(own_name_[i]));
      if (own_name_[i][0]) snprintf(name_[i], sizeof(name_[i]), "%s", own_name_[i]);
    }
    days_ = std::max(1, std::min(31, static_cast<int>(c.options["days"] | 7)));
    const char *place = c.options["name_place"] | "before";
    name_place_ = strcmp(place, "after") == 0 ? AFTER : strcmp(place, "none") == 0 ? NONE : BEFORE;
    const char *title = c.options["title"] | "";
    const char *name = c.name ? c.name : "";
    snprintf(heading_, sizeof(heading_), "%s", title[0] ? title : name[0] ? name : plugin_->text("header_fallback"));

    // A heading only when it leaves room for at least two rows under it.
    line_ = std::max(ui::line_height(Font::BODY_LARGE), ui::line_height(Font::BODY));
    gap_ = ui::px(ui::large() ? 8 : 4);
    const int head = ui::line_height(Font::TITLE) + gap_;
    top_ = height_ - head >= 2 * line_ + gap_ ? head : 0;
    header_ = ui::label(c.parent, Font::TITLE, theme::INK);
    lv_obj_set_pos(header_, 0, 0);
    lv_obj_set_width(header_, width_);
    ui::set_text(header_, top_ ? heading_ : "");

    rows_ = std::max(1, std::min(MAX_ROWS, (height_ - top_ + gap_) / (line_ + gap_)));
    dot_size_ = ui::px(ui::large() ? 10 : 7);
    for (int i = 0; i < rows_; i++) {
      const int y = top_ + i * (line_ + gap_);
      Row &r = row_[i];
      r.dot = ui::block(c.parent, theme::MUTED);
      lv_obj_set_size(r.dot, dot_size_, dot_size_);
      lv_obj_set_style_radius(r.dot, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_pos(r.dot, 0, y + (line_ - dot_size_) / 2);
      lv_obj_set_style_opa(r.dot, LV_OPA_TRANSP, 0);
      r.when = ui::label(c.parent, Font::BODY, theme::MUTED);
      lv_obj_set_pos(r.when, dot_size_ + gap_, y + (line_ - ui::line_height(Font::BODY)) / 2);
      lv_obj_set_width(r.when, 1);
      r.what = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
      lv_obj_set_pos(r.what, dot_size_ + gap_, y + (line_ - ui::line_height(Font::BODY_LARGE)) / 2);
      lv_obj_set_width(r.what, std::max(1, width_ - dot_size_ - gap_));
      r.y = y;
    }
    // The note stands where the first row is while there are no rows to show.
    note_ = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_pos(note_, 0, top_);
    lv_obj_set_width(note_, width_);
    state_ = chosen_ ? WAITING : NOT_CHOSEN;
  }

  // The chosen calendars' names, for the label after each event.
  void on_state(JsonObjectConst data) override {
    for (int i = 0; i < CALENDARS; i++) {
      char key[16];
      snprintf(key, sizeof(key), "calendar_%d", i + 1);
      const char *name = data["entities"][key]["name"] | "";
      if (name[0] && !own_name_[i][0]) snprintf(name_[i], sizeof(name_[i]), "%s", name);
    }
    painted_day_ = INT32_MIN;  // paint again on the next tick
  }

  void on_tick(uint32_t now) override {
    if (chosen_ && now && (!asked_at_ || now - asked_at_ >= (state_ == FAILED ? RETRY_AFTER : ASK_EVERY))) ask(now);
    const int32_t today = today_day(now);
    if (today != painted_day_ || dirty_) paint(today);
  }

  void on_theme() override {
    ui::set_color(header_, theme::INK);
    ui::set_color(note_, theme::MUTED);
    for (int i = 0; i < rows_; i++) {
      ui::set_color(row_[i].when, theme::MUTED);
      ui::set_color(row_[i].what, theme::INK);
    }
    dirty_ = true;
  }

  // A tap asks again at once.
  void on_tap() override {
    if (chosen_ && tessera::epoch()) ask(tessera::epoch());
  }

  // The answer: {"re", "ok", "result": {"calendar.x": {"events": [{"start", "end", "summary"}, ...]}, ...}}.
  bool answer(JsonObjectConst message) {
    if (!asked_ || (message["re"] | 0u) != asked_) return false;
    asked_ = 0;
    if (!(message["ok"] | false)) {
      // Keep the events shown before; only say it when there are none.
      if (!count_) state_ = FAILED;
      dirty_ = true;
      return true;
    }
    count_ = 0;
    JsonObjectConst result = message["result"];
    for (int slot = 0; slot < CALENDARS; slot++) {
      if (!calendar_[slot][0]) continue;
      for (JsonObjectConst e : result[calendar_[slot]]["events"].as<JsonArrayConst>()) {
        const Moment start = parse_moment(e["start"] | "");
        const char *summary = e["summary"] | "";
        if (!start.ok || !summary[0]) continue;
        Event ev;
        ev.day = start.day;
        ev.start = start.epoch;
        ev.all_day = start.all_day;
        ev.slot = static_cast<uint8_t>(slot);
        snprintf(ev.title, sizeof(ev.title), "%s", summary);
        add(ev);
      }
    }
    // Whole-day events first on their day, then by start.
    std::sort(events_, events_ + count_, [](const Event &a, const Event &b) {
      if (a.day != b.day) return a.day < b.day;
      if (a.all_day != b.all_day) return a.all_day;
      return a.start < b.start;
    });
    state_ = count_ ? SHOWING : EMPTY;
    dirty_ = true;
    return true;
  }

 private:
  enum State : uint8_t { NOT_CHOSEN, WAITING, FAILED, EMPTY, SHOWING };
  enum NamePlace : uint8_t { BEFORE, AFTER, NONE };

  struct Row {
    lv_obj_t *dot{}, *when{}, *what{};
    int y = 0;
  };

  void ask(uint32_t now) {
    JsonDocument request;
    request["ask"] = "call_service:calendar.get_events";
    JsonArray ids = request["data"]["entity_id"].to<JsonArray>();
    for (int i = 0; i < CALENDARS; i++)
      if (calendar_[i][0]) ids.add(calendar_[i]);
    request["data"]["duration"]["days"] = days_;
    asked_ = tessera::send(plugin_, request.as<JsonObjectConst>());
    asked_at_ = now;
    if (!asked_ && !count_) {
      state_ = FAILED;
      dirty_ = true;
    }
  }

  // Keep the earliest MAX_EVENTS: when the list is full, a later event replaces the latest one kept.
  void add(const Event &ev) {
    if (count_ < MAX_EVENTS) {
      events_[count_++] = ev;
      return;
    }
    int latest = 0;
    for (int i = 1; i < count_; i++)
      if (events_[i].start > events_[latest].start) latest = i;
    if (ev.start < events_[latest].start) events_[latest] = ev;
  }

  // "Today 09:00", "Tomorrow", "Sat 29 Nov 14:30".
  std::string when_text(const Event &ev, int32_t today) const {
    std::string day;
    const int32_t ahead = today == INT32_MIN ? -1 : ev.day - today;
    if (ahead <= 0 && today != INT32_MIN) day = plugin_->text("today");
    else if (ahead == 1) day = tessera::days_text(1);
    else day = tessera::date_text(static_cast<uint32_t>(ev.day) * 86400u + 43200u);
    if (ev.all_day) return day;
    return day + " " + tessera::clock_text(ev.start);
  }

  void paint(int32_t today) {
    painted_day_ = today;
    dirty_ = false;
    const char *note = "";
    switch (state_) {
      case NOT_CHOSEN: note = plugin_->text("choose"); break;
      case WAITING: note = plugin_->text("waiting"); break;
      case FAILED: note = plugin_->text("failed"); break;
      case EMPTY: note = plugin_->text("none"); break;
      case SHOWING: break;
    }
    ui::set_text(note_, note);
    const int shown = state_ == SHOWING ? std::min(rows_, count_) : 0;
    // One width for the "when" column: the widest of the rows shown, so the titles start in one line.
    std::string when[MAX_ROWS];
    int when_w = 0;
    for (int i = 0; i < shown; i++) {
      when[i] = when_text(events_[i], today);
      when_w = std::max(when_w, ui::text_width(when[i], Font::BODY));
    }
    const int left = dot_size_ + gap_;
    when_w = std::min(when_w + ui::px(2), (width_ - left) / 2);
    for (int i = 0; i < rows_; i++) {
      Row &r = row_[i];
      if (i >= shown) {
        lv_obj_set_style_opa(r.dot, LV_OPA_TRANSP, 0);
        ui::set_text(r.when, "");
        ui::set_text(r.what, "");
        continue;
      }
      const Event &ev = events_[i];
      lv_obj_set_style_bg_color(r.dot, colour_value(colour_[ev.slot]), 0);
      lv_obj_set_style_opa(r.dot, LV_OPA_COVER, 0);
      lv_obj_set_width(r.when, std::max(1, when_w));
      ui::set_text(r.when, when[i]);
      std::string what = ev.title;
      const char *name = name_[ev.slot];
      if (name[0] && name_place_ == BEFORE) what = std::string(name) + ": " + what;
      else if (name[0] && name_place_ == AFTER) what += std::string(" (") + name + ")";
      lv_obj_set_pos(r.what, left + when_w + gap_, r.y + (line_ - ui::line_height(Font::BODY_LARGE)) / 2);
      lv_obj_set_width(r.what, std::max(1, width_ - left - when_w - gap_));
      ui::set_text(r.what, what);
    }
  }

  Familienplaner *plugin_;
  char calendar_[CALENDARS][64] = {};
  char name_[CALENDARS][49] = {};
  char own_name_[CALENDARS][33] = {};
  Colour colour_[CALENDARS] = {BLUE, GREEN, AMBER, PURPLE};
  char heading_[65] = {};
  int chosen_ = 0, days_ = 7;
  NamePlace name_place_ = BEFORE;
  int width_ = 0, height_ = 0, line_ = 0, gap_ = 0, top_ = 0, rows_ = 0, dot_size_ = 0;
  lv_obj_t *header_{}, *note_{};
  Row row_[MAX_ROWS];
  Event events_[MAX_EVENTS];
  int count_ = 0;
  State state_ = NOT_CHOSEN;
  uint32_t asked_ = 0, asked_at_ = 0;
  int32_t painted_day_ = INT32_MIN;
  bool dirty_ = true;
};

// ---- The plugin ----

void Familienplaner::setup() {
  add_tile("agenda", [this]() { return new AgendaTile(this); });
}

void Familienplaner::on_message(JsonObjectConst message) {
  for (AgendaTile *tile : tiles_)
    if (tile->answer(message)) return;
}

}  // namespace esphome::familienplaner
