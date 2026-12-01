////////////////////////////////////////////
///                                      ///
///         LEGIONCORE REFORGED          ///
///    Copyright 2026 Titans-Project     ///
///         All Rights Reserved.         ///
///                                      ///
///      Based on TrinityCore code       ///
///   Copyright 2008-2012 TrinityCore    ///
///   <http://www.trinitycore.org/>      ///
///                                      ///
////////////////////////////////////////////

/** \file
    \ingroup u2w
*/

#include <zlib.h>
#include <utility>

#include "AccountMgr.h"
#include "Anticheat.h"
#include "AuthenticationPackets.h"
#include "BattlefieldMgr.h"
#include "BattlegroundMgr.h"
#include "BattlenetPackets.h"
#include "BattlenetRpcErrorCodes.h"
#include "BattlePayMgr.h"
#include "CharacterData.h"
#include "CharacterPackets.h"
#include "ChatPackets.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "Chat.h"
#include "Group.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "LFGListMgr.h"
#include "Log.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "OutdoorPvPMgr.h"
#include "PacketUtilities.h"
#include "PetBattleSystem.h"
#include "Player.h"
#include "QueryHolder.h"
#include "RealmList.h"
#include "ScriptMgr.h"
#include "SocialMgr.h"
#include "SystemPackets.h"
#include "WardenMac.h"
#include "WardenWin.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSocket.h"

#define MAX_PROCESSED_PACKETS_IN_SAME_WORLDSESSION_UPDATE 100

WorldPackets::Null::Null(WorldPacket&& packet): ClientPacket(std::move(packet))
{
}

void WorldPackets::Null::Read()
{
    _worldPacket.rfinish();
}

WorldSession::WorldSession(uint32 id, std::string&& name, const std::shared_ptr<WorldSocket>& sock, AccountTypes sec, uint8 expansion, time_t mute_time, std::string os, LocaleConstant locale, uint32 recruiter, bool isARecruiter, AuthFlags flag, std::unordered_map<uint8, int64>&& accountTokenMap):
m_muteTime(mute_time), m_timeOutTime(0), _countPenaltiesHwid(0), _player(nullptr), m_map(nullptr), _security(sec), _accountId(id), m_expansion(expansion), m_accountExpansion(expansion), _logoutTime(0), m_inQueue(false), m_playerLogout(false), m_playerRecentlyLogout(false),
m_playerSave(false), m_sessionDbLocaleIndex(locale), m_latency(0), _tutorialsChanged(TUTORIALS_FLAG_NONE), recruiterId(recruiter), isRecruiter(isARecruiter), playerLoginCounter(0), forceExit(false), m_sUpdate(false), wardenModuleFailed(false), atAuthFlag(flag), canLogout(false),
tokens(accountTokenMap)
{
    _os = std::move(os);
    _accountName = std::move(name);

    memset(_tutorials, 0, sizeof(_tutorials));
    _battlenetRequestToken = 0;

    m_clientTimeDelay = 0;

    _warden = nullptr;

    _battlePayMgr = std::make_shared<BattlepayManager>(this);

    _filterAddonMessages = false;

    if (sock)
    {
        m_Address = sock->GetRemoteIpAddress().to_string();
        ResetTimeOutTime();
        LoginDatabase.PExecute("UPDATE account SET online = 1 WHERE id = %u;", GetAccountId());     // One-time query
    }

    m_Socket[CONNECTION_TYPE_REALM] = sock;
    _instanceConnectKey.Raw = UI64LIT(0);

    expireTime = sWorld->getIntConfig(CONFIG_WORLD_SESSION_EXPIRE_TIME);

    sWorld->IncreaseSessionCount();
    m_IsPetBattleJournalLocked = false;
    
    // Personal Rate
    QueryResult result = LoginDatabase.PQuery("SELECT rate from `account_rates` where realm = %u and account = %u", sWorld->GetRealmId(), GetAccountId());
    
    if (result)
    {
        Field* fields = result->Fetch();
        SetPersonalXPRate(fields[0].GetFloat());
    }

    m_achievement.assign(MAX_ACHIEVEMENT, false);
}

/// WorldSession destructor
WorldSession::~WorldSession()
{
    ///- unload player if not unloaded
    if (_player)
        LogoutPlayer(true);

    /// - If have unclosed socket, close it
    for (auto & i : m_Socket)
    {
        if (i)
        {
            i->CloseSocket();
            i.reset();
        }
    }

    delete _warden;

    ///- empty incoming packet queue
    WorldPacket* packet = nullptr;
    while (_recvQueue.next(packet))
        delete packet;

    LoginDatabase.PExecute("UPDATE account SET online = 0 WHERE id = %u;", GetAccountId());     // One-time query
    sWorld->DecreaseSessionCount();
}

/// Get the player name
std::string WorldSession::GetPlayerName(bool simple /* = true */) const
 {
    std::string name = "[Player: ";
    uint32 guidLow = 0;

    if (Player* player = GetPlayer())
    {
        name.append(player->GetName());
        guidLow = player->GetGUIDLow();
    }
    else
        name.append("<none>");

    if (!simple)
    {
        std::ostringstream ss;
        ss << " (Guid: " << guidLow << ", Account: " << GetAccountId() << ")";
        name.append(ss.str());
    }

    name.append("]");
    return name;
}

std::string WorldSession::GetPlayerInfo() const
{
    std::ostringstream ss;

    ss << "[Player: ";
    if (!m_playerLoading.IsEmpty())
        ss << "Logging in: " << m_playerLoading.ToString() << ", ";
    else if (_player)
        ss << _player->GetName() << ' ' << _player->GetGUID().ToString() << ", ";

    ss << "Account: " << GetAccountId() << "]";

    return ss.str();
}

/// Get player guid if available. Use for logging purposes only
ObjectGuid::LowType WorldSession::GetGuidLow() const
{
    return GetPlayer() ? GetPlayer()->GetGUIDLow() : 0;
}

std::shared_ptr<WorldSocket> WorldSession::GetSocket(uint32 connection) const
{
    if (connection >= MAX_CONNECTION_TYPES)
        return nullptr;

    std::lock_guard<std::mutex> lock(m_socketLock);
    return m_Socket[connection];
}

void WorldSession::ResetSocket(uint32 connection)
{
    if (connection >= MAX_CONNECTION_TYPES)
        return;

    std::lock_guard<std::mutex> lock(m_socketLock);
    m_Socket[connection].reset();
}

