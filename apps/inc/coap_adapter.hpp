#ifndef __coap_adapter_hpp__
#define __coap_adapter_hpp__

#include <iostream>
#include <sstream>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <functional>

#include <ace/Log_Msg.h>

#include "cbor_adapter.hpp"
#include "lwm2m_adapter.hpp"
#include "lwm2m_telemetry_pack.hpp"   // telemetry::Sample for the Send report callback

extern "C" {
    #include "dtls.h"
    #define ZIP_DISABLE_DEPRECATED
    #include <zlib.h>
}

namespace lwm2m { class RegistrationServer; }
namespace lwm2m { class SendServer; }
namespace lwm2m { class RegistrationClient; }
namespace lwm2m { class DmClient; }
namespace lwm2m { namespace bootstrap { class Server; } }
namespace lwm2m { namespace bootstrap { class Client; } }

class CoAPAdapter {
    public:
        struct CoAPOptions {
            /// @brief This is same as type, This could be encoded in either 4bits, 8bits or 16bits
            std::uint32_t optiondelta;
            /// @brief This is type length, This could be encoded in either 4bits, 8bits or 16bits
            std::uint32_t optionlength;
            /// @brief This is value part of type
            std::string optionvalue;
        };
        struct CoAPHeader {
            std::uint8_t ver;
            std::uint8_t type;
            std::uint8_t tokenlength;
            std::uint8_t code;
            std::uint16_t msgid;
        };
        struct CoAPMessage {
            CoAPHeader coapheader;
            /// @brief  Token length could be between 0 and 8 bytes long.
            std::vector<std::uint8_t> tokens;
            std::vector<CoAPOptions> uripath;
            bool ismorebitset;
            std::string payload;
        };

        CoAPAdapter();
        ~CoAPAdapter();
        /**
         * @brief 
         * 
         * @param session 
         * @param in 
         * @return std::int32_t 
         */
        std::int32_t processRequest(bool isAmIClient, session_t *session, std::string &in, std::vector<std::string>& out);
        std::int32_t processRequest(bool isAmIClient, const std::string& in, std::vector<std::string>& out);
        /**
         * @brief 
         * 
         * @param in 
         * @param coapmessage 
         * @return std::int32_t 
         */
        std::int32_t parseRequest(const std::string& in, CoAPMessage& coapmessage);
        /**
         * @brief 
         * 
         * @param message 
         * @return std::string 
         */
        std::string buildResponse(const CoAPMessage& message);
        /// Build a 4-byte CoAP Reset (RST) echoing `message`'s message-id. The
        /// RFC 7252 §4.3 answer to an empty Confirmable (a CoAP ping / NAT
        /// keepalive); also the safe reply to anything we can't process.
        std::string buildReset(const CoAPMessage& message);
        /// True (and consumes the message) when `m` is an empty CoAP message
        /// (code 0.00): a Confirmable empty → RST appended to `out` (ping reply);
        /// a Reset / empty Non-confirmable → dropped. Keeps empties out of the
        /// request dispatcher. Caller returns immediately when this returns true.
        bool handleEmptyMessage(const CoAPMessage& m, std::vector<std::string>& out);
        /**
         * @brief
         *
         * @param message
         * @return std::string
         */
        std::string buildRegistrationAck(const CoAPMessage& message);
        /**
         * @brief 
         * 
         * @param message 
         * @return std::string 
         */
        std::string buildPushContinue(const CoAPMessage& message);
        /**
         * @brief 
         * 
         * @param message 
         * @return std::string 
         */
        std::string buildPushAck(const CoAPMessage& message);
        /**
         * @brief 
         * 
         * @param input 
         * @param output 
         * @return true 
         * @return false 
         */
        bool uncompress(const std::string &input, std::string &output);
        /**
         * @brief 
         * 
         * @param input 
         * @param output 
         * @return true 
         * @return false 
         */
        bool compress(const std::string &input, std::string &output);
        /**
         * @brief 
         * 
         * @param input 
         * @param fileName 
         * @return true 
         * @return false 
         */
        bool writeIntoFile(const std::string &input, const std::string& fileName);
        /**
         * @brief 
         * 
         * @param input 
         * @param request 
         * @return true 
         * @return false 
         */
        bool buildRequest(const std::string &input, std::vector<std::string>& request);
        /**
         * @brief 
         * 
         * @param uri 
         * @param query 
         * @param request 
         * @param cf 
         * @param out 
         * @return true 
         * @return false 
         */
        bool serialisePOST(const std::vector<std::string> &uri, const std::vector<std::string> &query, const std::vector<std::string>& request,
                           const std::uint16_t& cf, std::vector<std::string>& out);
        /**
         * @brief 
         * 
         * @param uri 
         * @param query 
         * @param request 
         * @param cf 
         * @param method 
         * @param out 
         * @return true 
         * @return false 
         */
        bool serialise(const std::vector<std::string> &uri, const std::vector<std::string> &query, const std::vector<std::string>& request,
                           const std::uint16_t& cf, const std::uint8_t& method, std::vector<std::string>& out);

