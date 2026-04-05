#include <exception>
#include <string>

#include "dhtmessage.hpp"

std::string DHTMessage::toBencode() const {
	bencode::dict root;
	root["t"] = transactionID;

	switch (type) {
	case DHTMessage::Type::QUERY:
		toBencodeQuery(root);
		break;
	case DHTMessage::Type::REPLY:
		toBencodeReply(root);
		break;
	case DHTMessage::Type::ERR:
		toBencodeError(root);
		break;
	}

	return bencode::encode(root);
}

// Static
DHTMessage DHTMessage::fromBencode(const std::string& bencode) {
	DHTMessage msg;
	auto data = bencode::decode(bencode);
	auto root = std::get<bencode::dict>(data);

	// Parse message type
	std::string mtype = std::get<bencode::string>(root["y"]);
	if (mtype == "r") msg.type = DHTMessage::Type::REPLY;
	else if (mtype == "q") msg.type = DHTMessage::Type::QUERY;
	else if (mtype == "e") msg.type = DHTMessage::Type::ERR;
	else msg.type = DHTMessage::Type::UNKNOWN;

	// Parse transaction id
	msg.transactionID = std::get<bencode::string>(root["t"]);

	switch (msg.type) {
	case DHTMessage::Type::QUERY:
		fromBencodeQuery(root, msg);
		break;
	case DHTMessage::Type::REPLY:
		// NOTE: Because we dont know what the original request was at this point we stop parsing.
		// If its a reply the DHTMessage will be returned with partial information, but with the most necessary parts, the transactionID and type.
		// The field queryType should be set after fetching the queryType connected to the transaction ID, then fromBencode on the object should be called
		break;
	case DHTMessage::Type::ERR:
		break;
	}

	return msg;
}

void DHTMessage::fromBencodeQueryReply(const std::string& bencode) {
	if (queryType == DHTMessage::QueryType::UNKNOWN) throw std::invalid_argument("Tried to parse a reply where the quertType was not set!");

	// At this point we already have the Type, QueryType and transactionID

	auto data = bencode::decode(bencode);
	auto root = std::get<bencode::dict>(data);
	bencode::dict reply = std::get<bencode::dict>(root["r"]);

	switch (queryType) {
	case DHTMessage::QueryType::PING:
		fromBencodeQueryReplyPing(reply);
		break;
	case DHTMessage::QueryType::FIND_NODE:
		fromBencodeQueryReplyFindNodes(reply);
		break;
	case DHTMessage::QueryType::GET_PEERS:
		break;
	case DHTMessage::QueryType::ANNOUNCE_PEER:
		break;
	}

}


// Static
DHTMessage DHTMessage::generatePingRequestOrReply(DHTKey id) {
	DHTMessage msg;

	msg.id = id;
	msg.type = DHTMessage::Type::QUERY;
	msg.queryType = DHTMessage::QueryType::PING;

	return msg;
}

// Static
DHTMessage DHTMessage::generateFindNodeQuery(DHTKey self, DHTKey target) {
	DHTMessage msg;

	msg.id = self;
	msg.target = target;
	msg.type = DHTMessage::Type::QUERY;
	msg.queryType = DHTMessage::QueryType::FIND_NODE;

	return msg;
}

// Static
DHTMessage DHTMessage::generateGetPeersQuery(DHTKey self, DHTKey infohash) {
	DHTMessage msg;

	msg.id = self;
	msg.infohash = infohash;
	msg.type = DHTMessage::Type::QUERY;
	msg.queryType = DHTMessage::QueryType::GET_PEERS;

	return msg;

}

// Static
DHTMessage DHTMessage::generateAnnouncePeersQuery(DHTKey self, DHTKey infohash, uint16_t port, std::string token, bool impliedport) {
	DHTMessage msg;

	msg.id = self;
	msg.infohash = infohash;
	msg.port = port;
	msg.token = token;
	msg.impliedport = impliedport;

	return msg;
}

// Static
bool DHTMessage::isQueryReply(const std::string& bencode) {
	return bencode.find(":rd") != std::string::npos;
}

/////////////////////////////////////////////
// Private
/////////////////////////////////////////////

void DHTMessage::toBencodeQueryPing(bencode::dict& root) const {
	root["q"] = "ping";
}

void DHTMessage::toBencodeQueryFindNode(bencode::dict& root) const {
	root["q"] = "find_node";
	root["a"]["target"] = std::string(target.value().getBytes().begin(), target.value().getBytes().end());
}

void DHTMessage::toBencodeQueryGetPeers(bencode::dict& root) const {
	root["q"] = "get_peers";
	root["a"]["info_hash"] = std::string(infohash.value().getBytes().begin(), infohash.value().getBytes().end());
}

void DHTMessage::toBencodeQueryAnnoucePeer(bencode::dict& root) const {
	root["q"] = "announce_peer";
	root["a"]["implied_port"] = impliedport ? "1" : "0";
	root["a"]["info_hash"] = std::string(infohash.value().getBytes().begin(), infohash.value().getBytes().end());
	root["a"]["port"] = port.value();
	root["a"]["token"] = token.value();
}