/// Send a packet to the client
void WorldSession::SendPacket(WorldPacket const* packet, bool forced /*= false*/)
{
    uint32 opcode = packet->GetOpcode();
    if (opcode == NULL_OPCODE)
    {
        TC_LOG_ERROR("misc", "Prevented sending of NULL_OPCODE to %s", GetPlayerName(false).c_str());
        return;
    }
    if (opcode == MAX_OPCODE)
    {
        TC_LOG_ERROR("misc", "Prevented sending of wrong opcode to %s", GetPlayerName(false).c_str());
        return;
    }

    ServerOpcodeHandler const* handler = opcodeTable[static_cast<OpcodeServer>(opcode)];
    if (!handler)
    {
        TC_LOG_ERROR("misc", "Prevented sending of opcode %u with non existing handler to %s", opcode, GetPlayerName().c_str());
        return;
    }

    ConnectionType conIdx = handler->ConnectionIndex;
    if (packet->GetConnection() != CONNECTION_TYPE_DEFAULT)
    {
        if (packet->GetConnection() != CONNECTION_TYPE_INSTANCE && IsInstanceOnlyOpcode(opcode))
        {
            TC_LOG_ERROR("misc", "Prevented sending of instance only opcode %u with connection type %u to %s", opcode, packet->GetConnection(), GetPlayerName().c_str());
            return;
        }

        conIdx = packet->GetConnection();
    }

    std::shared_ptr<WorldSocket> socket = GetSocket(conIdx);
    if (!socket)
    {
        TC_LOG_DEBUG("misc", "Prevented sending of %s to non existent socket %u to %s", GetOpcodeNameForLogging(static_cast<OpcodeServer>(opcode)).c_str(), conIdx, GetPlayerName().c_str());
        return;
    }

    if (!forced && handler->Status == STATUS_UNHANDLED)
    {
        TC_LOG_ERROR("misc", "Prevented sending disabled opcode %s to %s", GetOpcodeNameForLogging(static_cast<OpcodeServer>(opcode)).c_str(), GetPlayerName().c_str());
        return;
    }

    uint32 packetSize = packet->size();
    uint32 start_time = getMSTime();
    const_cast<WorldPacket*>(packet)->FlushBits();

    socket->SendPacket(*packet);

    if ((getMSTime() - start_time) > 50)
        sLog->outDiff(" >> SendPacket DIFF %u player_guid %u _mapID_ %i AccountId %u opcode %u packetSize %u", getMSTime() - start_time, (_player && !_player->IsDelete()) ? _player->GetGUIDLow() : 0, (_player && !_player->IsDelete()) ? _player->GetMapId() : -1, GetAccountId(), opcode, packetSize);
}

/// Add an incoming packet to the queue
void WorldSession::QueuePacket(WorldPacket* new_packet)
{
    _recvQueue.add(new_packet);
}

/// Logging helper for unexpected opcodes
void WorldSession::LogUnexpectedOpcode(WorldPacket* packet, const char* status, const char *reason)
{
    TC_LOG_ERROR("network.opcode", "Received unexpected opcode %s Status: %s Reason: %s from %s",
        GetOpcodeNameForLogging(static_cast<OpcodeClient>(packet->GetOpcode())).c_str(), status, reason, GetPlayerName(false).c_str());
}

/// Logging helper for unexpected opcodes
void WorldSession::LogUnprocessedTail(WorldPacket const* packet)
{
    if (!sLog->ShouldLog("network", LOG_LEVEL_TRACE) || packet->rpos() >= packet->wpos())
        return;

    TC_LOG_ERROR("network.opcode", "Unprocessed tail data (read stop at %u from %u) Opcode %s from %s",
        uint32(packet->rpos()), uint32(packet->wpos()), GetOpcodeNameForLogging(static_cast<OpcodeClient>(packet->GetOpcode())).c_str(), GetPlayerName(false).c_str());
    packet->print_storage();
}

/// Update the WorldSession (triggered by World update)
namespace
{
    // an exception leaving Update must not leave the flag set: the session would never be updated again
    struct SessionUpdateGuard
    {
        explicit SessionUpdateGuard(std::atomic<bool>& flag) : _flag(flag) { }
        ~SessionUpdateGuard() { _flag = false; }

        std::atomic<bool>& _flag;
    };
}

