#pragma once
#include <string>
#include <array>
#include <random>

#include <boost/asio/ip/address.hpp>
#include <boost/crc.hpp>

class DHTKey {
public:
    // Default keysize for bittorrent DHT (sha-1)
    static constexpr size_t keysize = 20;

    DHTKey() {};

    /*
    * @brief Creates a DHTKey from a hexencoded string
    */
    DHTKey(const std::string& id);

    /*
    * @brief Creates a DHTKey from an array of 20 bytes
    */
    DHTKey(const std::array<uint8_t, 20>& id);

    /*
    * @brief Creates a DHTKey from a raw array of bytes
    */
    DHTKey(const uint8_t* bytes);

    /*
    * @brief Convert the DHTKey to a hexadecimal string representation
    */
    std::string toString() const;

    /*
    * @brief Getter for the byte array 
    */
    const std::array<uint8_t, keysize>& getBytes() const;

    /*
    * @brief XOR two keys, also known as the distance
    */
    std::array<uint8_t, 20> operator^(const DHTKey& other) const;

    /**
    * @brief Check if two keys are the same
    */
    bool operator==(const DHTKey& other) const;

    /**
    * @brief Directly assign raw bytes to the underlaying array
    **/
    void operator=(const char* bytes);

private:
    // The key
    std::array<uint8_t, 20> _id;
};


class DHTUtils {
    // CRC castagnoli
    typedef boost::crc_optimal<32, 0x1EDC6F41, 0xFFFFFFFF, 0xFFFFFFFF, true, true> crc_32c_type;

    static constexpr std::array<uint8_t, 4> bep42_ipv4_mask = { 0x03, 0x0f, 0x3f, 0xff };
    static constexpr std::array<uint8_t, 8> bep42_ipv6_mask = { 0x01, 0x03, 0x07, 0x0f, 0x1f, 0x3f, 0x7f, 0xff };

public:
    DHTUtils() : _gen(_rd()) {};

    /**
    * @brief Generate a random key with size DHTKey::keysize
    */
    std::array<uint8_t, DHTKey::keysize> generateRandomDHTKey();

    /**
    * @brief Generate uniform random bytes
    */
    std::vector<uint8_t> generateRandomBytes(size_t nBytes);

    /**
    * @brief Generate one random byte
    */
    inline uint8_t generateRandomByte();

    /**
    * @brief Generates a valid node ID according to BEP42
    * 
    * https://www.bittorrent.org/beps/bep_0042.html
    */
    DHTKey generateNodeIDBasedOnBep42(const boost::asio::ip::address& address);

    /**
    * @brief Verifies if a node ID is valid according to BEP42
    * 
    * https://www.bittorrent.org/beps/bep_0042.html
    */
    static bool verifyNodeIDBasedOnBep42(const DHTKey id, const boost::asio::ip::address& address);

    /**
    * @brief Generates the bep42 verification bytes for a given IP
    */
    static uint32_t getBep42VerificationBytes(const boost::asio::ip::address& address, uint8_t seed);


private:
    std::random_device _rd;
    std::mt19937 _gen;
    std::uniform_int_distribution<uint16_t> _dist{ 0, 0xFF };
};
