#pragma once

#include <vector>
#include <string>
#include <optional>

#include "dhtkey.hpp"
#include "dhtnode.hpp"

#include "bencode.hpp"

class DHTMessage {
public:
    enum class Type {
        UNKNOWN = 0,
        QUERY,
        REPLY,
        ERR
    };

    enum class QueryType {
        UNKNOWN = 0,
        PING,
        FIND_NODE,
        GET_PEERS,
        ANNOUNCE_PEER
    };

    DHTKey id;
    std::string ip;
    std::string transactionID;
    Type type;
    QueryType queryType;


    std::vector<DHTNode> nodes;
    std::vector<std::pair<std::string, uint16_t>> peers;
    std::optional<std::string> token;
    std::optional<DHTKey> target;
    std::optional<DHTKey> infohash;
    std::optional<bool> impliedport;
    std::optional<uint16_t> port;
    
    DHTMessage() : type(DHTMessage::Type::UNKNOWN), queryType(DHTMessage::QueryType::UNKNOWN) {};

    static DHTMessage generatePingRequestOrReply(DHTKey id);
    static DHTMessage generateFindNodeQuery(DHTKey self, DHTKey target);
    static DHTMessage generateFindNodeResponse(DHTKey self, std::vector<DHTNode> nodes);
    static DHTMessage generateGetPeersQuery(DHTKey self, DHTKey infohash);
    static DHTMessage generateAnnouncePeersQuery(DHTKey self, DHTKey infohash, uint16_t port, std::string token, bool impliedport = false);

    /**
    * @brief Checks if the given bencode string contains a query reply
    */
    static bool isQueryReply(const std::string& bencode);

    /*
    * @brief Creates a DHTMessage from a bencode string
    * 
    * @params bencode String containing the bencode as received by the socket
    */
    static DHTMessage fromBencode(const std::string& bencode);

    /**
    * @brief Creates a DHTMessage from a bencode query reply
    * 
    * @params bencode String containing the bencode reply
    * 
    * @param type The type set from the transaction ID matching the request
    */
    void fromBencodeQueryReply(const std::string& bencode);

    /**
    * @brief Serialize a DHTMessage to a bencode string
    */
    std::string toBencode() const;

private:
    void toBencodeQuery(bencode::dict& root) const;             // Queries
    void toBencodeQueryPing(bencode::dict& root) const;
    void toBencodeQueryFindNode(bencode::dict& root) const;
    void toBencodeQueryGetPeers(bencode::dict& root) const;
    void toBencodeQueryAnnoucePeer(bencode::dict& root) const;
    void toBencodeError(bencode::dict& root) const;             // Errors
    void toBencodeReply(bencode::dict& root) const;             // Replies


    static void fromBencodeQuery(bencode::dict& root, DHTMessage& msg);
    static void fromBencodeQueryFindNode(bencode::dict& args, DHTMessage& msg);
    static void fromBencodeQueryGetPeers(bencode::dict& args, DHTMessage& msg);
    static void fromBencodeQueryAnnouncePeer(bencode::dict& args, DHTMessage& msg);


    void fromBencodeQueryReplyPing(bencode::dict& reply);
    void fromBencodeQueryReplyFindNodes(bencode::dict& reply);

};