bool WorldSession::Update(uint32 diff, Map* map)
{
    // the world thread and the map thread can both reach a session while it changes map
    if (m_sUpdate.exchange(true))
        return true;

    SessionUpdateGuard updateGuard(m_sUpdate);

    uint32 _s = getMSTime();
    /// Update Timeout timer.
    UpdateTimeOutTime(diff);
    m_Functions.Update(diff);

    ///- Before we process anything:
    /// If necessary, kick the player from the character select screen
    if (IsConnectionIdle())
        if (std::shared_ptr<WorldSocket> realmSocket = GetSocket(CONNECTION_TYPE_REALM))
            realmSocket->CloseSocket();

    if (_warden)
        _warden->Update();

    ///- Retrieve packets from the receive queue and call the appropriate handlers
    /// not process packets if socket already closed
    WorldPacket* packet = nullptr;
    //! Delete packet after processing by default
    bool deletePacket = true;
    std::vector<WorldPacket*> requeuePackets;
    uint32 processedPackets = 0;

    // don`t delete this, need for debug info in crashlog
    volatile uint32 _player_guid_ = (_player && !_player->IsDelete()) ? _player->GetGUIDLow() : 0;
    volatile int32 _mapID_ = (_player && !_player->IsDelete()) ? _player->GetMapId() : -1;
    // volatile Position* _pos_ = new Position(*_player);

    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("WorldSession::Update 0 _mapID_ %i Update time - %ums diff %u _player_guid_ %u _recvQueue %u", _mapID_, _ms, diff, _player_guid_, _recvQueue.size());

    if (_recvQueue.size() > 20000) // Prevent ddos
    {
        sLog->outSpamm("WorldSession::Update ddos KickPlayer _mapID_ %i Update time - %ums diff %u _player_guid_ %u _recvQueue %u", _mapID_, _ms, diff, _player_guid_, _recvQueue.size());
        while (_recvQueue.next(packet))
            delete packet;
        KickPlayer();
    }

    while (GetSocket(CONNECTION_TYPE_REALM) && map == m_map && _recvQueue.next(packet))
    {
        OpcodeClient opcode = static_cast<OpcodeClient>(packet->GetOpcode());
        uint32 packetSize = packet->size();
        ClientOpcodeHandler const* opHandle = opcodeTable[opcode];
        if (!opHandle)
        {
            delete packet;
            continue;
        }

        try
        {
            switch (opHandle->Status)
            {
                case STATUS_LOGGEDIN:
                    if (!_player)
                    {
                        // skip STATUS_LOGGEDIN opcode unexpected errors if player logout sometime ago - this can be network lag delayed packets
                        //! If player didn't log out a while ago, it means packets are being sent while the server does not recognize
                        //! the client to be in world yet. We will re-add the packets to the bottom of the queue and process them later.
                        if (!m_playerRecentlyLogout)
                        {
                            // a client without a player can queue any number of these: keep a few, drop the rest
                            if (requeuePackets.size() < 64)
                            {
                                requeuePackets.push_back(packet);
                                deletePacket = false;
                            }
                            TC_LOG_DEBUG("network", "Re-enqueueing packet with opcode %s with with status STATUS_LOGGEDIN. Player is currently not in world yet.", GetOpcodeNameForLogging(opcode).c_str());
                        }
                    }
                    else if (_player->IsInWorld())
                        opHandle->Call(this, *packet);
                    // lag can cause STATUS_LOGGEDIN opcodes to arrive after the player started a transfer
                    break;
                case STATUS_LOGGEDIN_OR_RECENTLY_LOGGOUT:
                    if (!_player && !m_playerRecentlyLogout && !m_playerLogout) // There's a short delay between _player = null and m_playerRecentlyLogout = true during logout
                        LogUnexpectedOpcode(packet, "STATUS_LOGGEDIN_OR_RECENTLY_LOGGOUT", "the player has not logged in yet and not recently logout");
                    else
                        opHandle->Call(this, *packet); // not expected _player or must checked in packet hanlder
                    break;
                case STATUS_TRANSFER:
                    if (!_player)
                        LogUnexpectedOpcode(packet, "STATUS_TRANSFER", "the player has not logged in yet");
                    else if (_player->IsInWorld())
                        LogUnexpectedOpcode(packet, "STATUS_TRANSFER", "the player is still in world");
                    else
                        opHandle->Call(this, *packet);
                    break;
                case STATUS_AUTHED:
                    // prevent cheating with skip queue wait
                    if (m_inQueue)
                    {
                        LogUnexpectedOpcode(packet, "STATUS_AUTHED", "the player not pass queue yet");
                        break;
                    }

                    // some auth opcodes can be recieved before STATUS_LOGGEDIN_OR_RECENTLY_LOGGOUT opcodes
                    // however when we recieve CMSG_ENUM_CHARACTERS we are surely no longer during the logout process.
                    if (packet->GetOpcode() == CMSG_ENUM_CHARACTERS)
                        m_playerRecentlyLogout = false;

                    opHandle->Call(this, *packet);
                    break;
                // a client chooses these at will: not an error line per packet
                case STATUS_NEVER:
                    TC_LOG_DEBUG("network.opcode", "Received not allowed opcode %s from %s", GetOpcodeNameForLogging(opcode).c_str(), GetPlayerName(false).c_str());
                    break;
                case STATUS_UNHANDLED:
                    TC_LOG_DEBUG("network.opcode", "Received not handled opcode %s from %s", GetOpcodeNameForLogging(opcode).c_str(), GetPlayerName(false).c_str());
                    break;
            }
        }
        catch (WorldPackets::PacketArrayMaxCapacityException const& pamce)
        {
            TC_LOG_ERROR("network", "PacketArrayMaxCapacityException: %s while parsing %s from %s.",
                pamce.what(), GetOpcodeNameForLogging(opcode).c_str(), GetPlayerName(false).c_str());
        }
        catch (ByteBufferException const&)
        {
            TC_LOG_ERROR("network", "WorldSession::Update ByteBufferException occured while parsing a packet (opcode: %u) from client %s, accountid=%i. Skipped packet.",
                packet->GetOpcode(), GetRemoteAddress().c_str(), GetAccountId());
            packet->hexlike();
        }
        catch (std::bad_alloc const&)
        {
            // a forged count asking for a huge container must cost the packet, not the server
            TC_LOG_ERROR("network", "WorldSession::Update bad_alloc while parsing a packet (opcode: %u) from client %s, accountid=%i. Skipped packet.",
                packet->GetOpcode(), GetRemoteAddress().c_str(), GetAccountId());
        }
        catch (std::exception const& ex)
        {
            // length_error, out_of_range... from a read or a handler: the packet is lost, the session goes on
            TC_LOG_ERROR("network", "WorldSession::Update exception '%s' while handling a packet (opcode: %u) from client %s, accountid=%i. Skipped packet.",
                ex.what(), packet->GetOpcode(), GetRemoteAddress().c_str(), GetAccountId());
        }

        if (deletePacket)
            delete packet;

        deletePacket = true;
        processedPackets++;

        //process only a max amout of packets in 1 Update() call.
        //Any leftover will be processed in next update
        if (processedPackets > MAX_PROCESSED_PACKETS_IN_SAME_WORLDSESSION_UPDATE)
            break;

        _ms = GetMSTimeDiffToNow(_s);
        if (_ms > 500) // If many time wait break
        {
            sLog->outDiff("WorldSession::Update 1 _mapID_ %i Update time - %ums diff %u _player_guid_ %u opcode %s packetSize %u", _mapID_, _ms, diff, _player_guid_, GetOpcodeNameForLogging(opcode).c_str(), packetSize);
            break;
        }
    }

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("WorldSession::Update 1 _mapID_ %i Update time - %ums diff %u _player_guid_ %u _recvQueue %u", _mapID_, _ms, diff, _player_guid_, _recvQueue.size());

    _recvQueue.readd(requeuePackets.begin(), requeuePackets.end());

    if (map != m_map)
        return true;

    ProcessQueryCallbacks();

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("WorldSession::Update 2 _mapID_ %i Update time - %ums diff %u _player_guid_ %u _recvQueue %u", _mapID_, _ms, diff, _player_guid_, _recvQueue.size());

    if (map != m_map)
        return true;

    //check if we are safe to proceed with logout
    //logout procedure should happen only in World::UpdateSessions() method!!!
    // if (updater.ProcessLogout())
    {
        if (canLogout) // Logout only if remove from map
        {
            LogoutPlayer(true);
            canLogout = false;
        }

        time_t currTime = GameTime::GetGameTime();
        ///- If necessary, log the player out
        if (ShouldLogOut(currTime) && m_playerLoading.IsEmpty())
        {
            if (Player* player = GetPlayer())
                player->SetRemoveFromMap(true);
            else
                canLogout = true; // To next tick
        }

        ///- Cleanup socket pointer if need
        std::shared_ptr<WorldSocket> realmSocket = GetSocket(CONNECTION_TYPE_REALM);
        std::shared_ptr<WorldSocket> instanceSocket = GetSocket(CONNECTION_TYPE_INSTANCE);
        if ((realmSocket && !realmSocket->IsOpen()) || (instanceSocket && !instanceSocket->IsOpen()))
        {
            expireTime -= expireTime > diff ? diff : expireTime;
            if (expireTime < diff || forceExit || !GetPlayer())
            {
                if (realmSocket)
                {
                    realmSocket->CloseSocket();
                    ResetSocket(CONNECTION_TYPE_REALM);
                    realmSocket.reset();
                }
                if (instanceSocket)
                {
                    instanceSocket->CloseSocket();
                    ResetSocket(CONNECTION_TYPE_INSTANCE);
                }
            }
        }

        if (!realmSocket)
            return false;                                       //Will remove this session from the world session map
    }

    _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("WorldSession::Update 3 _mapID_ %i Update time - %ums diff %u _player_guid_ %u _recvQueue %u", _mapID_, _ms, diff, _player_guid_, _recvQueue.size());

    return true;
}

uint32 WorldSession::GetCountWardenPacketsInQueue()
{
    //for (auto itr = _recvQueue.)
    return 0;
}