void DHTMessage::toBencodeQuery(bencode::dict& root) const {
	root["y"] = "q"; // Set query type

	bencode::dict args;
	args["id"] = std::string(id.getBytes().begin(), id.getBytes().end());
	root["a"] = args;

	// Add a version
	root["v"] = "LT\x01\x2f";

	switch (queryType) {
	case DHTMessage::QueryType::PING:
		toBencodeQueryPing(root);
		break;
	case DHTMessage::QueryType::FIND_NODE:
		toBencodeQueryFindNode(root);
		break;
	case DHTMessage::QueryType::GET_PEERS:
		toBencodeQueryGetPeers(root);
		break;
	case DHTMessage::QueryType::ANNOUNCE_PEER:
		toBencodeQueryAnnoucePeer(root);
		break;
	}
}


void DHTMessage::toBencodeError(bencode::dict& root) const {
	throw std::invalid_argument("Bencode error message not implemented yet");
}

void DHTMessage::toBencodeReply(bencode::dict& root) const {
	throw std::invalid_argument("Bencode reply message not implemented yet");
}


////////////////////// FROM
void DHTMessage::fromBencodeQuery(bencode::dict& root, DHTMessage & msg) {
	// Parse query type
	std::string qtype = std::get<bencode::string>(root["q"]);

	if (qtype == "ping") msg.queryType = DHTMessage::QueryType::PING;
	else if (qtype == "find_node") msg.queryType = DHTMessage::QueryType::FIND_NODE;
	else if (qtype == "get_peers") msg.queryType = DHTMessage::QueryType::GET_PEERS;
	else if (qtype == "announce_peer") msg.queryType = DHTMessage::QueryType::ANNOUNCE_PEER;
	else msg.queryType = DHTMessage::QueryType::UNKNOWN;

	// Get args and ID
	bencode::dict args = std::get<bencode::dict>(root["a"]);
	auto idstring = std::get<bencode::string>(args["id"]);
	std::array<uint8_t, DHTKey::keysize> idbytes;
	std::copy(idstring.begin(), idstring.end(), idbytes.begin());
	msg.id = idbytes;

	switch (msg.queryType) {
	case DHTMessage::QueryType::PING:
		// We dont have to do anything
		break;
	case DHTMessage::QueryType::FIND_NODE:
		fromBencodeQueryFindNode(args, msg);
		break;
	case DHTMessage::QueryType::GET_PEERS:
		fromBencodeQueryGetPeers(args, msg);
		break;
	case DHTMessage::QueryType::ANNOUNCE_PEER:
		fromBencodeQueryAnnouncePeer(args, msg);
		break;
	}
}


void DHTMessage::fromBencodeQueryFindNode(bencode::dict& args, DHTMessage& msg) {
	// Get target
	msg.target = std::get<bencode::string>(args["target"]).data();
}

void DHTMessage::fromBencodeQueryGetPeers(bencode::dict& args, DHTMessage& msg) {
	// Get infohash
	msg.target = std::get<bencode::string>(args["info_hash"]).data();

}
void DHTMessage::fromBencodeQueryAnnouncePeer(bencode::dict& args, DHTMessage& msg) {
	// Get implied port
	auto impliedport = std::get<bencode::integer>(args["implied_port"]);
	if (impliedport == 1) msg.impliedport = true;
	else msg.impliedport = false;

	// Get port
	msg.port = std::get<bencode::integer>(args["port"]);

	// Get token
	msg.token = std::get<bencode::string>(args["token"]);
}



void DHTMessage::fromBencodeQueryReplyPing(bencode::dict& reply) {
	id = std::get<bencode::string>(reply["id"]).data();
}

void DHTMessage::fromBencodeQueryReplyFindNodes(bencode::dict& reply) {
	id = std::get<bencode::string>(reply["id"]).data();

	// Parse the nodes, 26 bytes: 20 (ID) + 4 (IP) + 2 (Port)
	std::string nodes_blob = std::get<bencode::string>(reply.at("nodes"));
	for (size_t i = 0; i < nodes_blob.size(); i += 26) {
		// Get IPv4 as uint32_t
		uint32_t ip = 0;
		const uint8_t* p_ip = reinterpret_cast<const uint8_t*>(&nodes_blob.at(i + DHTKey::keysize));
		ip = (p_ip[0] << 24) | (p_ip[1] << 16) | (p_ip[2] << 8) | p_ip[3];

		// Get port as uint16_t
		uint16_t port = 0;
		const uint8_t *p_port = reinterpret_cast<const uint8_t*>(&nodes_blob[i + DHTKey::keysize + 4]);
		port = (p_port[0] << 8) | p_port[1];

		// Add node to node list
		try {
			nodes.push_back(DHTNode({
				DHTKey((uint8_t*)&nodes_blob[i]),
				boost::asio::ip::address_v4(ip),
				port,
				}));
		}
		catch (const std::exception& e) {
			std::cout << e.what() << std::endl;
		}

	}
}