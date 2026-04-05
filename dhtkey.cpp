
#include <stdexcept>
#include <boost/algorithm/hex.hpp>
#include <boost/crc.hpp>
#include <iostream> //Debug

#include "dhtkey.hpp"
#include "dhtnode.hpp"

DHTKey::DHTKey(const std::string& id) {
	if (id.length() != keysize * 2) throw std::invalid_argument("Node ID should be exactly" + std::to_string(keysize * 2) + "characters long, got: " + std::to_string(id.length()) + ", chracters");
	boost::algorithm::unhex(id, _id.begin());
}

DHTKey::DHTKey(const std::array<uint8_t, keysize>& id) : _id(id) {}

DHTKey::DHTKey(const uint8_t* bytes) {
	std::copy(bytes, bytes + keysize, _id.begin());
}

std::string DHTKey::toString() const{
	std::string hex_id;
	hex_id.reserve(40);

	boost::algorithm::hex(_id.begin(), _id.end(), std::back_inserter(hex_id));
	return hex_id;
}

std::array<uint8_t, DHTKey::keysize> DHTKey::operator^(const DHTKey& other) const {
	std::array<uint8_t, DHTKey::keysize> distance;
	for (size_t i = 0; i < DHTKey::keysize; i++) {
		distance[i] = this->_id[i] ^ other._id[i];
	}
	return distance;
}


bool DHTKey::operator==(const DHTKey& other) const {
	return _id == other._id;
}

void DHTKey::operator=(const char* bytes) {
	std::copy(bytes, bytes + keysize, _id.begin());
}

const std::array<uint8_t, DHTKey::keysize>& DHTKey::getBytes() const{
	return _id;
}


////////////////////////////////////////////
/// DHT utils
////////////////////////////////////////////

std::vector<uint8_t> DHTUtils::generateRandomBytes(size_t nBytes) {
	std::vector<uint8_t> randomBytes(nBytes);
	std::generate(randomBytes.begin(), randomBytes.end(), [this]() {
			return static_cast<uint8_t>(_dist(_gen));
		});
	return randomBytes;
}

inline uint8_t DHTUtils::generateRandomByte() {
	return static_cast<uint8_t>(_dist(_gen));
}

std::array<uint8_t, DHTKey::keysize> DHTUtils::generateRandomDHTKey() {
	std::array<uint8_t, DHTKey::keysize> randomKey;
	std::generate(randomKey.begin(), randomKey.end(), [this]() {
			return static_cast<uint8_t>(_dist(_gen));
		});
	return randomKey;
}

uint32_t DHTUtils::getBep42VerificationBytes(const boost::asio::ip::address& address, uint8_t seed) {
	if (address.is_v4()) {
		// Mask the IP
		auto ip_bytes = address.to_v4().to_bytes();
		boost::asio::ip::address_v4::bytes_type masked_ip;
		for (size_t i = 0; i < 4; i++) {
			masked_ip[i] = ip_bytes[i] & bep42_ipv4_mask[i];
		}
		uint8_t r = seed & 0x7;
		masked_ip[0] |= r << 5;

		// Generate CRC
		crc_32c_type result;
		result.process_bytes(masked_ip.data(), 4);
		uint32_t crc = result.checksum();

		return crc;
	}

	throw std::invalid_argument("Provided IP is not supported!");
	return 0;
}

DHTKey DHTUtils::generateNodeIDBasedOnBep42(const boost::asio::ip::address& address) {
	auto id = generateRandomDHTKey();

	uint8_t seed = generateRandomByte();
	uint32_t verification_bytes = getBep42VerificationBytes(address, seed);

	id[0] = (verification_bytes >> 24) & 0xff;
	id[1] = (verification_bytes >> 16) & 0xff;
	id[2] = ((verification_bytes >> 8) & 0xf8) | (id[2] & 0x07);
	id[19] = seed;

	return DHTKey(id);
}


bool DHTUtils::verifyNodeIDBasedOnBep42(const DHTKey id, const boost::asio::ip::address& address) {

	auto id_bytes = id.getBytes();
	uint8_t seed = id_bytes[19];
	uint32_t verification_bytes = (id_bytes[0] << 24) | (id_bytes[1] << 16) | ((id_bytes[2] << 8) & 0xf800);

	return verification_bytes == getBep42VerificationBytes(address, seed);
}