#include <iostream>
#include <fstream>
#include <unordered_map>
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <nlohmann/json.hpp>
#include <httplib.h>
#include <bcrypt/BCrypt.hpp>
#include <ixwebsocket/IXWebSocketServer.h>

using namespace std;
using namespace httplib;
using json = nlohmann::json;

const string USERS_FILE = "users.json";
unordered_map<string, string> sessions; // sessionId → username
unordered_map<string, vector<json>> chatRooms; // roomName → messages
unordered_map<string, set<ix::WebSocket*>> roomMembers; // roomName -> usersWebsocket
unordered_map<ix::WebSocket*, string> membersName; // userWebsocket -> username
mutex chatMutex;

// === Utility ===
string generateSessionId() {
    static int counter = 0;
    return "SID_" + to_string(++counter);
}

bool loadUsers(json &users) {
    ifstream ifs(USERS_FILE);
    if (!ifs.is_open()) return false;
    ifs >> users;
    return true;
}

void saveUsers(const json &users) {
    ofstream ofs(USERS_FILE);
    ofs << users.dump(2);
}


// === for websocket ===
void broadcastToRoom(const std::string& room, const std::string& message) {
    for (auto conn : roomMembers[room]) {
        conn->send(message);
    }
}

// === Main Function ===
int main() {
    chatRooms["General"] = {};
    chatRooms["Game"] = {};
    // Server svr;


    // === 啟動 HTTP 伺服器 ===
    thread httpThread([]() {
        Server svr;
        svr.set_mount_point("/", "./public");

        // === 靜態頁面 ===
        svr.Get("/", [](const Request &, Response &res) {
            res.set_content("<h1>Welcome</h1><a href='/login.html'>Login</a>", "text/html");
        });

        svr.Get("/login", [](const Request &, Response &res) {
            res.set_content("<h1>Login Page</h1>", "text/html");
        });

        // === 註冊 ===
        svr.Post("/register", [](const Request &req, Response &res) {
            auto body = req.body;
            auto data = json::parse(body);
            auto username = data["username"].get<std::string>();
            auto password = data["password"].get<std::string>();

            json users = json::array();
            loadUsers(users);

            for (auto &u : users)
                if (u["username"] == username)
                    return res.set_content(R"({"success":false,"message":"帳號已存在"})", "application/json");

            string hash = BCrypt::generateHash(password);
            users.push_back({{"username", username}, {"password", hash}});
            saveUsers(users);
            res.set_content(R"({"success":true,"message":"註冊成功"})", "application/json");
        });

        // === 登入 ===
        svr.Post("/login", [](const Request &req, Response &res) {
            auto body = req.body;
            auto data = json::parse(body);
            auto username = data["username"].get<std::string>();
            auto password = data["password"].get<std::string>();

            json users = json::array();
            loadUsers(users);

            for (auto &u : users) {
                if (u["username"] == username) {
                    if (BCrypt::validatePassword(password, u["password"])) {
                        string sid = generateSessionId();
                        sessions[sid] = username;
                        res.set_header("Set-Cookie", "session=" + sid);
                        return res.set_content(R"({"success":true,"message":"登入成功"})", "application/json");
                    } else {
                        return res.set_content(R"({"success":false,"message":"密碼錯誤"})", "application/json");
                    }
                }
            }
            res.set_content(R"({"success":false,"message":"帳號不存在"})", "application/json");
        });

        // === 登出 ===
        svr.Post("/logout", [](const Request &req, Response &res) {
            string cookie = req.get_header_value("Cookie");
            if (cookie.find("session=") != string::npos) {
                string sid = cookie.substr(cookie.find("session=") + 8);
                sessions.erase(sid);
            }
            res.set_content(R"({"success":true})", "application/json");
        });

        // === 聊天室列表 ===
        svr.Get("/rooms", [](const Request &, Response &res) {
            vector<string> names;
            for (auto &p : chatRooms) names.push_back(p.first);
            res.set_content(json(names).dump(), "application/json");
        });

        // === 使用者名稱 ===
        svr.Get("/username", [](const Request &req, Response &res) {
            string cookie = req.get_header_value("Cookie");
            if (cookie.find("session=") != string::npos) {
                string sid = cookie.substr(cookie.find("session=") + 8);
                auto it = sessions.find(sid);
                if (it != sessions.end()) {
                    cout << "we found sid " << sid << " " << sessions[sid] << endl;
                    json data = { {"username", it->second} };
                    res.set_content(data.dump(), "application/json");
                } else {
                    cout << "we don't found sid = " << sid << endl;
                }
            }
        });

        // === 新增聊天室 ===
        svr.Post("/addChat", [](const Request &req, Response &res) {
            auto body = req.body;
            auto data = json::parse(body);
            auto chatname = data["chatname"].get<std::string>();
            cout << "get chat name " << chatname << endl;

            if (chatname == "") {
                return res.set_content(R"({"success":false, "message": "請輸入要新增的聊天室名稱"})", "application/json");
            }
            
            if (chatRooms.find(chatname) != chatRooms.end()) {
                return res.set_content(R"({"success":false, "message": "已有相同名稱的聊天室"})", "application/json");
            }

            lock_guard<mutex> lock(chatMutex);
            chatRooms[chatname] = {};
            return res.set_content(R"({"success":true, "message": "成功新增聊天室"})", "application/json");
        });

        cout << "HTTP listening on http://localhost:8080\n";
        svr.listen("127.0.0.1", 8080);
    });

    // === 啟動 WebSocket 伺服器 ===
    ix::initNetSystem();
    ix::WebSocketServer wsServer(9000);

    // wsServer.setOnClientMessageCallback([](auto &conn, auto msg) {
    wsServer.setOnClientMessageCallback([](std::shared_ptr<ix::ConnectionState> connectionState,
                                       ix::WebSocket &conn,
                                       const ix::WebSocketMessagePtr &msg) {
        if (msg->type == ix::WebSocketMessageType::Message) {
            json data = json::parse(msg->str, nullptr, false);
            if (data.is_discarded()) return;

            string event = data.value("event", "");
            string username = data.value("username", "");
            string room = data.value("roomName", "");
            string message = data.value("message", "");

            if (event == "joinRoom") {
                cout << "In Join Room\n";
                cout << event << " " << username << " " << room << " " << message << endl;
                lock_guard<mutex> lock(chatMutex);
                
                json sysMsg = {{"username", "server"}, {"message", username + " 已加入"}};
                broadcastToRoom(room, json{{"event", "receiveMessage"}, {"data", sysMsg}}.dump());
                chatRooms[room].push_back(sysMsg);
                conn.send(json{{"event", "chatHistory"}, {"data", chatRooms[room]}}.dump());
                roomMembers[room].insert(&conn);
                membersName[&conn] = username;

                vector<string> members_array;
                for(auto &i: roomMembers[room]) {
                    members_array.push_back(membersName[i]);
                }
                broadcastToRoom(room, json{{"event", "roomMembers"}, {"data", members_array}}.dump());
            } else if (event == "sendMessage") {
                cout << "In send message\n";
                cout << event << " " << username << " " << room << " " << message << endl;
                lock_guard<mutex> lock(chatMutex);
                json chatMsg = {{"username", username}, {"message", message}};
                chatRooms[room].push_back(chatMsg);
                broadcastToRoom(room, json{{"event", "receiveMessage"}, {"data", chatMsg}}.dump());
            } else if (event == "exitRoom") {
                lock_guard<mutex> lock(chatMutex);
                json sysMsg = {{"username", "server"}, {"message", username + " 已離開"}};
                chatRooms[room].push_back(sysMsg);

                auto it = roomMembers[room].find(&conn);
                if (it != roomMembers[room].end()) {
                    membersName.erase(*it);
                    roomMembers[room].erase(it);
                    cout << "success erase \n";
                }
                broadcastToRoom(room, json{{"event", "receiveMessage"}, {"data", sysMsg}}.dump());

                vector<string> members_array;
                for(auto &i: roomMembers[room]) {
                    members_array.push_back(membersName[i]);
                }
                broadcastToRoom(room, json{{"event", "roomMembers"}, {"data", members_array}}.dump());
            }
        }
    });

    wsServer.listen();
    wsServer.start();

    cout << "WebSocket running on ws://localhost:9000\n";
    httpThread.join();
    wsServer.stop();

    return 0;
}
