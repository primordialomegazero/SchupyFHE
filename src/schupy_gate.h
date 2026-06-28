#ifndef SCHUPY_GATE_H
#define SCHUPY_GATE_H

#include "schupy_fhe.h"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>
#include <map>
#include <mutex>
#include <atomic>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <thread>

namespace schupy {

// ═══ SCHUPY PROTOCOL (Custom gRPC-like binary protocol) ═══
// Frame format:
//   [MAGIC:4B][VERSION:2B][OP_CODE:2B][FREQ:8B][PAYLOAD_LEN:4B][PAYLOAD:NLB]
// Magic: "SCHP" (0x53434850)
// Version: 0x0001
// Op codes: 0x01=PUT, 0x02=GET, 0x03=ADD, 0x04=MUL, 0x05=HEALTH

constexpr uint32_t SCHUPY_MAGIC = 0x53434850;  // "SCHP"
constexpr uint16_t SCHUPY_VER   = 0x0001;

enum class OpCode : uint16_t {
    PUT    = 0x01,
    GET    = 0x02,
    ADD    = 0x03,
    MUL    = 0x04,
    HEALTH = 0x05
};

struct SchupyFrame {
    uint32_t magic;
    uint16_t version;
    uint16_t op_code;
    double   frequency;
    uint32_t payload_len;
    std::vector<uint8_t> payload;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        auto push = [&](const void* data, size_t len) {
            const uint8_t* bytes = static_cast<const uint8_t*>(data);
            buf.insert(buf.end(), bytes, bytes + len);
        };
        
        push(&magic, 4);
        push(&version, 2);
        push(&op_code, 2);
        push(&frequency, 8);
        push(&payload_len, 4);
        if (!payload.empty()) push(payload.data(), payload.size());
        
        return buf;
    }
    
    static SchupyFrame deserialize(const uint8_t* data, size_t len) {
        SchupyFrame frame{};
        if (len < 20) return frame;
        
        size_t off = 0;
        auto read = [&](void* dst, size_t n) {
            if (off + n <= len) std::memcpy(dst, data + off, n);
            off += n;
        };
        
        read(&frame.magic, 4);
        read(&frame.version, 2);
        read(&frame.op_code, 2);
        read(&frame.frequency, 8);
        read(&frame.payload_len, 4);
        
        if (frame.payload_len > 0 && off + frame.payload_len <= len) {
            frame.payload.resize(frame.payload_len);
            read(frame.payload.data(), frame.payload_len);
        }
        
        return frame;
    }
};

// ═══ HTTP GATEWAY ═══
class SchupyGateway {
private:
    SchupyServer server;
    int port;
    int http_fd;
    int grpc_fd;
    std::atomic<bool> running{false};
    std::vector<std::thread> workers;
    
    // Parse HTTP body
    std::string json_get(const std::string& body, const std::string& key) {
        std::string s = "\"" + key + "\":";
        size_t p = body.find(s);
        if (p == std::string::npos) return "";
        p += s.size();
        while (p < body.size() && body[p] == ' ') p++;
        if (p >= body.size()) return "";
        if (body[p] == '"') {
            p++;
            std::string r;
            while (p < body.size() && body[p] != '"') r += body[p++];
            return r;
        }
        size_t e = p;
        while (e < body.size() && body[e] != ',' && body[e] != '}' && body[e] != ' ') e++;
        return body.substr(p, e - p);
    }
    
    double json_get_double(const std::string& body, const std::string& key) {
        std::string s = json_get(body, key);
        if (s.empty()) return 0.0;
        try { return std::stod(s); } catch (...) { return 0.0; }
    }
    
    // HTTP response
    std::string ok(const std::string& json) {
        return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
               "Content-Length: " + std::to_string(json.size()) + "\r\n"
               "Connection: close\r\nServer: SchupyFHE/3.0\r\n\r\n" + json;
    }
    
    std::string bh() { return ok("{\"status\":\"ok\"}"); }
    
