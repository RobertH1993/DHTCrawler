#include <iostream>
#include <string>
#include <array>
#include <boost/asio.hpp>
#include <algorithm>

#include "bencode.hpp"
#include "magneturl.h"
#include "dhtkey.hpp"
#include "dhtnode.hpp"
#include "dhtroutingtable.hpp"
#include "dhtmessage.hpp"

using boost::asio::ip::udp;

struct NodeInfo {
    std::array<UINT8, 20> id;
    std::string ip;
    uint16_t port;
};




int main() {
    DHTUtils du;


    boost::asio::ip::address self_ip = boost::asio::ip::make_address("77.170.18.140"); // Change to your own remote IP
    DHTKey self_id{du.generateNodeIDBasedOnBep42(self_ip)};
    DHTNode self{ self_id, self_ip, 6886 };
    DHTRoutingTable rt{ self_id };


    auto pingMessage = DHTMessage::generateGetPeersQuery(self_id, self_id);
    pingMessage.transactionID = "aa";
    std::cout << pingMessage.toBencode() << std::endl;

        boost::asio::io_context io_context;

        std::vector<DHTNode> egiable_nodes = { 
            DHTNode{"0000000000000000000000000000000000000000", "87.98.162.88", 6881},

            DHTNode{"0000000000000000000000000000000000000002", "27.204.210.5", 44637},
            DHTNode{"0000000000000000000000000000000000000003", "46.150.90.207", 27861}
        
        };

    std::vector<DHTNode> alreadyContacted;
    while (true) {
        for (const DHTNode& egiable_node : egiable_nodes) {
            // 1. Sla de data eerst op! (Voorkomt crash door tijdelijke string)
            std::string dataToSend = pingMessage.toBencode();

            // 2. Setup endpoint en socket
            udp::endpoint receiver_endpoint(egiable_node.getIP(), egiable_node.getPort());
            udp::socket socket(io_context);
            socket.open(udp::v4());

            std::vector<char> reply(4096);
            size_t reply_length = 0;
            udp::endpoint sender_endpoint;

            try {
                std::cout << "Send to: " << receiver_endpoint << std::endl;

                socket.send_to(boost::asio::buffer(dataToSend), receiver_endpoint);
                alreadyContacted.push_back(egiable_node);

                // Timeout
                DWORD timeout = 300;
                setsockopt(socket.native_handle(), SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

                reply_length = socket.receive_from(boost::asio::buffer(reply), sender_endpoint);
                socket.close();
            }
            catch (const boost::system::system_error& e) {
                socket.close();
                continue;
            }
            catch (const std::exception& e) {
                std::cout << "Algemene fout: " << e.what() << std::endl;
                socket.close();
            }

            DHTMessage replymsg;
            replymsg.type = DHTMessage::Type::REPLY;
            replymsg.queryType = DHTMessage::QueryType::FIND_NODE;
            std::string bencodeReply(reply.data(), reply_length);

            try {
                replymsg.fromBencodeQueryReply(bencodeReply);
            }
            catch (const std::exception& e) {
                std::cout << "Failed to parse reply" << std::endl;
                continue;
            }


            for (const DHTNode& node : replymsg.nodes) {
                rt.addDHTNode(node);
            }
        }
        auto new_nodes = rt.getClosestNodes(self_id, 16);

        std::vector<DHTNode> results;
        for (const auto& a : new_nodes) {
            bool found = false;
            for (const auto& b : alreadyContacted) {
                if (a == b) {
                    found = true;
                    break;
                }
            }
            if (!found) results.push_back(a);
        }

        egiable_nodes = results;
        if (egiable_nodes.size() == 0) break;
    }


    std::cout << "closest nodes:" << std::endl;
    rt.printBuckets();

    return 0;
}
