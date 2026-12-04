#include "sunamp.h"
#include "sunamp_parser.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "esphome/core/log.h"

namespace esphome {
    namespace serial {
        static const char *TAG = "sunamp stream";

        // A real line is well under 200 characters. Anything much longer means the line ending was lost.
        static const size_t MAX_LINE_LENGTH = 512;

        void Sunamp::loop() {
            while (this->available()) {
                uint8_t c;
                this->read_byte(&c);
                if (c == '\r')
                    continue;
                if (c == '\n')
                    this->parse_values_();
                else if (this->rx_message_.size() < MAX_LINE_LENGTH)
                    this->rx_message_.push_back(c);
                else
                    this->rx_message_.clear();
            }
        }

        void Sunamp::parse_values_() {
            std::string s(this->rx_message_.begin(), this->rx_message_.end());
            // Clear first so that every return path below leaves the buffer empty for the next line.
            this->rx_message_.clear();
            if (s.empty())
                return;

            // Publish the raw line so unknown fields can be inspected in the logs and in Home Assistant.
            ESP_LOGD(TAG, "raw: %s", s.c_str());
            if (this->raw_sensor_ != nullptr)
                this->raw_sensor_->publish_state(s);

            // Only what is in this line is published, so a damaged value never repeats an old one.
            std::map<std::string, float> values;
            if (!parse_sunamp_line(s, values)) {
                ESP_LOGW(TAG, "ignoring unexpected line: %s", s.c_str());
                return;
            }

            for (auto &sens : this->sensors_) {
                auto it = values.find(sens.first);
                if (it == values.end()) {
                    // not in the stream (yet): skip instead of crashing, and say so once
                    if (this->missing_warned_.insert(sens.first).second)
                        ESP_LOGW(TAG, "sensor '%s' not found in the stream", sens.first.c_str());
                    continue;
                }
                sens.second->publish_state(it->second);
            }
        }

        void Sunamp::dump_config() {
            ESP_LOGCONFIG("", "Sunamp Serial Reader");
            for (auto &sens : this->sensors_) {
                ESP_LOGCONFIG(TAG, "Index %s", sens.first.c_str());
                LOG_SENSOR(TAG, "", sens.second);
            }
            if (this->raw_sensor_ != nullptr)
                LOG_TEXT_SENSOR(TAG, "Raw", this->raw_sensor_);
        }
    } // namespace serial
} // namespace esphome