/// %Log the player out
void WorldSession::LogoutPlayer(bool Save)
{
    if (m_playerLogout)
        return;

    uint32 _s = getMSTime();
    m_playerLogout = true;
    if (m_logoutSaveDisabled)
        Save = false;
    m_playerSave = Save;

    if (_player)
    {
        Player* player = _player;
        // _player->GetAchievementMgr().ClearMap();
        sLFGListMgr->RemovePlayerDueToLogout(_player->GetGUIDLow());

        // A battle left running would keep the wild creature locked and the opponent waiting
        sPetBattleSystem->OnPlayerLogout(_player);

        if (_player->GetMap())
        {
            sOutdoorPvPMgr->HandlePlayerLeaveZone(_player->GetGUID(), _player->GetCurrentZoneID());
            sOutdoorPvPMgr->HandlePlayerLeaveArea(_player->GetGUID(), _player->GetCurrentAreaID());
        }

        _player->SetDelete();
        _player->SetChangeMap(false); // If not disable crash on clear evecnt function

        // finish pending transfers before starting the logout
        if (_player->IsBeingTeleportedFar())
        {
            _player->WorldRelocate(_player->m_homebindMapId, _player->m_homebindX, _player->m_homebindY, _player->m_homebindZ, _player->GetOrientation());
            _player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags(AURA_INTERRUPT_FLAG_CHANGE_MAP | AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING));
            _player->RemoveAurasByType(SPELL_AURA_OVERRIDE_SPELLS);
            _player->RemoveAurasByType(SPELL_AURA_MOD_NEXT_SPELL);
            _player->SetSemaphoreTeleportFar(false);
        }

        ObjectGuid lguid = _player->GetLootGUID();
        if (!lguid.IsEmpty())
            DoLootRelease(lguid);

        ///- If the player just died before logging out, make him appear as a ghost
        //FIXME: logout must be delayed in case lost connection with client in time of combat
        if (_player->GetDeathTimer())
        {
            _player->getHostileRefManager().deleteReferences();
            _player->BuildPlayerRepop();
            _player->RepopAtGraveyard();
        }
        else if (!_player->getAttackers()->empty() && _player->isInCombat())
        {
            bool _killer = false;
            // build set of player who attack _player or who have pet attacking of _player
            std::set<Player*> aset;
            for (auto itr : *_player->getAttackers())
            {
                Unit* owner = itr->GetOwner();           // including player controlled case
                if (owner && owner->IsPlayer())
                    aset.insert(owner->ToPlayer());
                else if (itr->IsPlayer())
                    aset.insert(itr->ToPlayer());

                if (!itr->isTrainingDummy())
                    _killer = true;
            }
            // CombatStop() method is removing all attackers from the AttackerSet
            // That is why it must be AFTER building current set of attackers
            _player->CombatStop();
            _player->getHostileRefManager().setOnlineOfflineState(false);

            if (_killer)
            {
                _player->RemoveAllAurasOnDeath();
                _player->SetPvPDeath(!aset.empty());
                _player->KillPlayer();
                _player->BuildPlayerRepop();
                _player->RepopAtGraveyard();
            }

            // give honor to all attackers from set like group case
            for (auto itr = aset.begin(); itr != aset.end(); ++itr)
                (*itr)->RewardHonor(_player, aset.size());

            // give bg rewards and update counters like kill by first from attackers
            // this can't be called for all attackers.
            if (!aset.empty())
                if (Battleground* bg = _player->GetBattleground())
                    bg->HandleKillPlayer(_player, *aset.begin());
        }
        else if (_player->HasAuraType(SPELL_AURA_SPIRIT_OF_REDEMPTION))
        {
            // this will kill character by SPELL_AURA_SPIRIT_OF_REDEMPTION
            _player->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
            _player->KillPlayer();
            _player->BuildPlayerRepop();
            _player->RepopAtGraveyard();
        }
        else if (_player->HasPendingBind())
        {
            _player->RepopAtGraveyard();
            _player->SetPendingBind(0, 0);
        }

        if (Battleground* bg = _player->GetBattleground())
        {
            if (bg->IsArena() && !bg->IsWargame() && (bg->GetStatus() == STATUS_IN_PROGRESS || bg->GetStatus() == STATUS_WAIT_JOIN) && bg->GetJoinType() != MS::Battlegrounds::JoinType::Arena1v1)
                player->SendOperationsAfterDelay(OAD_ARENA_DESERTER);
        }

        sBattlefieldMgr->EventPlayerLoggedOut(_player);

        //drop a flag if player is carrying it
        if (Battleground* bg = _player->GetBattleground())
        {
            if (_player->IsSpectator())
                _player->LeaveBattleground();
            else
            {
                if (_player->HasAura(43680) || _player->HasAura(43681))
                    _player->LeaveBattleground();
                else
                    bg->EventPlayerLoggedOut(_player);
            }
        }

        ///- Teleport to home if the player is in an invalid instance
        if (!_player->m_InstanceValid && !_player->isGameMaster())
        {
            _player->WorldRelocate(_player->m_homebindMapId, _player->m_homebindX, _player->m_homebindY, _player->m_homebindZ, _player->GetOrientation());
            _player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags(AURA_INTERRUPT_FLAG_CHANGE_MAP | AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING));
            _player->RemoveAurasByType(SPELL_AURA_OVERRIDE_SPELLS);
            _player->RemoveAurasByType(SPELL_AURA_MOD_NEXT_SPELL);
            _player->SetSemaphoreTeleportFar(false);
        }

        for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        {
            if (uint8 bgQueueTypeId = _player->GetBattlegroundQueueTypeId(i))
            {
                if (MS::Battlegrounds::CheckIsBattlegroundTypeByBgTypeID(bgQueueTypeId) || MS::Battlegrounds::CheckIsArenaTypeByBgTypeID(bgQueueTypeId))
                    if (_player->IsInvitedForBattlegroundQueueType(bgQueueTypeId))
                        player->SendOperationsAfterDelay(OAD_ARENA_DESERTER);

                _player->RemoveBattlegroundQueueId(bgQueueTypeId);
                sBattlegroundMgr->GetBattlegroundQueue(bgQueueTypeId).RemovePlayer(_player->GetGUID(), true);
            }
        }

        // Repop at GraveYard or other player far teleport will prevent saving player because of not present map
        // Teleport player immediately for correct player save
        if (_player->IsBeingTeleportedFar())
        {
            _player->WorldRelocate(_player->m_homebindMapId, _player->m_homebindX, _player->m_homebindY, _player->m_homebindZ, _player->GetOrientation());
            _player->RemoveAurasWithInterruptFlags(SpellAuraInterruptFlags(AURA_INTERRUPT_FLAG_CHANGE_MAP | AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING));
            _player->RemoveAurasByType(SPELL_AURA_OVERRIDE_SPELLS);
            _player->RemoveAurasByType(SPELL_AURA_MOD_NEXT_SPELL);
            _player->SetSemaphoreTeleportFar(false);
        }

        ///- If the player is in a guild, update the guild roster and broadcast a logout message to other guild members
        if (!_player->HasPlayerExtraFlag(PLAYER_EXTRA_INVISIBLE_STATUS))
            if (Guild* guild = sGuildMgr->GetGuildById(_player->GetGuildId()))
                guild->HandleMemberLogout(this);

        _player->UnlearnSpellsFromOtherClasses();
        _player->UnsummonCurrentBattlePetIfAny(true);

        ///- Remove pet
        _player->RemovePet(nullptr, PET_SAVE_AS_CURRENT, true);

        // Lock class trial characters on logout
        if (_player->HasAtLoginFlag(AT_LOGIN_CLASS_TRIAL))
        {
            _player->SetAtLoginFlag(AT_LOGIN_CLASS_TRIAL_LOCKED);
            auto stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_ADD_AT_LOGIN_FLAG);
            stmt->setUInt16(0, AT_LOGIN_CLASS_TRIAL_LOCKED);
            stmt->setUInt64(1, _player->GetGUID().GetCounter());
            CharacterDatabase.Execute(stmt);
        }

        ///- empty buyback items and save the player in the database
        // some save parts only correctly work in case player present in map/player_lists (pets, etc)
        if (Save)
        {
            for (int j = BUYBACK_SLOT_START; j < BUYBACK_SLOT_END; ++j)
            {
                uint32 eslot = j - BUYBACK_SLOT_START;
                _player->SetGuidValue(PLAYER_FIELD_INV_SLOTS + (j * 4), ObjectGuid::Empty);
                _player->SetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE + eslot, 0);
                _player->SetUInt32Value(PLAYER_FIELD_BUYBACK_TIMESTAMP + eslot, 0);
            }
            _player->UpdatePlayerNameData();
            _player->SaveToDB();
        }

        ///- Leave all channels before player delete...
        _player->CleanupChannels();

        ///- If the player is in a group (or invited), remove him. If the group if then only 1 person, disband the group.
        _player->UninviteFromGroup();

        // remove player from the group if he is:
        // a) in group; b) not in raid group; c) logging out normally (not being kicked or disconnected)
        //if (_player->GetGroup() && !_player->GetGroup()->isRaidGroup() && m_Socket[CONNECTION_TYPE_REALM])
        //    _player->RemoveFromGroup();

        //! Send update to group and reset stored max enchanting level
        if (_player->GetGroup())
        {
            _player->GetGroup()->SendUpdate();
            _player->GetGroup()->ResetMaxEnchantingLevel();
        }

        //! Broadcast a logout message to the player's friends
        if (!_player->HasPlayerExtraFlag(PLAYER_EXTRA_INVISIBLE_STATUS))
            sSocialMgr->SendFriendStatus(_player, FRIEND_OFFLINE, _player->GetGUID(), true);

        sSocialMgr->RemovePlayerSocial(_player->GetGUID());

        //! Call script hook before deletion
        sScriptMgr->OnPlayerLogout(_player);

        //! Remove the player from the world
        // the player may not be in the world when logging out
        // e.g if he got disconnected during a transfer to another map
        // calls to GetMap in this case may cause crashes
        volatile uint32 guidDebug = _player->GetGUIDLow();
        _player->CleanupsBeforeDelete();
        TC_LOG_INFO("entities.player.character", "Account: %d (IP: %s) Logout Character:[%s] (GUID: %u) Level: %d", GetAccountId(), GetRemoteAddress().c_str(), _player->GetName(), _player->GetGUIDLow(), _player->getLevel());

        //! Send the 'logout complete' packet to the client
        //! Client will respond by sending 3x CMSG_CANCEL_TRADE, which we currently dont handle
        //! Send before delete. As need guid.
        if (GetSocket(CONNECTION_TYPE_REALM))
            SendPacket(WorldPackets::Character::LogoutComplete().Write());

        if (Map* _map = _player->FindMap())
            _map->RemovePlayerFromMap(_player, true);
        else
        {
            // between two maps (far teleport): nothing else holds the player, but he is still in the accessor
            sObjectAccessor->RemoveObject(_player);
            _player->SetPreDelete();
            _player->SetDelete();
            delete _player;
        }

        SetPlayer(nullptr); //! Pointer already deleted during RemovePlayerFromMap

        //! Since each account can only have one online character at any given time, ensure all characters for active account are marked as offline
        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_ACCOUNT_ONLINE);
        stmt->setUInt32(0, GetAccountId());
        CharacterDatabase.Execute(stmt);
    }

    if (std::shared_ptr<WorldSocket> instanceSocket = GetSocket(CONNECTION_TYPE_INSTANCE))
    {
        instanceSocket->CloseSocket();
        ResetSocket(CONNECTION_TYPE_INSTANCE);
    }

    m_playerLogout = false;
    m_playerSave = false;
    m_playerRecentlyLogout = true;
    LogoutRequest(0);

    uint32 _ms = GetMSTimeDiffToNow(_s);
    if (_ms > 200)
        sLog->outDiff("WorldSession::LogoutPlayer wait - %ums", _ms);

    // Back on the character screen, the session is the world thread's again: kept on the map it left, it was only updated
    // with that map's thread, once per pass of a busy map (about a second), and each step of a character creation, deletion
    // or login waited for it. Last thing done here, once the logout is over: the world thread may take the session from now
    // on, and WorldSession::Update lets only one thread in at a time. With a player still there the map keeps it
    if (!_player)
        SetMap(nullptr);
}