        std::string getRequestType(std::uint32_t type) {
            return(RequestType[type]);
        }

        std::string getMethodCode(std::uint32_t code) {
            return(MethodCode[code]);
        }

        std::uint32_t getMethodCode(std::string code) {
            return(MethodCodeByName[code]);
        }
        std::string getResponseCode(std::string statuscode) {
            return(ResponseCode[statuscode]);
        }

        std::string getUriStr(std::uint32_t opt) {
            return(getOptionNumber(opt));
        }

        std::string getOptionNumber(std::uint32_t opt) {
            return(OptionNumber[opt]);
        }

        std::string getContentFormat(std::uint32_t cf) {
            return(ContentFormat[cf]);
        }

        std::uint32_t getContentFormat(std::string cf) {
            return(ContentFormatByName[cf]);
        }
        std::uint32_t SumOptionNumber(std::uint32_t optnumber) {
            cumulativeOptionNumber += optnumber;
            return(cumulativeOptionNumber);
        }

        void resetCummulativeOptionNumber() {
            cumulativeOptionNumber = 0;
        }
        
        void dumpCoAPMessage(const CoAPMessage& coapMessage);

        std::string getResponse() {
            return(response);
        }

        CBORAdapter& getCBORAdapter() {
            return(cborAdapter);
        }

        bool isLwm2mUri(const CoAPMessage& message, std::string& uriName, std::uint32_t& oid, std::uint32_t& oiid, std::uint32_t& rid, std::uint32_t& riid) {
            auto it = std::find_if(message.uripath.begin(), message.uripath.end(), [&](const auto& ent) -> bool {
                return((ent.optionvalue == "rd") || (ent.optionvalue == "bs"));
            });

            if(it != message.uripath.end()) {
                auto &ent = *it;
                uriName = ent.optionvalue;
                return(true);
            }

            return(isLwm2mUriObject(message, oid, oiid, rid, riid));
        }

        bool isLwm2mUriObject(const CoAPMessage& message, std::uint32_t& oid, std::uint32_t& oiid, std::uint32_t& rid, std::uint32_t& riid) {
            bool ret = false;
                        
            if(!message.uripath.empty() && message.uripath.size() > 0 && !getUriStr(message.uripath.at(0).optiondelta).compare("Uri-Path") &&
                std::isdigit(message.uripath.at(0).optionvalue.at(0))) {
                oid = std::stoi(message.uripath.at(0).optionvalue);
                ret = true;
            }
            
            if(!message.uripath.empty() && message.uripath.size() > 1 && !getUriStr(message.uripath.at(1).optiondelta).compare("Uri-Path") &&
            std::isdigit(message.uripath.at(1).optionvalue.at(0))) {
                oiid = std::stoi(message.uripath.at(1).optionvalue);
                ret = true;
            }
            
            if(!message.uripath.empty() && message.uripath.size() > 2 && !getUriStr(message.uripath.at(2).optiondelta).compare("Uri-Path") &&
            std::isdigit(message.uripath.at(2).optionvalue.at(0))) {
                rid = std::stoi(message.uripath.at(2).optionvalue);
            }

            if(!message.uripath.empty() && message.uripath.size() > 3 && !getUriStr(message.uripath.at(3).optiondelta).compare("Uri-Path") &&
            std::isdigit(message.uripath.at(3).optionvalue.at(0))) {
                riid = std::stoi(message.uripath.at(3).optionvalue);
            }
            
            return(ret);
        }

        bool isCoAPUri(const CoAPMessage& message, std::string& uri) {
            auto it = std::find_if(message.uripath.begin(), message.uripath.end(), [&](const auto& ent) -> bool {
                auto iter = std::find_if(CoAPUri.begin(), CoAPUri.end(), [&](const auto& elm) -> bool {
                    return(ent.optionvalue == elm);
                });
                return(iter != CoAPUri.end());
            });

            if(it != message.uripath.end()) {
                auto &ent = *it;
                uri = ent.optionvalue;
                return(true);
            }

            return(false);
        }

