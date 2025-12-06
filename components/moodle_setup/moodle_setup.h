#pragma once
#include "esphome/core/defines.h"

#include "esphome/core/component.h"
#include "esphome/core/preferences.h"   // ⬅️ kasuta ESPHome püsisalvestust
#include "esphome/core/helpers.h"
#include "esphome/components/web_server_base/web_server_base.h"
#include "esphome/components/http_request/http_request.h"
#include "esphome/components/time/real_time_clock.h"

namespace esphome {
namespace moodle_setup {


  struct MoodleSettings {
    char user[33];
    char password[50];
    char token[50];
  } PACKED;

  enum MoodleState : uint8_t {
    MOODLE_STATE_OFFLINE = 0,
    MOODLE_STATE_START_LOGIN,
    MOODLE_STATE_LOGIN,
    MOODLE_STATE_LOGIN_FAILED,
    MOODLE_STATE_TOKEN_RECEIVED,
    MOODLE_STATE_REQUESTING_TASKS,
    MOODLE_STATE_START_REQUESTING_TASKS,
    MOODLE_STATE_IDLE
  };


  // Tune these limits for your use-case
  static constexpr size_t MAX_STORED_EVENTS = 10;
  static constexpr size_t MAX_NAME_LEN      = 20;
  static constexpr size_t MAX_COURSE_LEN    = 10;


  struct SaveTest {
    uint32_t override_ids[MAX_STORED_EVENTS];
  } PACKED;

  // A compact POD version that can be stored in prefs
  struct StoredEventMinimal {
    uint64_t id;
    uint32_t deadline;
    uint8_t overdue;      // use 0/1 instead of bool to be safe
    uint8_t user_silenced;
    char name[MAX_NAME_LEN];        // tune sizes as you like
    char course[MAX_COURSE_LEN];
  } PACKED;

  // Array of POD events
  struct StoredEventArray {
    uint16_t count;                // how many are valid in events[]
    StoredEventMinimal events[MAX_STORED_EVENTS];
  } PACKED;

  struct ParseEvent {
    uint64_t id = 0;
    uint32_t deadline;
    bool overdue = false;
    bool hasId = false;
    std::string name; 
    bool hasOverdue = false;
    void reset(){ id=0; overdue=false; hasId=false; hasOverdue=false; }
  };


  struct EventMinimal {
    uint32_t id = 0, deadline = 0;
    bool overdue = false;
    bool user_silenced = false;
    std::string name, course;
  };

class MoodleSetup : public AsyncWebHandler, public Component {
 public:
  MoodleSetup(web_server_base::WebServerBase *base);
  MoodleSetup();
  void dump_config();
  void setup();
  void loop();

  void start();

  // Getterid kasutamiseks YAML-lambdades
  std::string get_user() const { return user; }
  std::string get_password() const { return password; }   // eelista tokenit
  std::string get_token() const { return token; }

  bool canHandle(AsyncWebServerRequest *request) const override {
    if (request->method() == HTTP_GET) {
      if (request->url() == F("/moodle"))
        return true;
    }
    if (request->method() == HTTP_POST) {
      if (request->url() == F("/moodle/save"))
        return true;
    }
    if (request->method() == HTTP_POST) {
      if (request->url() == F("/moodle/light"))
        return true;
    }
    if (request->method() == HTTP_POST) {
      if (request->url() == F("/moodle/start"))
        return true;
    }
    if (request->method() == HTTP_POST) {
      if (request->url() == F("/moodle/request_tasks"))
        return true;
    }
    return false;
  }

  void handleRequest(AsyncWebServerRequest *req) override;
  bool isRequestHandlerTrivial() const { return false; };
  ESPPreferenceObject pref_;
  ESPPreferenceObject events_pref_;
  ESPPreferenceObject test_pref_;

  std::vector<EventMinimal> events;

  void set_http(esphome::http_request::HttpRequestComponent *h) { this->http_ = h; }
  void set_time(esphome::time::RealTimeClock *t) { time_ = t; }
  void set_light(esphome::light::LightState *l);

  bool call_ws_(const std::string &url, const std::string &body, std::string &out_json);

  void set_base_url(const std::string &base_url);
  esphome::http_request::HttpRequestComponent *http_{nullptr};

  char is_event_known(const uint64_t id);
  void add_event_and_save_(const ParseEvent &ev);


 protected:
  MoodleState state_{MOODLE_STATE_OFFLINE};

  web_server_base::WebServerBase *base_;

  bool pump = false;
  std::shared_ptr<esphome::http_request::HttpContainer> conn_;

 private:

  std::string user;
  std::string password;
  std::string token;


  static String html_escape_(const char *in);
  static String get_param_(AsyncWebServerRequest *req, const char *name);

  void init_prefs_();
  void load_from_prefs_();
  bool load_events_from_prefs_();

  void save_to_prefs_();
  void save_events_to_prefs_();

  esphome::time::RealTimeClock *time_{nullptr};
  esphome::light::LightState *light_{nullptr};



};
}  // namespace moodle_setup
}  // namespace esphome
