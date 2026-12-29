#define NOMINMAX
#include <windows.h>
#include <random>
#include <vector>
#include "eos.h"

namespace eos { void (*log)(const char*) = nullptr; bool testFresh = false, testFail = false; }
static const char* ALPH = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // ohne 0/O und 1/I
std::string eos::newId() { static std::random_device r; std::string s; int c = 7; for (int i = 0; i < 7; i++) { int v = r() & 31; s += ALPH[v]; c = (c * 5 + v + i) & 31; } return s + ALPH[c]; }

#ifdef NF_EOS
#include <eos_sdk.h>
#include <eos_connect.h>
#include <eos_lobby.h>
#include <eos_logging.h>
#include <eos_p2p.h>
#include <keys.h>

namespace {
using namespace eos;
constexpr double LIMIT = 25; constexpr size_t MAXPEERS = 32; // Verbindungen, die das SDK zulaesst
EOS_HPlatform plat; EOS_HConnect con; EOS_HLobby lob; EOS_HP2P p2p; EOS_ProductUserId me; EOS_NotificationId nReq = 0;
std::vector<EOS_ProductUserId> peers; std::string id_, lobby_; State st = Off; bool hosting = false, login = false, fresh = false, broken = false; int owner = -1, tries = 0, pending = 0; double now_ = 0, since = 0, closeAt = 0, retry = 0;
uintptr_t gen = 1; // Antworten auf alte Anfragen erkennen
void say(const std::string& s) { if (eos::log) eos::log(("Epic: " + s).c_str()); }
EOS_P2P_SocketId sock() { EOS_P2P_SocketId s{EOS_P2P_SOCKETID_API_LATEST, "nachtflut"}; return s; }
void fail(const char* what, EOS_EResult r) { say(std::string("FEHLER ") + what + ": " + EOS_EResult_ToString(r)); if (st == Busy) st = Failed; }
int index(EOS_ProductUserId u) { for (size_t i = 0; i < peers.size(); i++) if (peers[i] == u) return (int)i; if (peers.size() >= MAXPEERS) return -1; peers.push_back(u); return int(peers.size()) - 1; }
void destroy(const char* id) { EOS_Lobby_DestroyLobbyOptions o{EOS_LOBBY_DESTROYLOBBY_API_LATEST, me, id}; pending++; EOS_Lobby_DestroyLobby(lob, &o, nullptr, [](const EOS_Lobby_DestroyLobbyCallbackInfo* i) { if (EOS_EResult_IsOperationComplete(i->ResultCode)) pending--; }); }
void open() { // Treffpunkt anlegen: der Name der Lobby ist der Code
    std::string name = "nachtflut-" + id_; EOS_Lobby_CreateLobbyOptions o{}; o.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST; o.LocalUserId = me; o.MaxLobbyMembers = 4; o.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED; o.BucketId = "nachtflut"; o.bDisableHostMigration = EOS_TRUE; o.LobbyId = name.c_str();
    pending++; EOS_Lobby_CreateLobby(lob, &o, (void*)gen, [](const EOS_Lobby_CreateLobbyCallbackInfo* i) {
        if (!EOS_EResult_IsOperationComplete(i->ResultCode)) return; pending--; bool ok = i->ResultCode == EOS_EResult::EOS_Success; if ((uintptr_t)i->ClientData != gen) { if (ok) destroy(i->LobbyId); return; }
        if (ok) { lobby_ = i->LobbyId; st = Ready; say("Treffpunkt offen"); } else if (i->ResultCode == EOS_EResult::EOS_Lobby_LobbyAlreadyExists && tries++ < 3) { id_ = newId(); open(); } else if (st == Ready) { say(std::string("Treffpunkt nicht erneuert: ") + EOS_EResult_ToString(i->ResultCode)); retry = now_ + 20; } else fail("Treffpunkt", i->ResultCode); });
}
void find() {
    EOS_Lobby_CreateLobbySearchOptions c{EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST, 1}; EOS_HLobbySearch s = nullptr; auto r = EOS_Lobby_CreateLobbySearch(lob, &c, &s); if (r != EOS_EResult::EOS_Success) { fail("Suche", r); return; }
    std::string name = "nachtflut-" + id_; EOS_LobbySearch_SetLobbyIdOptions q{EOS_LOBBYSEARCH_SETLOBBYID_API_LATEST, name.c_str()}; EOS_LobbySearch_SetLobbyId(s, &q);
    struct Job { EOS_HLobbySearch s; uintptr_t g; }; EOS_LobbySearch_FindOptions f{EOS_LOBBYSEARCH_FIND_API_LATEST, me}; pending++;
    EOS_LobbySearch_Find(s, &f, new Job{s, gen}, [](const EOS_LobbySearch_FindCallbackInfo* i) {
        if (!EOS_EResult_IsOperationComplete(i->ResultCode)) return; pending--; Job* j = (Job*)i->ClientData; if (j->g == gen) {
            EOS_LobbySearch_GetSearchResultCountOptions n{EOS_LOBBYSEARCH_GETSEARCHRESULTCOUNT_API_LATEST}; EOS_HLobbyDetails d = nullptr; EOS_LobbySearch_CopySearchResultByIndexOptions x{EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST, 0};
            if (i->ResultCode == EOS_EResult::EOS_NotFound || (i->ResultCode == EOS_EResult::EOS_Success && !EOS_LobbySearch_GetSearchResultCount(j->s, &n))) { st = NotFound; say("kein Spiel unter diesem Code"); }
            else if (i->ResultCode != EOS_EResult::EOS_Success) fail("Suche", i->ResultCode);
            else if (EOS_LobbySearch_CopySearchResultByIndex(j->s, &x, &d) == EOS_EResult::EOS_Success) { EOS_LobbyDetails_GetLobbyOwnerOptions w{EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST}; EOS_ProductUserId u = EOS_LobbyDetails_GetLobbyOwner(d, &w); if (u && u != me) { owner = index(u); st = Ready; say("Gastgeber gefunden"); } else { st = NotFound; say("Gastgeber ungueltig"); } EOS_LobbyDetails_Release(d); }
            else st = NotFound;
        } EOS_LobbySearch_Release(j->s); delete j; });
}
void go() { if (st != Busy) return; if (hosting) open(); else find(); }
void signedIn(EOS_ProductUserId u) {
    bool first = me != u; me = u; login = false; if (!first) return; say("angemeldet"); auto s = sock();
    if (nReq) EOS_P2P_RemoveNotifyPeerConnectionRequest(p2p, nReq); EOS_P2P_AddNotifyPeerConnectionRequestOptions a{EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST, me, &s};
    nReq = EOS_P2P_AddNotifyPeerConnectionRequest(p2p, &a, nullptr, [](const EOS_P2P_OnIncomingConnectionRequestInfo* i) { if (!hosting || st != Ready || index(i->RemoteUserId) < 0) return; auto s = sock(); EOS_P2P_AcceptConnectionOptions o{EOS_P2P_ACCEPTCONNECTION_API_LATEST, me, i->RemoteUserId, &s}; EOS_P2P_AcceptConnection(p2p, &o); });
    EOS_P2P_AddNotifyPeerConnectionEstablishedOptions e{EOS_P2P_ADDNOTIFYPEERCONNECTIONESTABLISHED_API_LATEST, me, &s}; static EOS_NotificationId nEst = 0; if (nEst) EOS_P2P_RemoveNotifyPeerConnectionEstablished(p2p, nEst);
    nEst = EOS_P2P_AddNotifyPeerConnectionEstablished(p2p, &e, nullptr, [](const EOS_P2P_OnPeerConnectionEstablishedInfo* i) { say(i->NetworkType == EOS_ENetworkConnectionType::EOS_NCT_RelayedConnection ? "verbunden ueber Epics Server" : "verbunden, direkt"); });
    go();
}
void doLogin() {
    EOS_Connect_Credentials c{EOS_CONNECT_CREDENTIALS_API_LATEST, nullptr, EOS_EExternalCredentialType::EOS_ECT_DEVICEID_ACCESS_TOKEN}; EOS_Connect_UserLoginInfo u{}; u.ApiVersion = EOS_CONNECT_USERLOGININFO_API_LATEST; u.DisplayName = "Spieler"; // den Spielernamen bekommt Epic nicht
    EOS_Connect_LoginOptions o{EOS_CONNECT_LOGIN_API_LATEST, &c, &u}; pending++;
    EOS_Connect_Login(con, &o, nullptr, [](const EOS_Connect_LoginCallbackInfo* i) {
        if (!EOS_EResult_IsOperationComplete(i->ResultCode)) return; pending--; if (i->ResultCode == EOS_EResult::EOS_Success) { signedIn(i->LocalUserId); return; } if (i->ResultCode != EOS_EResult::EOS_InvalidUser) { login = false; fail("Anmeldung", i->ResultCode); return; }
        EOS_Connect_CreateUserOptions n{EOS_CONNECT_CREATEUSER_API_LATEST, i->ContinuanceToken}; pending++; EOS_Connect_CreateUser(con, &n, nullptr, [](const EOS_Connect_CreateUserCallbackInfo* k) { if (!EOS_EResult_IsOperationComplete(k->ResultCode)) return; pending--; if (k->ResultCode == EOS_EResult::EOS_Success) signedIn(k->LocalUserId); else { login = false; fail("neue Kennung", k->ResultCode); } }); });
}
void device() { EOS_Connect_CreateDeviceIdOptions o{EOS_CONNECT_CREATEDEVICEID_API_LATEST, "Windows-PC"}; pending++; EOS_Connect_CreateDeviceId(con, &o, nullptr, [](const EOS_Connect_CreateDeviceIdCallbackInfo* i) { if (!EOS_EResult_IsOperationComplete(i->ResultCode)) return; pending--; if (i->ResultCode == EOS_EResult::EOS_Success || i->ResultCode == EOS_EResult::EOS_DuplicateNotAllowed) doLogin(); else { login = false; fail("Geraetekennung", i->ResultCode); } }); }
void signIn() {
    if (login) return; login = true; if (testFresh && !fresh) { fresh = true; EOS_Connect_DeleteDeviceIdOptions o{EOS_CONNECT_DELETEDEVICEID_API_LATEST}; pending++; EOS_Connect_DeleteDeviceId(con, &o, nullptr, [](const EOS_Connect_DeleteDeviceIdCallbackInfo* i) { if (!EOS_EResult_IsOperationComplete(i->ResultCode)) return; pending--; device(); }); } else device();
}
bool boot() {
    if (testFail) return false; if (plat) return true; if (broken || !available()) return false; broken = true; EOS_InitializeOptions o{}; o.ApiVersion = EOS_INITIALIZE_API_LATEST; o.ProductName = "Nachtflut"; o.ProductVersion = "2"; auto r = EOS_Initialize(&o); if (r != EOS_EResult::EOS_Success && r != EOS_EResult::EOS_AlreadyConfigured) { say(std::string("FEHLER Start: ") + EOS_EResult_ToString(r)); return false; }
    EOS_Logging_SetCallback([](const EOS_LogMessage* m) { if (m->Level <= EOS_ELogLevel::EOS_LOG_Warning) say(std::string("[") + m->Category + "] " + m->Message); }); EOS_Logging_SetLogLevel(EOS_ELogCategory::EOS_LC_ALL_CATEGORIES, EOS_ELogLevel::EOS_LOG_Warning);
    EOS_Platform_Options p{}; p.ApiVersion = EOS_PLATFORM_OPTIONS_API_LATEST; p.ProductId = EOS_PRODUCT; p.SandboxId = EOS_SANDBOX; p.DeploymentId = EOS_DEPLOY; p.ClientCredentials = {EOS_CLIENT, EOS_SECRET}; p.Flags = EOS_PF_DISABLE_OVERLAY | EOS_PF_DISABLE_SOCIAL_OVERLAY; p.TickBudgetInMilliseconds = 2;
    plat = EOS_Platform_Create(&p); if (!plat) { say("FEHLER Plattform"); return false; } con = EOS_Platform_GetConnectInterface(plat); lob = EOS_Platform_GetLobbyInterface(plat); p2p = EOS_Platform_GetP2PInterface(plat);
    EOS_P2P_SetRelayControlOptions rc{EOS_P2P_SETRELAYCONTROL_API_LATEST, EOS_ERelayControl::EOS_RC_ForceRelays}; EOS_P2P_SetRelayControl(p2p, &rc); // Mitspieler sehen keine Internetadresse
    EOS_Connect_AddNotifyAuthExpirationOptions ax{EOS_CONNECT_ADDNOTIFYAUTHEXPIRATION_API_LATEST}; EOS_Connect_AddNotifyAuthExpiration(con, &ax, nullptr, [](const EOS_Connect_AuthExpirationCallbackInfo*) { say("Anmeldung wird erneuert"); if (!login) { login = true; doLogin(); } });
    EOS_Lobby_AddNotifyLobbyMemberStatusReceivedOptions ls{EOS_LOBBY_ADDNOTIFYLOBBYMEMBERSTATUSRECEIVED_API_LATEST}; EOS_Lobby_AddNotifyLobbyMemberStatusReceived(lob, &ls, nullptr, [](const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo* i) { // Treffpunkt nach einem Aussetzer erneuern, laufende Verbindungen bleiben
        if (hosting && st == Ready && lobby_ == i->LobbyId && (i->CurrentStatus == EOS_ELobbyMemberStatus::EOS_LMS_CLOSED || (i->TargetUserId == me && i->CurrentStatus != EOS_ELobbyMemberStatus::EOS_LMS_JOINED && i->CurrentStatus != EOS_ELobbyMemberStatus::EOS_LMS_PROMOTED))) { lobby_.clear(); retry = now_ + 3; } });
    broken = false; return true;
}
void closeAll() { closeAt = 0; peers.clear(); if (!me) return; auto s = sock(); EOS_P2P_CloseConnectionsOptions o{EOS_P2P_CLOSECONNECTIONS_API_LATEST, me, &s}; EOS_P2P_CloseConnections(p2p, &o); }
void begin(const std::string& id, bool h) { eos::stop(); if (plat && closeAt) closeAll(); id_ = id; hosting = h; owner = -1; tries = 0; since = -1; st = Busy; if (!boot()) { st = Failed; return; } if (me) go(); else signIn(); }
}
bool eos::available() {
    static int ok = -1; if (ok < 0) { wchar_t p[MAX_PATH]{}; DWORD n = GetModuleFileNameW(nullptr, p, MAX_PATH); std::wstring f(p, n); f = f.substr(0, f.find_last_of(L'\\') + 1) + L"EOSSDK-Win64-Shipping.dll"; ok = LoadLibraryExW(f.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH) != nullptr; } return ok == 1; // fester Pfad, dann findet auch das verzoegerte Laden diese Datei
}
void eos::host(const std::string& id) { begin(id, true); }
void eos::join(const std::string& id) { begin(id, false); }
void eos::stop() { if (st == Off) return; st = Off; gen++; hosting = false; retry = 0; if (!lobby_.empty()) { destroy(lobby_.c_str()); lobby_.clear(); } closeAt = now_ + .7; }
void eos::tick(double now) {
    now_ = now; if (!plat) return; EOS_Platform_Tick(plat); if (st == Busy) { if (since < 0) since = now; else if (now - since > LIMIT) { say("FEHLER Zeit abgelaufen"); gen++; st = Failed; } } if (closeAt && now > closeAt) closeAll(); if (retry && now > retry && hosting && st == Ready) { retry = 0; open(); }
}
void eos::quit(bool force) { if (!plat) return; stop(); for (int i = 0; i < 60 && !force && (pending > 0 || i < 5); i++) { EOS_Platform_Tick(plat); Sleep(15); } EOS_Platform_Release(plat); plat = nullptr; me = nullptr; EOS_Shutdown(); }
eos::State eos::state() { return st; } int eos::peer() { return owner; } const std::string& eos::id() { return id_; }
bool eos::send(int i, const void* d, size_t n, bool queue) { if (!plat || !me || i < 0 || i >= (int)peers.size() || n > EOS_P2P_MAX_PACKET_SIZE) return false; auto s = sock(); EOS_P2P_SendPacketOptions o{}; o.ApiVersion = EOS_P2P_SENDPACKET_API_LATEST; o.LocalUserId = me; o.RemoteUserId = peers[i]; o.SocketId = &s; o.DataLengthBytes = (uint32_t)n; o.Data = d; o.bAllowDelayedDelivery = queue; o.Reliability = EOS_EPacketReliability::EOS_PR_UnreliableUnordered; return EOS_P2P_SendPacket(p2p, &o) == EOS_EResult::EOS_Success; }
int eos::receive(void* d, size_t cap, int& peer) { if (!plat || !me || st != Ready) return -1; EOS_P2P_ReceivePacketOptions o{EOS_P2P_RECEIVEPACKET_API_LATEST, me, (uint32_t)cap, nullptr}; EOS_ProductUserId u = nullptr; EOS_P2P_SocketId s = sock(); uint8_t ch; uint32_t n = 0; if (EOS_P2P_ReceivePacket(p2p, &o, &u, &s, &ch, d, &n) != EOS_EResult::EOS_Success) return -1; peer = index(u); return (int)n; }
#else
bool eos::available() { return false; } void eos::host(const std::string&) {} void eos::join(const std::string&) {} void eos::stop() {} void eos::tick(double) {} void eos::quit(bool) {} eos::State eos::state() { return Failed; } int eos::peer() { return -1; } const std::string& eos::id() { static std::string s; return s; } bool eos::send(int, const void*, size_t, bool) { return false; } int eos::receive(void*, size_t, int&) { return -1; }
#endif