        std::string getEndPoint(const CoAPMessage& message) {
            auto it = std::find_if(message.uripath.begin(), message.uripath.end(), [&](const auto& ent) -> bool {
                return(!OptionNumber[ent.optiondelta].compare(0, 9,"Uri-Query") && (!ent.optionvalue.compare(0, 2, "ep")));
            });

            if(it != message.uripath.end()) {
                auto &elm = *it;
                /// @brief returns the serialnumber, i.e. ep="Asder123456"
                return(elm.optionvalue.substr(3));
            }

            return(std::string());
        }

        std::string getContentFormat(const CoAPMessage& coapmessage ) {
            auto it = std::find_if(coapmessage.uripath.begin(), coapmessage.uripath.end(), [&](const auto& ent) -> bool {
                return(OptionNumber[ent.optiondelta] == "Content-Format");
            });

            if(it != coapmessage.uripath.end()) {
                ACE_DEBUG((LM_DEBUG,
                           ACE_TEXT("%D lwm2m:thread:%t %M %N:%l value=%C cf=%u\n"),
                           it->optionvalue.c_str(),
                           static_cast<unsigned>(::ntohs(atoi(it->optionvalue.c_str())))));
                return(getContentFormat(::ntohs(atoi(it->optionvalue.c_str()))));
            }

            return(getContentFormat(0));
        }

        std::shared_ptr<LwM2MAdapter>& lwm2mAdapter() {
            return(m_lwm2mAdapter);
        }

        /// PSK identity of the session the next processRequest() is for.
        void peerIdentity(std::string identity) {
            m_peerIdentity = std::move(identity);
        }

        /// L3: optional Registration handler. When set, processRequest()
        /// forwards /rd-family CoAP messages here before falling back to
        /// the legacy buildRegistrationAck path. Set by the wrapping
        /// ServiceContext_t at startup; nullptr means "no Registration
        /// support" (e.g. the LwM2MClient context on the client side).
        void registrationServer(std::shared_ptr<lwm2m::RegistrationServer> rs) {
            m_regServer = std::move(rs);
        }
        std::shared_ptr<lwm2m::RegistrationServer>& registrationServer() {
            return m_regServer;
        }

        /// v2 Send: optional server-side receiver for POST /dp (LwM2M Send).
        /// Purely additive — /dp matches no other route, so attaching this
        /// cannot change /bs, /rd, or /push dispatch. nullptr means "no Send
        /// support". The samples are surfaced via onSendReport(); persistence
        /// (e.g. to a telemetry store) is the caller's choice, deferred.
        void sendServer(std::shared_ptr<lwm2m::SendServer> ss) {
            m_sendServer = std::move(ss);
        }
        /// Callback fired with the decoded samples of each accepted /dp Send
        /// (base path = SenML bn, e.g. "/33000/0/"). The ACK is shipped
        /// regardless; this is the report hook the wrapping context wires to
        /// persist or log. Optional.
        using SendReportCb = std::function<void(
            const std::string& basePath,
            const std::vector<lwm2m::telemetry::Sample>& samples,
            const std::string& peerHost, std::uint16_t peerPort)>;
        void onSendReport(SendReportCb cb) { m_sendReportCb = std::move(cb); }

        /// L4: optional Bootstrap server. Attached on the
        /// BootstrapServer ServiceContext_t. Same dispatch shape as
        /// `registrationServer()`.
        void bootstrapServer(std::shared_ptr<lwm2m::bootstrap::Server> bs) {
            m_bsServer = std::move(bs);
        }
        std::shared_ptr<lwm2m::bootstrap::Server>& bootstrapServer() {
            return m_bsServer;
        }

        /// L5: optional DM client. Attached on the LwM2MClient
        /// ServiceContext_t. Handles inbound /{oid}[…] requests from the
        /// registered LwM2M Server.
        void dmClient(std::shared_ptr<lwm2m::DmClient> dm) {
            m_dmClient = std::move(dm);
        }
        std::shared_ptr<lwm2m::DmClient>& dmClient() {
            return m_dmClient;
        }

        /// L9: optional Bootstrap client. Attached on the LwM2MClient
        /// ServiceContext_t once the client kicks off bootstrap. Handles
        /// inbound PUT /0/{iid}, PUT /1/{iid}, DELETE /, and POST /bs
        /// during the bootstrap window. Dispatch order in processRequest
        /// is /bs server → /rd → /{oid}* DM → bootstrap-client → legacy.
        void bootstrapClient(std::shared_ptr<lwm2m::bootstrap::Client> bc) {
            m_bsClient = std::move(bc);
        }
        std::shared_ptr<lwm2m::bootstrap::Client>& bootstrapClient() {
            return m_bsClient;
        }