    // Handle HTTP request
    void handle_http(int client_fd) {
        char buf[8192];
        int n = recv(client_fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) { close(client_fd); return; }
        buf[n] = 0;
        std::string req(buf);
        
        size_t bs = req.find("\r\n\r\n");
        std::string body = (bs != std::string::npos) ? req.substr(bs + 4) : "{}";
        std::string action = json_get(body, "action");
        std::string key = json_get(body, "key");
        std::string key1 = json_get(body, "key1");
        std::string key2 = json_get(body, "key2");
        double value = json_get_double(body, "value");
        double freq = json_get_double(body, "frequency");
        if (freq == 0.0) freq = -999.0;
        std::string op = json_get(body, "op");
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(10);
        
        if (action == "put") {
            server.put_client(key, value);
            oss << "{\"status\":\"ok\",\"action\":\"put\",\"key\":\"" << key << "\",\"fhe\":true,\"triforce\":true}";
        } else if (action == "get") {
            double v = server.get(key, freq);
            if (std::isnan(v)) oss << "{\"status\":\"error\",\"error\":\"not_found_or_wrong_frequency\"}";
            else oss << "{\"status\":\"ok\",\"action\":\"get\",\"key\":\"" << key << "\",\"value\":" << v << ",\"triforce\":true}";
        } else if (action == "fhe_compute") {
            double v = server.compute_and_decrypt(key1, key2, op, freq);
            if (std::isnan(v)) oss << "{\"status\":\"error\",\"error\":\"compute_failed\"}";
            else oss << "{\"status\":\"ok\",\"action\":\"fhe_compute\",\"decrypted\":" << v << ",\"computation_blind\":true,\"triforce\":true}";
        } else if (action == "health") {
            auto h = server.health();
            oss << "{\"status\":\"ok\",\"system\":\"SchupyFHE\",\"version\":\"3.0\","
                << "\"triforce\":true,\"effective_freq\":" << h.effective_freq
                << ",\"entropy\":" << h.entropy << ",\"phi\":" << h.phi
                << ",\"lambda\":" << h.lambda << ",\"stored\":" << h.stored
                << ",\"epoch\":" << h.epoch << ",\"schumann_locked\":true}";
        } else {
            oss << "{\"status\":\"ok\"}";
        }
        
        std::string resp = ok(oss.str());
        send(client_fd, resp.c_str(), resp.size(), 0);
        close(client_fd);
    }
    
    // Handle gRPC-like binary protocol
    void handle_grpc(int client_fd) {
        uint8_t buf[4096];
        int n = recv(client_fd, buf, sizeof(buf), 0);
        if (n < 20) { close(client_fd); return; }
        
        auto frame = SchupyFrame::deserialize(buf, n);
        if (frame.magic != SCHUPY_MAGIC) { close(client_fd); return; }
        
        SchupyFrame response;
        response.magic = SCHUPY_MAGIC;
        response.version = SCHUPY_VER;
        response.frequency = 7.83;
        
        switch (static_cast<OpCode>(frame.op_code)) {
            case OpCode::PUT: {
                if (frame.payload.size() >= 8) {
                    double k_hash, val;
                    std::memcpy(&k_hash, frame.payload.data(), 8);
                    std::memcpy(&val, frame.payload.data() + 8, 8);
                    std::string key = "grpc_" + std::to_string(k_hash);
                    server.put_client(key, val);
                    response.op_code = 0x01;
                    response.payload_len = 0;
                }
                break;
            }
            case OpCode::GET: {
                if (frame.payload.size() >= 8) {
                    double k_hash;
                    std::memcpy(&k_hash, frame.payload.data(), 8);
                    std::string key = "grpc_" + std::to_string(k_hash);
                    double v = server.get(key, frame.frequency);
                    response.op_code = 0x02;
                    response.payload.resize(8);
                    std::memcpy(response.payload.data(), &v, 8);
                    response.payload_len = 8;
                }
                break;
            }
            case OpCode::HEALTH: {
                auto h = server.health();
                response.op_code = 0x05;
                response.payload.resize(48);
                size_t off = 0;
                auto push = [&](const void* d, size_t s) {
                    std::memcpy(response.payload.data() + off, d, s);
                    off += s;
                };
                push(&h.effective_freq, 8);
                push(&h.entropy, 8);
                push(&h.phi, 8);
                push(&h.lambda, 8);
                push(&h.epoch, 8);
                push(&h.stored, 8);
                response.payload_len = off;
                break;
            }
            default:
                response.op_code = 0x00;
                response.payload_len = 0;
        }
        
        auto resp_buf = response.serialize();
        send(client_fd, resp_buf.data(), resp_buf.size(), 0);
        close(client_fd);
    }
    
public:
    SchupyGateway(int http_port = 8095, int grpc_port = 8096) 
        : port(http_port) {
        
        // HTTP server
        http_fd = socket(AF_INET, SOCK_STREAM, 0);
        int opt = 1;
        setsockopt(http_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(http_port);
        bind(http_fd, (sockaddr*)&addr, sizeof(addr));
        listen(http_fd, 1024);
        
        // gRPC server
        grpc_fd = socket(AF_INET, SOCK_STREAM, 0);
        setsockopt(grpc_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        addr.sin_port = htons(grpc_port);
        bind(grpc_fd, (sockaddr*)&addr, sizeof(addr));
        listen(grpc_fd, 1024);
        
        running = true;
        
        // HTTP workers
        for (int i = 0; i < 4; i++) {
            workers.emplace_back([this]() {
                while (running) {
                    int cf = accept(http_fd, nullptr, nullptr);
                    if (cf >= 0) handle_http(cf);
                }
            });
        }
        
        // gRPC workers
        for (int i = 0; i < 2; i++) {
            workers.emplace_back([this]() {
                while (running) {
                    int cf = accept(grpc_fd, nullptr, nullptr);
                    if (cf >= 0) handle_grpc(cf);
                }
            });
        }
    }
    
    ~SchupyGateway() {
        running = false;
        close(http_fd);
        close(grpc_fd);
        for (auto& t : workers) if (t.joinable()) t.join();
    }
    
    int get_http_port() const { return port; }
};

} // namespace schupy
#endif
