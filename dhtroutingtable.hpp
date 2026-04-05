#pragma once
#include "dhtkey.hpp"
#include "dhtnode.hpp"

class DHTRoutingTable {
public:
	static constexpr size_t nbuckets = (DHTKey::keysize * 8);
	static constexpr size_t k = 8;

	DHTRoutingTable(const DHTKey& self);

	void addDHTNode(DHTKey id, std::string ip, uint16_t port);
	void addDHTNode(const DHTNode& node);
	std::vector<DHTNode> getClosestNodes(const DHTKey& key, size_t max = k) const;

	void printBuckets();

private:
	const DHTKey& _self;
	std::array<std::list<DHTNode>, nbuckets> _buckets;
	size_t _nNodes;

	size_t calculateBucketIndex(const std::array<uint8_t, DHTKey::keysize>& distance) const;
};