#include "dhtnode.hpp"
//#include <boost/asio/ip/address.hpp>


DHTNode::DHTNode(const DHTKey& id, const std::string& ip, uint16_t port) : _id(id), _ip(boost::asio::ip::make_address(ip)), _port(port) {}

DHTNode::DHTNode(const DHTKey& id, const boost::asio::ip::address& ip, uint16_t port) : _id(id), _ip(ip), _port(port) {}

DHTNode::DHTNode(const std::string& id, const std::string& ip, uint16_t port) : _id(id), _ip(boost::asio::ip::make_address(ip)), _port(port) {}

const DHTKey& DHTNode::getID() const {
	return _id;
}

std::string DHTNode::getIDAsHexString() const {
	return _id.toString();
}

std::string DHTNode::getIDAsByteString() const {
	return std::string(_id.getBytes().begin(), _id.getBytes().end());
}

const std::array<uint8_t, DHTKey::keysize>& DHTNode::getIDAsBytes() const {
	return _id.getBytes();
}

std::string DHTNode::asString() const {
	return getIDAsHexString() + ":" + _ip.to_string() + ":" + std::to_string(_port);
}

const boost::asio::ip::address& DHTNode::getIP() const {
	return _ip;
}

uint16_t DHTNode::getPort() const {
	return _port;
}

bool DHTNode::operator==(const DHTNode& other) const {
	return _id == other._id;
}

bool DHTNode::operator==(const DHTKey& other) const {
	return _id == other;
}