/// Kick a player out of the World
void WorldSession::KickPlayer()
{
    for (uint32 i = 0; i < MAX_CONNECTION_TYPES; ++i)
    {
        if (std::shared_ptr<WorldSocket> socket = GetSocket(i))
        {
            socket->CloseSocket();
            forceExit = true;
        }
    }
}

void WorldSession::SendNotification(const char *format, ...)
{
    if (format)
    {
        va_list ap;
        char szStr[1024];
        szStr[0] = '\0';
        va_start(ap, format);
        vsnprintf(szStr, 1024, format, ap);
        va_end(ap);

        SendPacket(WorldPackets::Chat::PrintNotification(szStr).Write());
    }
}

void WorldSession::SendNotification(uint32 string_id, ...)
{
    char const* format = GetTrinityString(string_id);
    if (format)
    {
        va_list ap;
        char szStr[1024];
        szStr[0] = '\0';
        va_start(ap, string_id);
        vsnprintf(szStr, 1024, format, ap);
        va_end(ap);

        SendPacket(WorldPackets::Chat::PrintNotification(szStr).Write());
    }
}

const char* WorldSession::GetTrinityString(int32 entry) const
{
    return sObjectMgr->GetTrinityString(entry, GetSessionDbLocaleIndex());
}

void WorldSession::Handle_NULL(WorldPackets::Null& null)
{
    TC_LOG_ERROR("network.opcode", "Received unhandled opcode %s from %s",
        GetOpcodeNameForLogging(null.GetOpcode()).c_str(), GetPlayerName(false).c_str());
}

void WorldSession::Handle_NoOp(WorldPackets::Null& /*null*/)
{
    // Silently consume telemetry/informational packets that require no server response
}

void WorldSession::Handle_EarlyProccess(WorldPacket& recvPacket)
{
    TC_LOG_ERROR("network.opcode", "Received opcode %s that must be processed in WorldSocket::OnRead from %s",
        GetOpcodeNameForLogging(static_cast<OpcodeClient>(recvPacket.GetOpcode())).c_str(), GetPlayerName(false).c_str());
}

void WorldSession::SendConnectToInstance(WorldPackets::Auth::ConnectToSerial serial)
{
    TC_LOG_INFO("network.opcode", "WorldSession::SendConnectToInstance");

    auto instanceAddress = realm.GetAddressForClient(boost::asio::ip::address::from_string(GetRemoteAddress()));

    _instanceConnectKey.Fields.AccountId = GetAccountId();
    _instanceConnectKey.Fields.ConnectionType = CONNECTION_TYPE_INSTANCE;
    _instanceConnectKey.Fields.Key = urand(0, 0x7FFFFFFF);

    WorldPackets::Auth::ConnectTo connectTo;
    connectTo.Key = _instanceConnectKey.Raw;
    connectTo.Serial = serial;
    connectTo.Payload.Port = sWorld->getIntConfig(CONFIG_PORT_INSTANCE);
    if (instanceAddress.is_v4())
    {
        memcpy(connectTo.Payload.Where.data(), instanceAddress.to_v4().to_bytes().data(), 4);
        connectTo.Payload.Type = WorldPackets::Auth::ConnectTo::IPv4;
    }
    else
    {
        memcpy(connectTo.Payload.Where.data(), instanceAddress.to_v6().to_bytes().data(), 16);
        connectTo.Payload.Type = WorldPackets::Auth::ConnectTo::IPv6;
    }
    connectTo.Con = CONNECTION_TYPE_INSTANCE;

    SendPacket(connectTo.Write());
}

void WorldSession::LoadAccountData(PreparedQueryResult const& result, uint32 mask)
{
    for (uint32 i = 0; i < NUM_ACCOUNT_DATA_TYPES; ++i)
        if (mask & (1 << i))
            m_accountData[i] = AccountData();

    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 type = fields[0].GetUInt8();
        if (type >= NUM_ACCOUNT_DATA_TYPES)
        {
            TC_LOG_ERROR("misc", "Table `%s` have invalid account data type (%u), ignore.",
                mask == GLOBAL_CACHE_MASK ? "account_data" : "character_account_data", type);
            continue;
        }

        if ((mask & (1 << type)) == 0)
        {
            TC_LOG_ERROR("misc", "Table `%s` have non appropriate for table  account data type (%u), ignore.",
                mask == GLOBAL_CACHE_MASK ? "account_data" : "character_account_data", type);
            continue;
        }

        m_accountData[type].Time = time_t(fields[1].GetUInt32());
        m_accountData[type].Data = fields[2].GetString();
    }
    while (result->NextRow());
}