        /// L9 / FUP-2: optional Registration client. processRequest's
        /// ACK short-circuit forwards Acknowledgement-typed inbound
        /// frames here so the FSM advances past AwaitingRegisterAck on
        /// receipt of Leshan's 2.01 Created. nullptr → ACKs are still
        /// dropped silently (matching the pre-FUP-2 behaviour).
        void registrationClient(std::shared_ptr<lwm2m::RegistrationClient> rc) {
            m_regClient = std::move(rc);
        }
        std::shared_ptr<lwm2m::RegistrationClient>& registrationClient() {
            return m_regClient;
        }

        /// Server-side response sink. A DM server sends its own GET/Read
        /// requests (e.g. the cert-status poll /2048/0/4); the device's
        /// 2.xx response would otherwise be dropped. When set, processRequest
        /// routes any response-class inbound (code class >= 2) to this handler
        /// for the server role instead of dispatching it as a request. The
        /// caller correlates by token (CoAPMessage.tokens) and reads the value
        /// from CoAPMessage.payload. nullptr → responses dropped (prior
        /// behaviour).
        void dmResponseHandler(std::function<void(const CoAPMessage&)> h) {
            m_dmRspHandler = std::move(h);
        }

        /// Takes the Bootstrap writes and Finish that follow the reply to
        /// /bs, to send them to `host`:`port` one at a time, resending each
        /// until acknowledged. nullptr → they all go out with the reply.
        using BsSender = std::function<void(const std::string& host,
                                            std::uint16_t port,
                                            std::vector<std::string> frames)>;
        void bsSender(BsSender s) { m_bsSender = std::move(s); }

        /// Server-side hook for every Acknowledgement and Reset, empty or
        /// piggybacked, with its message id: the request it answers need not
        /// be sent again. nullptr → no-op.
        void ackHandler(std::function<void(std::uint16_t)> h) {
            m_ackCb = std::move(h);
        }

        /// Client-side hook for the 2.04 ACK to one of OUR confirmable Sends
        /// (POST /dp). Fired for every inbound Acknowledgement alongside the
        /// RegistrationClient FSM; the callback correlates by message-id
        /// (CoAPMessage.coapheader.msgid) against the in-flight Send and ignores
        /// non-matching acks. Send and registration Update are serialized by the
        /// client tick so their 2.04s never overlap. nullptr → no-op.
        void sendAckHandler(std::function<void(const CoAPMessage&)> h) {
            m_sendAckCb = std::move(h);
        }

        std::vector<std::string> handleLwM2MObjects(const CoAPAdapter::CoAPMessage& message, std::string uri, std::uint32_t oid,
                                                    std::uint32_t oiid, std::uint32_t rid, std::uint32_t riid);

    private:
        /// A server resends a request whose answer was lost: it gets the same
        /// answer and is not carried out again (RFC 7252 section 4.5). True
        /// if `message` was a DM request, with the answer in `response`.
        bool dispatchDm(const CoAPMessage& message, std::string& response);

        struct Answered {
            std::string request;  ///< Everything that identifies it.
            std::string response;
            std::chrono::steady_clock::time_point at;
        };
        std::deque<Answered> m_answered;

        std::shared_ptr<lwm2m::RegistrationServer>    m_regServer;
        std::string m_peerIdentity;
        std::shared_ptr<lwm2m::SendServer>            m_sendServer;
        SendReportCb                                  m_sendReportCb;
        std::shared_ptr<lwm2m::bootstrap::Server>     m_bsServer;
        std::shared_ptr<lwm2m::DmClient>              m_dmClient;
        std::shared_ptr<lwm2m::bootstrap::Client>     m_bsClient;
        std::shared_ptr<lwm2m::RegistrationClient>    m_regClient;
        std::function<void(const CoAPMessage&)>       m_dmRspHandler;
        std::function<void(const CoAPMessage&)>       m_sendAckCb;
        std::function<void(std::uint16_t)> m_ackCb;
        BsSender m_bsSender;

        std::unordered_map<std::uint32_t, std::string> OptionNumber;
        std::unordered_map<std::uint32_t, std::string> ContentFormat;
        std::unordered_map<std::string, std::uint32_t> ContentFormatByName;
        std::unordered_map<std::string, std::string> ResponseCode;
        std::unordered_map<std::uint32_t, std::string> MethodCode;
        std::unordered_map<std::string,  std::uint32_t> MethodCodeByName;
        std::unordered_map<std::uint32_t, std::string> RequestType;
        std::vector<std::string> CoAPUri;
        std::string response;
        std::uint32_t cumulativeOptionNumber;
        CBORAdapter cborAdapter;
        std::shared_ptr<LwM2MAdapter> m_lwm2mAdapter;

};




#endif /*__coap_adapter_hpp__*/