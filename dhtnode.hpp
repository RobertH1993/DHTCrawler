#pragma once
#include <string>
#include <array>
#include <boost/asio/ip/address.hpp>

#include "dhtkey.hpp"

class DHTNode {
public:
	DHTNode() {};
	DHTNode(const DHTKey& id, const std::string& ip, uint16_t port);
	DHTNode(const DHTKey& id, const boost::asio::ip::address& ip, uint16_t port);
	DHTNode(const std::string& id, const std::string& ip, uint16_t port);

	const DHTKey& getID() const;
	std::string getIDAsHexString() const;
	std::string getIDAsByteString() const;
	const std::array<uint8_t, DHTKey::keysize>& getIDAsBytes() const;
	std::string asString() const;

	const boost::asio::ip::address& getIP() const;
	uint16_t getPort() const;

	bool operator==(const DHTNode& other) const;
	bool operator==(const DHTKey& other) const;

private:
	DHTKey _id;
	boost::asio::ip::address _ip;
	uint16_t _port;
};