void WorldSession::SetAccountData(AccountDataType type, time_t tm /*= time_t(0)*/, std::string const& data /*= ""*/)
{
    if (type >= NUM_ACCOUNT_DATA_TYPES)
        return;

    // an unchanged blob costs no write: the client can resend it as often as it likes
    if (m_accountData[type].Data == data)
    {
        m_accountData[type].Time = tm;
        return;
    }

    if ((1 << type) & GLOBAL_CACHE_MASK)
    {
        auto stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_ACCOUNT_DATA);
        stmt->setUInt32(0, GetAccountId());
        stmt->setUInt8(1, type);
        stmt->setUInt32(2, uint32(tm));
        stmt->setString(3, data);
        CharacterDatabase.Execute(stmt);
    }
    else
    {
        // _player can be NULL and packet received after logout but m_GUID still store correct guid
        if (!m_GUIDLow)
            return;

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_REP_PLAYER_ACCOUNT_DATA);
        stmt->setUInt64(0, m_GUIDLow);
        stmt->setUInt8(1, type);
        stmt->setUInt32(2, uint32(tm));
        stmt->setString(3, data);
        CharacterDatabase.Execute(stmt);
    }

    m_accountData[type].Time = tm;
    m_accountData[type].Data = data;
}

void WorldSession::SendSetTimeZoneInformation()
{
    WorldPackets::System::SetTimeZoneInformation packet;
    packet.ServerTimeTZ = sWorld->m_serverTimeTZ;    //RTL: Europe/Paris
    packet.GameTimeTZ = sWorld->m_gameTimeTZ;      //RTL: Europe/Paris
    SendPacket(packet.Write());
}

void WorldSession::LoadTutorialsData(PreparedQueryResult const& result)
{
    memset(_tutorials, 0, sizeof(uint32) * MAX_ACCOUNT_TUTORIAL_VALUES);

    if (result)
    {
        for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
            _tutorials[i] = (*result)[i].GetUInt32();
        _tutorialsChanged |= TUTORIALS_FLAG_LOADED_FROM_DB;
    }

    _tutorialsChanged &= ~TUTORIALS_FLAG_CHANGED;
}

void WorldSession::LoadCharacterTemplates(PreparedQueryResult const& result)
{
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        uint32 id = fields[0].GetUInt32();
        CharacterTemplateData& templateData = charTemplateData[id];

        templateData.id = id;
        templateData.level = fields[1].GetUInt8();
        templateData.iLevel = fields[2].GetUInt32();
        templateData.money = fields[3].GetUInt32();
        templateData.artifact = fields[4].GetBool();
        templateData.templateId = fields[5].GetUInt32();
        templateData.charTemplate = sCharacterDataStore->GetCharacterTemplate(templateData.templateId);
    }
    while (result->NextRow());
}

void WorldSession::SendTutorialsData()
{
    WorldPackets::Misc::TutorialFlags packet;
    memcpy(packet.TutorialData, _tutorials, sizeof(_tutorials));
    SendPacket(packet.Write());
}

void WorldSession::SaveTutorialsData(CharacterDatabaseTransaction &trans)
{
    if (!(_tutorialsChanged & TUTORIALS_FLAG_CHANGED))
        return;

    bool const hasTutorialsInDB = (_tutorialsChanged & TUTORIALS_FLAG_LOADED_FROM_DB) != 0;
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(hasTutorialsInDB ? CHAR_UPD_TUTORIALS : CHAR_INS_TUTORIALS);
    for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
        stmt->setUInt32(i, _tutorials[i]);
    stmt->setUInt32(MAX_ACCOUNT_TUTORIAL_VALUES, GetAccountId());
    trans->Append(stmt);

    // now has, set flag so next save uses update query
    if (!hasTutorialsInDB)
        _tutorialsChanged |= TUTORIALS_FLAG_LOADED_FROM_DB;

    _tutorialsChanged &= ~TUTORIALS_FLAG_CHANGED;
}

bool WorldSession::IsAddonRegistered(std::string const& prefix)
{
    if (!_player || _player->IsChangeMap())
        return true;

    if (!_filterAddonMessages) // if we have hit the softcap (64) nothing should be filtered
        return true;

    if (_registeredAddonPrefixes.empty())
        return false;

    auto itr = std::find(_registeredAddonPrefixes.begin(), _registeredAddonPrefixes.end(), prefix);
    return itr != _registeredAddonPrefixes.end();
}

void WorldSession::SetPlayer(Player* player)
{
    _player = player;

    // set m_GUID that can be used while player loggined and later until m_playerRecentlyLogout not reset
    if (_player)
        m_GUIDLow = _player->GetGUIDLow();
}

void WorldSession::ProcessQueryCallbacks()
{
    _queryProcessor.ProcessReadyCallbacks();
    _transactionCallbacks.ProcessReadyCallbacks();
    _queryHolderProcessor.ProcessReadyCallbacks();
}

TransactionCallback& WorldSession::AddTransactionCallback(TransactionCallback&& callback)
{
    return _transactionCallbacks.AddCallback(std::move(callback));
}

SQLQueryHolderCallback& WorldSession::AddQueryHolderCallback(SQLQueryHolderCallback&& callback)
{
    return _queryHolderProcessor.AddCallback(std::move(callback));
}

bool WorldSession::InitializeWarden(BigNumber* k, std::string const& os)
{
    if (os == "Win" || os == "Wn64")
        _warden = new WardenWin(this);
    else
        _warden = new WardenMac(this);

    return _warden && _warden->Create(k);
}

void WorldSession::RemoveAuthFlag(AuthFlags f)
{
    atAuthFlag = AuthFlags(atAuthFlag & ~f);
    SaveAuthFlag();
}

void WorldSession::AddAuthFlag(AuthFlags f)
{
    atAuthFlag = AuthFlags(atAuthFlag | f);
    SaveAuthFlag();
}

void WorldSession::SaveAuthFlag()
{
    LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_UPD_AT_AUTH_FLAG);
    stmt->setUInt16(0, atAuthFlag);
    stmt->setUInt32(1, GetAccountId());
    LoginDatabase.Execute(stmt);
}

ObjectGuid WorldSession::GetAccountGUID() const
{
    return ObjectGuid::Create<HighGuid::WowAccount>(GetAccountId());
}

ObjectGuid  WorldSession::GetBattlenetAccountGUID() const
{
    return ObjectGuid::Create<HighGuid::BNetAccount>(GetAccountId());
}

class AccountInfoQueryHolderPerRealm : public CharacterDatabaseQueryHolder
{
public:
    enum
    {
        GLOBAL_ACCOUNT_DATA = 0,
        TUTORIALS,
        ACHIEVEMENTS,

        MAX_QUERIES
    };

    AccountInfoQueryHolderPerRealm()
    {
        SetSize(MAX_QUERIES);
    }

    bool Initialize(uint32 accountId)
    {
        bool ok = true;

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ACCOUNT_DATA);
        stmt->setUInt32(0, accountId);
        ok = SetPreparedQuery(GLOBAL_ACCOUNT_DATA, stmt) && ok;

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_TUTORIALS);
        stmt->setUInt32(0, accountId);
        ok = SetPreparedQuery(TUTORIALS, stmt) && ok;

        stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_ACCOUNT_ACHIEVEMENTS);
        stmt->setUInt32(0, accountId);
        ok = SetPreparedQuery(ACHIEVEMENTS, stmt) && ok;

        return ok;
    }
};

class AccountInfoQueryHolder : public LoginDatabaseQueryHolder
{
public:
    enum
    {
        GLOBAL_REALM_CHARACTER_COUNTS   = 0,
        GLOBAL_REALM_CHARACTER_TEMPLATE = 1,

        MAX_QUERIES
    };

    AccountInfoQueryHolder()
    {
        SetSize(MAX_QUERIES);
    }

