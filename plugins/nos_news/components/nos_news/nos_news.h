#pragma once
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::nos_news {

// One item of the feed as the tile shows it and the popup opens it.
struct Story {
  char id[16] = "", title[161] = "", photo[256] = "";
  char feed[32] = "";  // the feed it came in, which has its article
  uint32_t at = 0;
};

class ArticlePopup;

// The plugin: the tile with the headlines, the popup with an article, and the pages of that article as the app sends
// them.
class NosNews : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  void on_message(JsonObjectConst message) override;
  void read(const Story &story);                    // opens the article
  bool ask(const Story &story, int part);           // asks for a page of it, for the popup shown
  std::string when(uint32_t at) const;              // how long ago, or the time it came

  ArticlePopup *reading = nullptr;                  // the popup that shows now
  Story story;                                      // what it was opened for

 private:
  uint32_t asked_ = 0;
};

}  // namespace esphome::nos_news
