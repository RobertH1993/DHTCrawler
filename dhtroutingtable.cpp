#include <bit>
#include <string>
#include "dhtroutingtable.hpp"

#include <iostream>

DHTRoutingTable::DHTRoutingTable(const DHTKey& self) : _self(self), _nNodes(0) {
    std::cout << "Self: " << self.toString() << std::endl;
}

void DHTRoutingTable::addDHTNode(DHTKey id, std::string ip, uint16_t port) {
    size_t bucketIndex = calculateBucketIndex(id ^ _self);

    if (_buckets[bucketIndex].size() >= k) return;

    // Check if we already have a node with this ID
    for (const auto& node : _buckets[bucketIndex]) {
        if (id == node) {
            std::cout << "Got an ID thats already in the routing table, skipping" << std::endl;
            return;
        }
    }

    _buckets[bucketIndex].push_back({ id, ip, port });
    _nNodes += 1;

    std::cout << "Added node to routing table, IP: " << ip << ", port: " << std::to_string(port) << ", bucket index:" << bucketIndex << std::endl;
    std::cout << "Total nodes in table: " << std::to_string(_nNodes) << std::endl;
}

void DHTRoutingTable::addDHTNode(const DHTNode& node) {
    size_t bucketIndex = calculateBucketIndex(node.getID() ^ _self);


    if (_buckets[bucketIndex].size() >= k) {
        std::cout << "bucket " << bucketIndex << ", is full, n: " << _buckets[bucketIndex].size() << std::endl;
        //return;
    }

    // Check if we already have a node with this ID
    for (const auto& knownNode : _buckets[bucketIndex]) {
        if (node == knownNode) {
            std::cout << "Got an ID thats already in the routing table, skipping" << std::endl;
            return;
        }
    }

    std::cout << "Inserting " << node.getIDAsHexString() << ", into bucket: " << bucketIndex << std::endl;
    _buckets[bucketIndex].push_back({ node.getID(), node.getIP(), node.getPort()});
    _nNodes += 1;
    std::cout << "added node: " << node.getIDAsHexString() << std::endl;
}

std::vector<DHTNode> DHTRoutingTable::getClosestNodes(const DHTKey& key, size_t max) const {
    std::vector<DHTNode> nodes;
    if (_nNodes == 0) return nodes;

    nodes.reserve(max);
    size_t ideal_bucket = calculateBucketIndex(key ^ _self);
    int upperIndex = ideal_bucket;
    int lowerIndex = ideal_bucket - 1;

    // TODO filter on the state of nodes too, we should only reply with good nodes
    // Good nodes have replied to some of our querys, and have been contacted succesfully recently.

    while (nodes.size() < max && (lowerIndex >= 0 || upperIndex < nbuckets)) {
        if (upperIndex < nbuckets) {
            for (const auto& node : _buckets[upperIndex]) {
                if (nodes.size() >= max) break;
                nodes.push_back(node);
            }
        }
        upperIndex += 1;

        if (lowerIndex >= 0) {
            for (const auto& node : _buckets[lowerIndex]) {
                if (nodes.size() >= max) break;
                nodes.push_back(node);
            }
        }
        lowerIndex -= 1;
    }


    // Sort nodes according to distance
    std::sort(nodes.begin(), nodes.end(), [&](const DHTNode& a, const DHTNode& b) {
        return (a.getID() ^ key) < (b.getID() ^ key);
    });

    return nodes;
}

void DHTRoutingTable::printBuckets() {
    DHTUtils du;


    for (const auto& bucket : _buckets) {
        std::cout << "-====== bucket ======-" << std::endl;
        for (const auto& node : bucket) {
            std::cout << node.asString();
            if (du.verifyNodeIDBasedOnBep42(node.getID(), node.getIP())) {
                std::cout << "(VERIFIED)" << std::endl;
            }
            else {
                std::cout << std::endl;
            }
        }
    }
}


size_t DHTRoutingTable::calculateBucketIndex(const std::array<uint8_t, DHTKey::keysize>& distance) const {
    size_t byteIndex = 0;
    for (uint8_t byte : distance) {
        if (byte != 0) {
            return (byteIndex * 8) + std::countl_zero(byte);
        }
        byteIndex++;
    }
    return nbuckets - 1;
}