    bool Initialize(uint32 accountId, uint32 _realmID)
    {
        bool ok = true;

        LoginDatabasePreparedStatement* stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_BNET_CHARACTER_COUNTS_BY_ACCOUNT_ID);
        stmt->setUInt32(0, accountId);
        ok = SetPreparedQuery(GLOBAL_REALM_CHARACTER_COUNTS, stmt) && ok;

        stmt = LoginDatabase.GetPreparedStatement(LOGIN_SEL_ACCOUNT_CHARACTER_TEMPLATE);
        stmt->setUInt32(0, accountId);
        stmt->setUInt32(1, _realmID);
        ok = SetPreparedQuery(GLOBAL_REALM_CHARACTER_TEMPLATE, stmt) && ok;

        return ok;
    }
};

void WorldSession::InitializeSession()
{
    std::shared_ptr<AccountInfoQueryHolderPerRealm> realmHolder = std::make_shared<AccountInfoQueryHolderPerRealm>();
    if (!realmHolder->Initialize(GetAccountId()))
    {
        SendAuthResponse(ERROR_INTERNAL, false);
        return;
    }

    std::shared_ptr<AccountInfoQueryHolder> holder = std::make_shared<AccountInfoQueryHolder>();
    if (!holder->Initialize(GetAccountId(), _realmID))
    {
        SendAuthResponse(ERROR_INTERNAL, false);
        return;
    }

    struct ForkJoinState
    {
        std::shared_ptr<AccountInfoQueryHolderPerRealm> Character;
        std::shared_ptr<AccountInfoQueryHolder> Login;
    };

    std::shared_ptr<ForkJoinState> state = std::make_shared<ForkJoinState>();

    AddQueryHolderCallback(CharacterDatabase.DelayQueryHolder(realmHolder)).AfterComplete([this, state, realmHolder](SQLQueryHolderBase const& /*result*/)
    {
        state->Character = realmHolder;
        if (state->Login && state->Character)
            InitializeSessionCallback(*state->Login, *state->Character);
    });

    AddQueryHolderCallback(LoginDatabase.DelayQueryHolder(holder)).AfterComplete([this, state, holder](SQLQueryHolderBase const& /*result*/)
    {
        state->Login = holder;
        if (state->Login && state->Character)
            InitializeSessionCallback(*state->Login, *state->Character);
    });
}

void WorldSession::InitializeSessionCallback(LoginDatabaseQueryHolder const& holder, CharacterDatabaseQueryHolder const& realmHolder)
{
    LoadAccountData(realmHolder.GetPreparedResult(AccountInfoQueryHolderPerRealm::GLOBAL_ACCOUNT_DATA), GLOBAL_CACHE_MASK);
    LoadTutorialsData(realmHolder.GetPreparedResult(AccountInfoQueryHolderPerRealm::TUTORIALS));
    LoadCharacterTemplates(holder.GetPreparedResult(AccountInfoQueryHolder::GLOBAL_REALM_CHARACTER_TEMPLATE));
    LoadAchievement(realmHolder.GetPreparedResult(AccountInfoQueryHolderPerRealm::ACHIEVEMENTS));

    if (!m_inQueue)
        SendAuthResponse(ERROR_OK, false);
    else
        SendAuthWaitQue(0);

    SetInQueue(false);
    ResetTimeOutTime();

    SendSetTimeZoneInformation();
    SendFeatureSystemStatusGlueScreen();
    SendClientCacheVersion(sWorld->getIntConfig(CONFIG_CLIENTCACHE_VERSION));
    SendHotfixList(int32(sWorld->getIntConfig(CONFIG_HOTFIX_CACHE_VERSION)));
    SendTutorialsData();
    SendDisplayPromo();

    if (PreparedQueryResult characterCountsResult = holder.GetPreparedResult(AccountInfoQueryHolder::GLOBAL_REALM_CHARACTER_COUNTS))
    {
        do
        {
            Field* fields = characterCountsResult->Fetch();
            _realmCharacterCounts[Battlenet::RealmHandle{ fields[3].GetUInt8(), fields[4].GetUInt8(), fields[2].GetUInt32() }.GetAddress()] = fields[1].GetUInt8();

        }
        while (characterCountsResult->NextRow());
    }

    SendPacket(WorldPackets::Battlenet::SetSessionState(1).Write());

    bool wardenActive = sWorld->getBoolConfig(CONFIG_WARDEN_ENABLED);
    if (wardenActive)
    {
        if (_warden && _warden->GetState() == WARDEN_MODULE_NOT_LOADED)
            _warden->ConnectToMaievModule();
    }
}

void WorldSession::SetPersonalXPRate(float rate)
{
    if (!rate)
        LoginDatabase.PExecute("delete from `account_rates` where realm = %u and account = %u", sWorld->GetRealmId(), GetAccountId());
    else
        LoginDatabase.PExecute("REPLACE INTO `account_rates` (`account`, `realm`, `rate`) VALUES ('%u', '%u', '%f');", GetAccountId(), sWorld->GetRealmId(), rate);
    
    PersonalXPRate = rate;
}

CharacterTemplateData* WorldSession::GetCharacterTemplateData(uint32 id)
{
    return Trinity::Containers::MapGetValuePtr(charTemplateData, id);
}

bool WorldSession::HasAchievement(uint32 achievementId)
{
    if (achievementId >= m_achievement.size())
        return false;

    return m_achievement[achievementId];
}

void WorldSession::SetAchievement(uint32 achievementId)
{
    if (achievementId >= m_achievement.size())
        return;

    m_achievement[achievementId] = true;
}

void WorldSession::LoadAchievement(PreparedQueryResult const& result)
{
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        SetAchievement(fields[1].GetUInt32());
    }
    while (result->NextRow());
}

void WorldSession::ProcessAnticheatAction(const char* detector, const char* reason, uint32 cheatAction, uint32 banSeconds)
{
    // Dry run keeps the report and drops the sanction, so thresholds can be tuned against real
    // play before anyone is kicked over a lift or a lag spike.
    // the report can concern a session that has no player any more
    std::string const playerName = _player ? std::string(_player->GetName()) : GetAccountName();

    if (sAnticheatMgr->DryRun() && (cheatAction & ~(CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS)))
    {
        sLog->outAnticheat("[DryRun] %s would have applied action 0x%x to %s: %s",
            detector, cheatAction, playerName.c_str(), reason);
        cheatAction &= (CHEAT_ACTION_LOG | CHEAT_ACTION_REPORT_GMS);
    }

    const char* action = "";
    if (cheatAction & CHEAT_ACTION_BAN_IP_ACCOUNT)
    {
        action = "Account+IP banned.";
        if (GetSecurity() == SEC_PLAYER)
        {
            std::string _reason = std::string("CHEAT") + ": " + reason;
            sWorld->BanAccount(BAN_ACCOUNT, playerName, secsToTimeString(banSeconds, true), _reason, detector);
            std::stringstream banIpReason;
            banIpReason << "Cf account " << playerName;
            sWorld->BanAccount(BAN_IP, GetRemoteAddress(), secsToTimeString(banSeconds, true), banIpReason.str().c_str(), detector);
        }
    }
    else if (cheatAction & CHEAT_ACTION_BAN_ACCOUNT)
    {
        action = "Banned.";
        std::string _reason = std::string("CHEAT") + ": " + reason;
        if (GetSecurity() == SEC_PLAYER)
            sWorld->BanAccount(BAN_ACCOUNT, playerName, secsToTimeString(banSeconds, true), _reason, detector);
    }
    else if (cheatAction & CHEAT_ACTION_KICK)
    {
        action = "Kicked.";
        if (GetSecurity() == SEC_PLAYER)
            KickPlayer();
    }
    else if (cheatAction & CHEAT_ACTION_REPORT_GMS)
        action = "Announced to GMs.";
    else if (!(cheatAction & CHEAT_ACTION_LOG))
        return;

    if (cheatAction & CHEAT_ACTION_REPORT_GMS)
    {
        std::stringstream oss;
        ObjectGuid pguid;
        if (Player* p = GetPlayer())
            pguid = p->GetGUID();
        else
            oss << "[Account " << playerName << "]";
        oss << reason;
        if (cheatAction >= CHEAT_ACTION_KICK)
            oss << " " << action;

        //if (GetSecurity() == SEC_PLAYER)
          //  ChannelMgr::AnnounceBothFactionsChannel(detector, pguid, oss.str().c_str());
    }
    std::string playerDesc;
    if (_player)
        playerDesc = _player->GetShortDescription();
    else
    {
        std::stringstream oss;
        oss << "<None> [" << playerName << ":" << GetAccountId() << "@" << GetRemoteAddress().c_str() << "]";
        playerDesc = oss.str();
    }
    sLog->outAnticheat("%s %s: %s %s", playerDesc.c_str(), detector, reason, action);
}

