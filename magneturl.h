#include <string>
#include <vector>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <iomanip>

class MagnetURL {
public:
    MagnetURL(const std::string& url) {
        parse(url);
    }

    // Hash
    const std::vector<uint8_t>& get_info_hash() const { return info_hash_; }

    std::string get_info_hash_string() const { return std::string(info_hash_.begin(), info_hash_.end()); }

    // friendly name
    const std::string& get_name() const { return name_; }

    // trackers
    const std::vector<std::string>& get_trackers() const { return trackers_; }

private:
    std::vector<uint8_t> info_hash_;
    std::string name_;
    std::vector<std::string> trackers_;

    void parse(const std::string& url) {
        if (url.substr(0, 8) != "magnet:?") throw std::runtime_error("Ongeldige magnet link");

        std::string params = url.substr(8);
        std::stringstream ss(params);
        std::string item;

        // Split on '&'
        while (std::getline(ss, item, '&')) {
            size_t pos = item.find('=');
            if (pos == std::string::npos) continue;

            std::string key = item.substr(0, pos);
            std::string val = url_decode(item.substr(pos + 1));

            if (key == "xt" && val.substr(0, 9) == "urn:btih:") {
                info_hash_ = hex_to_bytes(val.substr(9));
            }
            else if (key == "dn") {
                name_ = val;
            }
            else if (key == "tr") {
                trackers_.push_back(val);
            }
        }
    }

    std::vector<uint8_t> hex_to_bytes(const std::string& hex) {
        std::vector<uint8_t> bytes;
        for (unsigned int i = 0; i < hex.length(); i += 2) {
            bytes.push_back((uint8_t)std::stoul(hex.substr(i, 2), nullptr, 16));
        }
        return bytes;
    }

    std::string url_decode(const std::string& str) {
        return str;
    }
};