void WorldSession::LookupPlayerSearchCommand(PreparedQueryResult result, int32 limit)
{
    ChatHandler chH = ChatHandler(this);

    if (!result)
    {
        chH.PSendSysMessage(LANG_NO_PLAYERS_FOUND);
        chH.SetSentErrorMessage(true);
        return;
    }

    int32 counter = 0;
    uint32 count = 0;
    uint32 maxResults = sWorld->getIntConfig(CONFIG_MAX_RESULTS_LOOKUP_COMMANDS);

    do
    {
        if (maxResults && count++ == maxResults)
        {
            chH.PSendSysMessage(LANG_COMMAND_LOOKUP_MAX_RESULTS, maxResults);
            return;
        }

        Field* fields           = result->Fetch();
        uint32 accountId        = fields[0].GetUInt32();
        std::string accountName = fields[1].GetString();

        CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_CHAR_GUID_NAME_BY_ACC);
        stmt->setUInt32(0, accountId);
        PreparedQueryResult result2 = CharacterDatabase.Query(stmt);

        chH.PSendSysMessage(LANG_LOOKUP_PLAYER_ACCOUNT, accountName.c_str(), accountId);

        { // baninfo
            std::string bannedby = "unknown";
            std::string banreason = "";
            int64 banTime = -1;

            LoginDatabasePreparedStatement* stmt1 = LoginDatabase.GetPreparedStatement(LOGIN_SEL_PINFO_BANS);
            stmt1->setUInt32(0, accountId);
            PreparedQueryResult result3 = LoginDatabase.Query(stmt1);
            if (result3)
            {
                Field* fields = result3->Fetch();
                banTime = int64(fields[1].GetBool() ? 0 : fields[0].GetUInt32());
                bannedby = fields[2].GetString();
                banreason = fields[3].GetString();
            }

            if (banTime >= 0)
                chH.PSendSysMessage(LANG_PINFO_BAN, banTime > 0 ? secsToTimeString(banTime - GameTime::GetGameTime(), true).c_str() : "permanently", bannedby.c_str(), banreason.c_str());
        }

        if (result2)
        {
            do
            {
                Field* characterFields  = result2->Fetch();
                uint32 guid             = characterFields[0].GetUInt32();
                std::string name        = characterFields[1].GetString();

                if (ObjectAccessor::IsPlayerOnline(ObjectGuid::Create<HighGuid::Player>(guid)))
                    chH.PSendSysMessage(363, name.c_str(), guid);
                else
                    chH.PSendSysMessage(LANG_LOOKUP_PLAYER_CHARACTER, name.c_str(), guid);
                ++counter;
            }
            while (result2->NextRow() && (limit == -1 || counter < limit));
        }
    }
    while (result->NextRow());

    if (counter == 0) // empty accounts only
    {
        chH.PSendSysMessage(LANG_NO_PLAYERS_FOUND);
        chH.SetSentErrorMessage(true);
        return;
    }

    return;
}

void WorldSession::BanListHelper(PreparedQueryResult result)
{
    ChatHandler chH = ChatHandler(this);

    if (!result)
    {
        chH.PSendSysMessage(LANG_BANLIST_NOACCOUNT);
        return;
    }

    chH.PSendSysMessage(LANG_BANLIST_MATCHINGACCOUNT);

    // Chat short output
    if (chH.GetSession())
    {
        do
        {
            Field* fields = result->Fetch();
            uint32 accountid = fields[0].GetUInt32();

            QueryResult banResult = LoginDatabase.PQuery("SELECT account.username FROM account, account_banned WHERE account_banned.id='%u' AND account_banned.id=account.id", accountid);
            if (banResult)
            {
                Field* fields2 = banResult->Fetch();
                chH.PSendSysMessage("%s", fields2[0].GetCString());
            }
        }
        while (result->NextRow());
    }
    // Console wide output
    else
    {
        chH.SendSysMessage(LANG_BANLIST_ACCOUNTS);
        chH.SendSysMessage(" ===============================================================================");
        chH.SendSysMessage(LANG_BANLIST_ACCOUNTS_HEADER);
        do
        {
            chH.SendSysMessage("-------------------------------------------------------------------------------");
            Field* fields = result->Fetch();
            uint32 accountId = fields[0].GetUInt32();

            std::string accountName;

            // "account" case, name can be get in same query
            if (result->GetFieldCount() > 1)
                accountName = fields[1].GetString();
            // "character" case, name need extract from another DB
            else
                AccountMgr::GetName(accountId, accountName);

            // No SQL injection. id is uint32.
            QueryResult banInfo = LoginDatabase.PQuery("SELECT bandate, unbandate, bannedby, banreason FROM account_banned WHERE id = %u ORDER BY unbandate", accountId);
            if (banInfo)
            {
                Field* fields2 = banInfo->Fetch();
                do
                {
                    time_t timeBan = time_t(fields2[0].GetUInt32());
                    tm tmBan;
                    localtime_r(&timeBan, &tmBan);

                    if (fields2[0].GetUInt32() == fields2[1].GetUInt32())
                    {
                        chH.PSendSysMessage("|%-15.15s|%02d-%02d-%02d %02d:%02d|   permanent  |%-15.15s|%-15.15s|",
                            accountName.c_str(), tmBan.tm_year%100, tmBan.tm_mon+1, tmBan.tm_mday, tmBan.tm_hour, tmBan.tm_min,
                            fields2[2].GetCString(), fields2[3].GetCString());
                    }
                    else
                    {
                        time_t timeUnban = time_t(fields2[1].GetUInt32());
                        tm tmUnban;
                        localtime_r(&timeUnban, &tmUnban);
                        chH.PSendSysMessage("|%-15.15s|%02d-%02d-%02d %02d:%02d|%02d-%02d-%02d %02d:%02d|%-15.15s|%-15.15s|",
                            accountName.c_str(), tmBan.tm_year%100, tmBan.tm_mon+1, tmBan.tm_mday, tmBan.tm_hour, tmBan.tm_min,
                            tmUnban.tm_year%100, tmUnban.tm_mon+1, tmUnban.tm_mday, tmUnban.tm_hour, tmUnban.tm_min,
                            fields2[2].GetCString(), fields2[3].GetCString());
                    }
                }
                while (banInfo->NextRow());
            }
        }
        while (result->NextRow());

        chH.SendSysMessage(" ===============================================================================");
    }

    return;
}
